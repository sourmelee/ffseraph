#include "battle.h"
#include "script.h"
#include <algorithm>
#include <map>
#include <stdexcept>

namespace seraph::neutral {
namespace {
using namespace ffdcombat;
constexpr std::string_view me="ffd-battle";
constexpr int attack=1,item=2,defend=3,change=4;
constexpr std::uint32_t bit(int place){return 1U<<place;}
struct Stats {
    int speed=0,strength=0,vitality=0,intellect=0,mind=0;
    int weapon=0,power=0,hit=0,defence=0,evade=0,mdef=0,mevade=0;
    int physical=100,magical=100,critical=500;
    int weak=0,half=0,immune=0,absorb=0,element=0,race=0,killer=0;
    bool ranged=false;
    int affinity(int mask) const {
        if(immune&mask)return 0;
        const int rate=(weak&mask)?24:16;
        return ((absorb&mask)?-rate:rate)/((half&mask)?2:1);
    }
};
struct Actor {
    Standing shown;
    Stats stats;
    Abilities abilities;
    ffdcombat::Mind ai;
    Subject subject;
    const Script* script=nullptr;
    int gauge=0,threshold=0,charge=0;
    bool guarding=false;
    Order pending;
    bool living() const {return shown.there&&!shown.down;}
};
struct SpellData {
    std::string name;
    int hit,cast,power,factor,formula,kind,category,element,flags,targets,status,mode;
    bool revival() const {return mode==2&&(status&128);}
    bool supported() const {
        return revival()||(kind==1||kind==2)&&(category==1||category==2||category==3)
            &&(formula==1||formula==2||formula==6||formula==7||formula==8);
    }
};
struct Monster {
    std::string name;
    Stats stats;
    int level,hp,speedMax,exp,gil,ap;
    bool supported,special;
};
struct ItemData {std::string name;int spell,type,flags,race;};
struct CommandData {std::string name;int wait,source;};
struct Values {
    int hp,mp,speed,strength,vitality,intellect,mind,attack,hit,defence,evade,mdef,mevade;
};
struct Book {
    std::vector<std::string> names;
    std::vector<Monster> monsters;
    std::vector<SpellData> magic;
    std::vector<ItemData> items;
    std::vector<CommandData> commands;
    std::map<int,Script> scripts;
    std::map<int,Script> formations;
    Values values{};
    Doors doors;
    explicit Book(const Tables& t){
        if(!t.find("monster_scripts"))return;
        const auto read=[&](std::string_view table,std::string_view name)->const Column&{
            return reads(t,me,table,name);
        };
        names=read("characters","name").texts;
        const auto each=[&](std::string_view table,auto fill){
            for(std::size_t row=0;row<t.table(table).rows;++row){
                const auto n=[&](std::string_view name){return int(read(table,name).number(row));};
                fill(read(table,"name").text(row),n);
            }
        };
        each("monsters",[&](const std::string& name,auto n){
            Stats s;
            s.speed=n("spd_min");s.weapon=n("weapon_atk");s.power=n("power");s.hit=n("hit");
            s.defence=n("defense");s.evade=n("evade");s.mdef=n("mdef");s.mevade=n("mevade");
            s.intellect=s.mind=n("magic_stat");s.physical=n("phys_taken_pct");s.magical=n("mag_taken_pct");
            s.weak=n("elem_weak");s.half=n("elem_half");s.immune=n("elem_null");s.absorb=n("elem_absorb");s.race=n("race");
            monsters.push_back({name,s,n("level"),n("max_hp"),n("spd_max"),n("exp"),n("gil"),n("ap"),
                                !n("add_status")&&!n("auto_timed"),(n("flags")&6)!=0});
        });
        each("magic",[&](const std::string& name,auto n){
            magic.push_back({name,n("hit"),n("cast_time"),n("power"),n("factor"),n("formula"),
                             n("effect_kind"),n("effect_cat"),n("element"),n("flags"),n("target_class"),
                             n("status_mask"),n("status_mode")});
        });
        each("items",[&](const std::string& name,auto n){
            items.push_back({name,n("use_magic"),n("item_type"),n("item_flags"),n("race")});
        });
        each("commands",[&](const std::string& name,auto n){
            commands.push_back({name,n("wait_percent"),n("wait_source")});
        });
        readScripts(t,"monster_scripts","monster",scripts);
        if(t.find("formation_scripts"))readScripts(t,"formation_scripts","script",formations);
    }
    // Why a formation cannot be fought from its beginning to its end; empty: it can. Asked before anything is thrown or changed.
    std::string refuses(const Met& what) const {
        if(what.enemies.empty()||what.enemies.size()>8)return "it has "+std::to_string(what.enemies.size())+" monsters";
        if(what.script&&!formations.count(what.script))return "its own script "+std::to_string(what.script)+" is not supported";
        for(const auto& enemy:what.enemies){
            const auto who="monster "+std::to_string(enemy.monster);
            if(enemy.monster<0||std::size_t(enemy.monster)>=monsters.size())return who+" is not in the module";
            const auto& m=monsters[std::size_t(enemy.monster)];
            const auto script=scripts.find(enemy.monster);
            if(script==scripts.end())return "the script of "+who+" is not supported";
            if(enemy.flags)return who+" stands in a way that is not supported";
            if(!m.supported||m.hp<1)return who+" has statuses that are not supported";
            for(const auto& [op,a,b,c,branch]:script->second.code){
                const int number=op==100&&a?b:op==101?c:-1;
                if(number>=0&&(std::size_t(number)>=magic.size()||!magic[std::size_t(number)].supported()))
                    return who+" may cast "+(std::size_t(number)<magic.size()?magic[std::size_t(number)].name:"spell "+std::to_string(number))+", which is not supported";
            }
        }
        return {};
    }
    static void readScripts(const Tables& t,std::string_view table,std::string_view key,std::map<int,Script>& out){
        const auto& code=reads(t,me,table,"code");
        for(std::size_t row=0;row<t.table(table).rows;++row){
            const auto number=[&](std::string_view name){return int(reads(t,me,table,name).number(row));};
            auto& script=out[number(key)];
            script.main=number("main");script.init=number("init");script.counter=number("counter");
            const auto size=code.listSize(row);
            if(size%5||!size||size>5120||!script.code.empty())throw std::runtime_error("Invalid monster script.");
            for(std::size_t i=0;i<size;i+=5){
                std::array<int,5> instruction{};
                for(std::size_t j=0;j<5;++j)instruction[j]=int(code.listValue(row,i+j));
                script.code.push_back(instruction);
            }
            if(script.main<0||std::size_t(script.main)>=script.code.size())throw std::runtime_error("Invalid monster turn.");
        }
    }
};

class Fight final : public Battle {
public:
    Fight(const Book& book,const Game& game,const std::vector<Worth>& worths,const Met& what,std::uint32_t chance,int speed)
        :book_(book),game_(game),ground_(what.backdrop),messages_(what.messages),draw_(what.draw){
        game_.chance=chance;
        if(const auto why=book.refuses(what);!why.empty())
            throw std::runtime_error("Battle "+std::to_string(what.battle)+" cannot be fought: "+why+".");
        for(std::size_t i=0;i<worths.size();++i){
            if(game.party[i]>=0)addMember(game.party[i],worths.at(i));
        }
        party_=int(actors_.size());
        for(const auto& enemy:what.enemies)addMonster(enemy);
        if(what.script)monitor_=&book_.formations.at(what.script);
        const auto& clock=*book_.doors.time;
        std::vector<int> speeds;
        std::vector<bool> party;
        for(const auto& a:actors_){
            if(!a.shown.foe)speeds.push_back(a.stats.speed);
            party.push_back(!a.shown.foe);
        }
        unit_=clock.clock(speed);
        base_=clock.middle(speeds);
        const auto initiative=opening(what);
        const auto start=clock.begin(int(initiative),party,[&]{return roll(8);});
        for(std::size_t i=0;i<actors_.size();++i){
            auto& a=actors_[i];
            reset(a);
            if((initiative&1)&&a.shown.foe)a.threshold*=2;
            if(a.living())a.gauge=a.threshold*start[i]/clock.full();
            if(a.script)decide(int(i),*a.script,a.script->init,-1);
        }
    }
    std::size_t places() const override {return actors_.size();}
    int ground() const override {return ground_;}
    Standing at(std::size_t place) const override {
        const auto& a=actors_.at(place);
        auto shown=a.shown;
        shown.ready=std::find(ready_.begin(),ready_.end(),int(place))!=ready_.end();
        shown.gauge=std::min(1000,a.gauge*1000/a.threshold);
        return shown;
    }
    const std::vector<int>& ready() const override {return ready_;}
    const Abilities& abilities(std::size_t place) const override {return actors_.at(place).abilities;}
    std::vector<Command> besides(std::size_t) const override {return {{defend},{change}};}
    bool can(std::size_t place,const Command& command) const override {
        if(place>=std::size_t(party_)||!actors_[place].living())return false;
        const int n=command.number;
        if(n==attack||n==defend||n==change)return true;
        const auto list=choices(place,{int(place),n});
        return std::any_of(list.begin(),list.end(),[](const Choice& c){return c.can;});
    }
    std::string called(std::size_t,const Order& order) const override {
        if(order.what<0)return book_.commands.at(std::size_t(order.command)).name;
        if(order.command==item)return book_.items.at(std::size_t(order.what)).name;
        return book_.magic.at(std::size_t(order.what)).name;
    }
    std::string help(std::size_t,const Command&) const override {return {};}
    std::vector<Choice> choices(std::size_t place,const Order& order) const override {
        std::vector<Choice> result;
        const auto& a=actors_.at(place);
        if(order.command==item){
            for(std::size_t i=0;i<book_.items.size();++i){
                const auto& it=book_.items[i];
                if(it.type||!it.spell||std::size_t(it.spell)>=book_.magic.size())continue;
                const int count=book_.doors.bag->count(game_,int(i));
                if(count>0)result.push_back({int(i),it.name,{},0,count,book_.magic[it.spell].supported()});
            }
        }else for(const auto& list:a.abilities.lists){
            if(!list.on||list.command!=order.command)continue;
            for(const auto& spell:list.places)if(spell&&!spell->closed){
                const auto& m=book_.magic.at(std::size_t(spell->number));
                result.push_back({spell->number,m.name,{},spell->cost,-1,m.supported()&&spell->cost<=a.shown.mp});
            }
        }
        return result;
    }
    bool twice(std::size_t,const Order&) const override {return false;}
    long long sum(std::size_t,const Order&) const override {return 0;}
    std::vector<Wheel> wheels(std::size_t,const Order&) const override {return {};}
    Aims aims(std::size_t place,const Order& order) const override {
        Aims how;
        if(order.command==defend||order.command==change){how.at=bit(int(place));return how;}
        how.hand=true;how.foes=true;
        const auto* m=spell(order);
        if(m){
            how.foes=m->category==1;
            how.either=(m->targets&2)!=0;
        }
        for(int i=0;i<int(actors_.size());++i){
            const auto& a=actors_[i];
            if(a.shown.foe==how.foes&&a.shown.down==bool(m&&m->revival()))how.at|=bit(i);
        }
        return how;
    }
    bool order(const Order& order) override {
        const auto pos=std::find(ready_.begin(),ready_.end(),order.who);
        if(pos==ready_.end()||end_!=End::no)return false;
        const auto place=std::size_t(order.who);
        const auto& menu=actors_[place].abilities.menu;
        const bool extra=order.command==defend||order.command==change;
        if(!extra&&std::none_of(menu.begin(),menu.end(),[&](const auto& c){return c&&c->number==order.command;}))return false;
        if(order.command==attack||extra){
            if(order.what!=-1)return false;
        }else{
            const auto list=choices(place,order);
            if(std::none_of(list.begin(),list.end(),[&](const Choice& c){return c.can&&c.number==order.what;}))return false;
        }
        const auto how=aims(place,order);
        if(!order.at||(order.at&~how.at)||(!how.either&&(order.at&(order.at-1))))return false;
        auto& a=actors_[place];
        a.pending=order;
        const auto& command=book_.commands.at(std::size_t(order.command));
        int duration=turn(a);
        if(command.source&2)duration=unit_*16;
        else if((command.source&5)==4)duration=spell(order)?duration*spell(order)->cast/100:0;
        a.charge=duration*command.wait/100;
        if(!a.charge)queue_.push_back(order.who);
        ready_.erase(pos);
        return true;
    }
    void tick(bool away) override {
        if(end_!=End::no)return;
        if(escape(away))return;
        if(monitor_)decide(0,*monitor_,monitor_->main,-1);
        if(end_!=End::no)return;
        canAct_=!queue_.empty();
        if(canAct_)return;
        const auto& time=*book_.doors.time;
        for(int i=0;i<int(actors_.size());++i){
            auto& a=actors_[i];
            if(!a.living())continue;
            const int step=time.pace(unit_,a.shown.statuses);
            if(a.charge>0){
                a.charge=std::max(0,a.charge-step);
                if(!a.charge)queue_.push_back(i);
            }else if(a.gauge<a.threshold){
                a.gauge+=step;
                if(a.gauge>=a.threshold){
                    a.guarding=false;
                    if(a.shown.foe)a.charge=unit_/8;
                    else ready_.push_back(i);
                }
            }
        }
    }
    bool act() override {
        if(end_!=End::no||!canAct_||queue_.empty())return false;
        canAct_=false;
        const int i=queue_.front();
        queue_.erase(queue_.begin());
        auto& a=actors_[i];
        if(!a.living())return true;
        reset(a);
        ++a.subject.turns;
        if(a.script){
            if(ambush_>0)--ambush_;
            decide(i,*a.script,a.script->main,-1);
        }else play(a.pending);
        checkEnd();
        return true;
    }
    std::vector<Happening> take() override {return std::exchange(events_,{});}
    End end() const override {return end_;}
    int next() const override {return -1;}
    Spoils settle(Game& game) override {
        if(end_==End::no||settled_)throw std::logic_error("The battle cannot be settled now.");
        settled_=true;
        if(end_==End::escaped)++game_.fled;
        Spoils got;
        if(end_==End::won&&!scripted_){
            for(std::size_t i=party_;i<actors_.size();++i){
                const auto& m=book_.monsters[actors_[i].shown.monster];
                got.experience+=m.exp;got.gil+=m.gil;got.points+=m.ap;
            }
            const auto living=std::count_if(actors_.begin(),actors_.begin()+party_,[](const Actor& a){return a.living();});
            if(got.experience&&living)got.experience=std::max(1U,got.experience/unsigned(living));
            game_.gil+=got.gil;
        }
        for(int i=0;i<party_;++i){
            const auto& a=actors_[i].shown;
            auto& c=game_.characters[a.character];
            c.hp=int(a.hp);c.mp=a.mp;c.back=a.backRow;c.mood=int(a.statuses&0x207f);
            if(!a.down&&end_==End::won){
                const int from=c.level;
                if(got.experience)book_.doors.levels->gain(c,got.experience,[&]{return game_.throwDice(8);});
                if(got.points)book_.doors.jobs->gain(c,int(got.points));
                if(c.level!=from)got.grown.push_back({a.character,from,c.level});
            }
        }
        game=std::move(game_);
        return got;
    }
private:
    const Book& book_;
    Game game_;
    int ground_,party_=0,unit_=0,base_=0;
    std::vector<std::string> messages_;
    std::function<std::uint32_t()> draw_;
    int roll(int bound){
        return draw_?int((draw_()&0x7fffffffU)%unsigned(bound)):game_.throwDice(bound);
    }
    std::vector<Actor> actors_;
    std::vector<int> ready_,queue_;
    std::vector<Happening> events_;
    End end_=End::no;
    bool settled_=false;
    bool canAct_=false,scripted_=false;
    bool canFlee_=false,running_=false,refused_=false;
    int ambush_=0,held_=0,escapeFrames_=0;
    const Script* monitor_=nullptr;
    // InitBtlStatus and CheckEscape. Bosses and forced starts skip the
    // initiative roll, but still calculate the hold from the two averages.
    unsigned opening(const Met& what){
        canFlee_=what.canFlee;
        int partyLevel=0,enemyLevel=0;
        bool special=false;
        for(const auto& a:actors_){
            if(a.shown.foe){
                enemyLevel+=a.shown.level;
                special|=book_.monsters[a.shown.monster].special;
            }else partyLevel+=a.shown.level;
        }
        partyLevel=std::max(1,partyLevel/std::max(1,party_));
        enemyLevel=std::max(1,enemyLevel/(int(actors_.size())-party_));
        escapeFrames_=unit_*std::clamp(enemyLevel*256/partyLevel,64,512)/256;
        unsigned kind=what.initiative;
        if(!special&&!kind){
            const int threshold=std::max(225,239+(partyLevel-enemyLevel)/4);
            const int draw=roll(256);
            if(draw>=threshold)kind=roll(256)<191?2U:4U;
            else if(draw>=224)kind=1;
        }
        if(kind&6)ambush_=int(actors_.size())-party_;
        if(kind&4)for(int i=0;i<party_;++i)actors_[i].shown.backRow=!actors_[i].shown.backRow;
        return kind;
    }
    bool escape(bool away){
        if(!away){
            if(!running_)return false;
            running_=refused_=false;
            canAct_=false;
            return true; // Releasing the button skips one scheduler pass.
        }
        if(!running_){
            running_=true;
            held_=0;
            return false;
        }
        const bool able=std::any_of(actors_.begin(),actors_.begin()+party_,[](const Actor& a){
            return a.living()&&!(a.shown.statuses&0x1ec0U);
        });
        if(!canFlee_||!able){
            if(!refused_){
                Happening notice{Happening::Kind::words};
                notice.text=messages_.size()>255?messages_[255]:"Can't escape!";
                events_.push_back(notice);
                refused_=true;
            }
            return false;
        }
        if(ambush_||monitor_||!queue_.empty())return false;
        if(++held_<escapeFrames_)return false;
        end_=End::escaped;
        return true;
    }
    int turn(const Actor& a) const {
        return book_.doors.time->threshold(unit_,base_,{a.stats.speed,!a.shown.foe,a.shown.statuses});
    }
    void reset(Actor& a){a.gauge=0;a.threshold=turn(a);a.charge=0;}
    const SpellData* spell(const Order& order) const {
        if(order.what<0)return nullptr;
        const int id=order.command==item?book_.items.at(std::size_t(order.what)).spell:order.what;
        return &book_.magic.at(std::size_t(id));
    }
    void addMember(int who,const Worth& worth){
        const auto& c=game_.characters.at(std::size_t(who));
        const auto& v=book_.values;
        const auto val=[&](int i){return worth.values.at(std::size_t(i));};
        auto& a=actors_.emplace_back();
        auto& s=a.stats;
        auto& p=a.shown;
        p.there=true;p.character=who;p.level=c.level;p.name=game_.called(who);
        if(p.name.empty())p.name=book_.names.at(std::size_t(c.row));
        p.hp=worth.hp;p.hpMost=val(v.hp);p.mp=worth.mp;p.mpMost=val(v.mp);p.backRow=c.back;
        p.down=!p.hp;p.statuses=std::uint32_t(c.mood)|(p.down?128U:0U);
        a.abilities=worth.abilities;
        s.speed=val(v.speed);s.strength=val(v.strength);s.vitality=val(v.vitality);
        s.intellect=val(v.intellect);s.mind=val(v.mind);
        // ffd-equipment includes the menu-only bonus in shown attack.
        s.weapon=std::max(0,worth.weaponAttack);
        s.power=std::max(64,(s.strength*3+p.level)*4);
        s.hit=val(v.hit);s.defence=val(v.defence);s.evade=val(v.evade);
        s.mdef=val(v.mdef);s.mevade=val(v.mevade);
        s.element=int(worth.hitsWith);s.weak=int(worth.weakTo);s.half=int(worth.halves);
        s.immune=int(worth.nothingFrom);s.absorb=int(worth.healedBy);
        int weapons=0;
        bool twoHanded=false;
        for(std::size_t i=0;i<2&&i<c.worn.size();++i){
            if(c.worn[i]<=0)continue;
            const auto& it=book_.items.at(std::size_t(c.worn[i]));
            if(it.type<1||it.type>15)continue;
            ++weapons;s.killer|=it.race;
            s.ranged=(it.flags&32)!=0&&(weapons==1||s.ranged);
            twoHanded=(it.flags&1)!=0||((it.flags&2)&&book_.doors.cells&&book_.doors.cells->lets(c).bothHands);
        }
        s.critical=weapons==1?(twoHanded?800:500):300;
    }
    void addMonster(const Met::Enemy& enemy){
        const auto& m=book_.monsters.at(std::size_t(enemy.monster));
        auto& a=actors_.emplace_back();
        a.script=&book_.scripts.at(enemy.monster); // refuses() has looked at all of them
        a.stats=m.stats;
        a.stats.power*=64;
        if(m.speedMax>a.stats.speed)a.stats.speed+=roll(m.speedMax-a.stats.speed+1);
        auto& p=a.shown;
        p.there=p.foe=true;p.monster=enemy.monster;p.name=m.name;p.level=m.level;
        p.hp=p.hpMost=m.hp;p.mp=p.mpMost=m.hp/8;
        p.across=std::clamp((enemy.x-120)*1000/120,-1000,1000);
        p.away=std::clamp(enemy.y*1000/160,0,1000);
    }
    void decide(int who,const Script&,int entry,int attacker);
    void play(const Order&);
    void strike(int who,int whom,const SpellData* magic,int count);
    void checkEnd();
};
void Fight::decide(int who,const Script& script,int entry,int attacker){
    auto& a=actors_[who];
    const auto select=[&](int kind,int row)->Subject*{
        for(auto& actor:actors_){
            const auto& p=actor.shown;
            if(kind==0 && &actor!=&a)continue;
            if(kind==1&&(p.foe||game_.characters[p.character].row!=row))continue;
            if(kind==2&&(!p.foe||p.monster!=row))continue;
            actor.subject.down=p.down;
            actor.subject.hpPercent=p.hpMost?int(p.hp*100/p.hpMost):0;
            return &actor.subject;
        }
        return nullptr;
    };
    for(const auto& action:a.ai.run(script,entry,[this](int n){return roll(n);},select)){
        if(action.result!=End::no){end_=action.result;scripted_=true;return;}
        if(action.message>=0){
            Happening notice{Happening::Kind::words};
            notice.text=messages_.at(std::size_t(action.message));
            events_.push_back(notice);
            continue;
        }
        std::vector<int> targets;
        for(int i=0;i<party_;++i)if(actors_[i].living())targets.push_back(i);
        if(targets.empty())return;
        if(action.target==2){
            int total=0;
            for(int i:targets)total+=actors_[i].shown.backRow?2:3;
            int draw=roll(total);
            for(int i:targets){
                draw-=actors_[i].shown.backRow?2:3;
                if(draw<1){targets={i};break;}
            }
        }
        if(action.target==250&&attacker>=0&&actors_[attacker].living())targets={attacker};
        const auto* magic=action.attack?nullptr:&book_.magic.at(std::size_t(action.spell));
        if(magic&&!magic->supported())throw std::runtime_error("Unsupported monster spell.");
        Happening act{Happening::Kind::acts,who,-1,attack,action.spell};
        if(magic)act.text=magic->name;
        for(const int target:targets)act.at|=bit(target);
        events_.push_back(act);
        for(const int target:targets)strike(who,target,magic,int(targets.size()));
        checkEnd();
        if(end_!=End::no)return;
    }
}
void Fight::play(const Order& order){
    auto& a=actors_[order.who];
    const auto* magic=spell(order);
    if(order.command==item){
        if(!book_.doors.bag->take(game_,order.what,1))return;
    }else if(magic){
        const auto options=choices(std::size_t(order.who),order);
        const auto chosen=std::find_if(options.begin(),options.end(),[&](const Choice& c){return c.can&&c.number==order.what;});
        if(chosen==options.end())return;
        a.shown.mp-=chosen->cost;
    }
    Happening act{Happening::Kind::acts,order.who,-1,order.command,order.what,order.at};
    if(order.command!=attack)act.text=called(std::size_t(order.who),order);
    events_.push_back(act);
    if(order.command==defend){a.guarding=true;return;}
    if(order.command==change){a.shown.backRow=!a.shown.backRow;return;}
    int count=0;
    for(int i=0;i<int(actors_.size());++i)if(order.at&bit(i))++count;
    for(int i=0;i<int(actors_.size());++i)if(order.at&bit(i)){
        auto& target=actors_[i];
        if(!target.living()&&!(magic&&magic->revival()))continue;
        strike(order.who,i,magic,count);
        if(target.living()&&target.script&&target.ai.hit)decide(i,*target.script,target.script->counter,order.who);
    }
}
// FFOracle physical.CalcPhysicAttackDmg and magic.CalcMagicDmg, with the
// integer divisions in their original order. Positive amounts hurt.
void Fight::strike(int who,int whom,const SpellData* magic,int count){
    auto& a=actors_[who];
    auto& t=actors_[whom];
    const auto& from=a.stats;
    const auto& to=t.stats;
    auto& p=t.shown;
    Happening result{Happening::Kind::hurts,who,whom};
    int damage=0;
    if(magic&&magic->revival()){
        if(!p.down)return;
        p.hp=std::max(1LL,p.hpMost/10);
        p.down=false;p.statuses&=~128U;
        reset(t);
        events_.push_back({Happening::Kind::rises,who,whom});
        return;
    }
    if(!magic||magic->formula==8){
        const bool crit=!magic&&roll(10000)<from.critical;
        const int chance=((from.hit-to.evade)*10000+1480000)/255;
        const int hit=magic?magic->hit-to.mevade:0;
        const bool miss=magic?!(magic->flags&4)&&roll(9999)>hit*100+hit*a.shown.level/2:
                            !crit&&roll(10000)>chance;
        if(miss){events_.push_back({Happening::Kind::misses,who,whom});return;}
        result.critical=crit;
        const int power=magic?from.power*magic->power/100:from.power;
        int d=std::max(0,from.weapon*64+roll(std::max(128,from.weapon*64/20))-to.defence*64);
        d=d*to.physical/100;
        if(!p.foe)d=d*(256-to.vitality)/256;
        if(crit)d=d*150/100;
        const int affinity=to.affinity(from.element);
        d=d*std::abs(affinity)/16;
        if(from.killer&to.race)d=d*24/16;
        if(!from.ranged)d>>=int(a.shown.backRow)+int(p.backRow);
        if(t.guarding)d/=2;
        damage=d*power/4096;
        if(affinity<0)damage=-damage;
        if(magic&&magic->factor)damage=damage*magic->factor/100;
    }else{
        const int stat=magic->formula==1?from.intellect:magic->formula==2?from.mind:a.shown.level;
        const int hit=magic->hit-to.mevade;
        if(!(magic->flags&4)&&a.shown.foe!=p.foe&&roll(9999)>hit*100+hit*stat/2){
            events_.push_back({Happening::Kind::misses,who,whom});return;
        }
        int base=magic->power*std::max(1,magic->factor);
        if(magic->formula==7)base=roll(std::max(1,magic->power))+magic->factor;
        int amount=base*64;
        if(!(magic->flags&32))amount+=roll(std::max(128,amount/20));
        const int affinity=to.affinity(magic->element);
        amount=amount*std::abs(affinity)/16;
        if(magic->formula<=2)amount=amount*(a.shown.foe?std::max(1,stat)*16:(a.shown.level+stat*2)*64/9+64)/64;
        if(a.shown.foe!=p.foe&&!(magic->flags&16)&&magic->formula!=6){
            amount=amount*(255-std::min(255,to.mdef))/255;
            if(!p.foe)amount=amount*(512-to.intellect-to.mind)/512;
        }
        if(t.guarding)amount/=2;
        damage=amount/64;
        if(affinity<0||magic->category==2)damage=-damage;
    }
    if(magic){
        if(count>1&&!(magic->flags&256))damage=damage*(p.foe?700/count+300:500)/1000;
        damage=damage*to.magical/100;
        if(magic->category==3)damage=std::max(0,int(p.hp)-std::max(1,std::abs(damage)));
        if(magic->kind==2){
            const int before=p.mp;
            p.mp=std::clamp(p.mp-damage,0,p.mpMost);
            result.magic=true;result.number=std::abs(p.mp-before);
            if(p.mp>before)result.kind=Happening::Kind::heals;
            events_.push_back(result);
            return;
        }
    }
    if(t.subject.noDeath)damage=std::min(damage,int(p.hp)-1);
    const auto before=p.hp;
    p.hp=std::clamp(p.hp-damage,0LL,p.hpMost);
    result.number=std::abs(p.hp-before);
    if(p.hp>before)result.kind=Happening::Kind::heals;
    events_.push_back(result);
    // Magic sets hit flag 2. A physical hit sets flag 1, which is the
    // condition tested by Manatoise's counter hook.
    t.ai.hit=!magic;
    if(p.hp==0){
        p.down=true;p.statuses|=128U;
        ready_.erase(std::remove(ready_.begin(),ready_.end(),whom),ready_.end());
        queue_.erase(std::remove(queue_.begin(),queue_.end(),whom),queue_.end());
        events_.push_back({Happening::Kind::falls,who,whom});
    }
}
void Fight::checkEnd(){
    if(end_!=End::no)return;
    const auto living=[](const Actor& a){return a.living();};
    if(std::none_of(actors_.begin(),actors_.begin()+party_,living))end_=End::lost;
    else if(std::none_of(actors_.begin()+party_,actors_.end(),living))end_=End::won;
}
class Actions final : public Provider,public ActionsDoor {
public:
    explicit Actions(const Tables& t):book_(t){}
    const ActionsDoor* actions() const override {return book_.scripts.empty()?nullptr:this;}
    void bind(const ValueList& values) override {
        if(book_.scripts.empty())return;
        const auto at=[&](std::string_view name){return values.need(name,me);};
        book_.values={at("hp"),at("mp"),at("speed"),at("strength"),at("vitality"),at("intellect"),at("mind"),
                      at("attack"),at("accuracy"),at("defence"),at("evasion"),at("magic_defence"),at("magic_evasion")};
    }
    void meet(const Doors& doors) override {
        book_.doors=doors;
        if(!book_.scripts.empty()&&(!doors.time||!doors.bag||!doors.levels||!doors.jobs))
            throw std::runtime_error("FFD battles require time, items, levels and jobs.");
    }
    std::size_t battles() const override {return 0;} // formations come from the field
    std::string about(std::size_t) const override {return {};}
    std::vector<int> waiting(std::size_t) const override {return {};}
    int ground(std::size_t) const override {return -1;}
    bool rows() const override {return true;}
    bool roams() const override {return false;} // most formations are refused still: see Book::refuses
    std::unique_ptr<Battle> begin(const Game&,const std::vector<Worth>&,std::size_t,std::uint32_t,int) const override {
        throw std::runtime_error("An FFD battle requires a field formation.");
    }
    std::unique_ptr<Battle> met(const Game& game,const std::vector<Worth>& worths,const Met& what,std::uint32_t chance,int speed) const override {
        return std::make_unique<Fight>(book_,game,worths,what,chance,speed);
    }
private:
    Book book_;
};
}
std::unique_ptr<Provider> makeFfdBattle(const Tables& t){return std::make_unique<Actions>(t);}
}
