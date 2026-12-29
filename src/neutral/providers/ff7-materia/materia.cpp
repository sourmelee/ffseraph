// Final Fantasy VII: Materia in the slots of weapon and armour.
//
// Equal, case for case, to FFSentinel tools/ff7_materia.py (work_out and
// gain_ap), which runs beside the game's own program there. The routines:
// 800197B8 (every Materia by itself), 80017E68 (pairs: one support Materia
// beside another kind), 8001B944 (the menu of commands), 8001AEE4 and
// 8001786C (the numbers), 80019690 (Mega All), 8001C0EC (the order of the
// magic menu), 8001726C (AP behind a battle). What reads like a fault is the
// game's: a second W-Item writes into the plain sums, a list of magic can
// grow past its 56 places, and a Materia counts wherever it sits, slot or no.
#include "materia.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-materia";
constexpr int empty=0xFF;
constexpr std::uint32_t done=0xFFFFFF; // the AP of a Materia that has reached its last level
// Materia the routines know by number.
constexpr int enemySkill=0x2C,enemyAway=7,preEmptive=10,counterAttack=13,longRange=11;
// Commands.
constexpr int attack=1,magicCommand=2,summonCommand=3,item=4,steal=5,mug=0x11,skillsCommand=13,wMagic=0x15,wSummon=0x16,wItem=0x17;
constexpr std::array<int,7> masterCommands{5,6,7,9,10,11,12};
constexpr std::array<int,6> forAll{5,6,9,10,11,0x11}; // commands that Mega All spreads
constexpr std::array<std::string_view,6> six{"strength","vitality","magic","spirit","dexterity","luck"};
constexpr std::size_t places=54; // of the magic menu the routine reads

template<class List> bool among(const List& list,int v){return std::find(list.begin(),list.end(),v)!=list.end();}

class Ff7Materia final:public Provider,public StonesDoor {
public:
    explicit Ff7Materia(const Tables& t):
        many_(t.table("materia").rows),
        ap_(reads(t,me,"materia","ap")),effect_(reads(t,me,"materia","equip_effect")),statuses_(reads(t,me,"materia","statuses")),
        element_(reads(t,me,"materia","element")),kind_(reads(t,me,"materia","kind")),values_(reads(t,me,"materia","values")),
        worn_(reads(t,me,"materia_effects","gains")),mp_(reads(t,me,"attacks","mp")),targets_(reads(t,me,"attacks","targets")),
        place_(reads(t,me,"magic_order","place")),bits_(reads(t,me,"element_bits","bits")),orders_(reads(t,me,"magic_menu_orders","rows")),
        effects_(t.table("materia_effects").rows),orderCount_(t.table("magic_menu_orders").rows),
        start_{&reads(t,me,"starting_characters","weapon_materia"),&reads(t,me,"starting_characters","armour_materia")},
        stock_(reads(t,me,"new_game","materia")),
        starts_(t.table("starting_characters").rows){
        const auto wrong=[](const std::string& what){throw std::runtime_error("The module's tables do not fit this game's rules of Materia: "+what+".");};
        if(t.table("attacks").rows<0x48+24)wrong("the table \"attacks\" needs 96 rows");
        if(t.table("element_bits").rows<32)wrong("the table \"element_bits\" needs 32 rows");
        if(t.table("magic_order").rows<places)wrong("the table \"magic_order\" needs 54 rows");
        if(orderCount_==0)wrong("the table \"magic_menu_orders\" is empty");
        for(std::size_t row=0;row<effects_;++row)if(worn_.listSize(row)!=8)wrong("a row of \"materia_effects\" is not eight gains");
        for(std::size_t row=0;row<starts_;++row)if(start_[0]->listSize(row)!=8||start_[1]->listSize(row)!=8)wrong("a character of a new game has not eight and eight places for Materia");
        if(t.table("new_game").rows!=1)wrong("\"new_game\" is not one row");
        for(std::size_t k=0;k<stock_.listSize(0);++k)if(const auto kind=std::uint32_t(stock_.listValue(0,k))&0xFF;kind!=std::uint32_t(empty)&&kind>=many_)wrong("a new game has a Materia in stock that is not there");
        for(std::size_t row=0;row<orderCount_;++row){
            if(orders_.listSize(row)!=4)wrong("a row of \"magic_menu_orders\" is not four blocks");
            for(std::size_t k=0;k<4;++k)if(orders_.listValue(row,k)>3)wrong("an order of the magic menu names a block above the fourth");
        }
        for(std::size_t n=0;n<places;++n)if((place_.number(n)>>5)>3||(place_.number(n)&31)>23)wrong("place "+std::to_string(n)+" of \"magic_order\" lies outside the menu");
        for(std::size_t row=0;row<many_;++row){
            const std::string which="Materia "+std::to_string(row);
            if(ap_.listSize(row)!=4||statuses_.listSize(row)!=3||values_.listSize(row)!=6)wrong(which+" has not four steps of AP, three bytes of statuses and six values");
            if(effect_.number(row)!=empty&&std::size_t(effect_.number(row))>=effects_)wrong(which+" names an effect that is not in \"materia_effects\"");
            const int kind=kindOf(int(row)),within=withinOf(int(row)),first=value(int(row),0);
            if(kind==0&&(within==4||(within==2&&int(row)!=counterAttack))&&first>11)wrong(which+" lifts a number that is not there");
            if(kind==1&&int(row)!=enemyAway&&first>4)wrong(which+" changes a thing of the party that is not there");
            if(kind==11&&(first<0x38||first>0x47))wrong(which+" calls what is no summon");
            if(kind==2&&within==1)for(std::size_t k=0;k<5;++k)
                if(const int v=value(int(row),k);v!=empty&&v!=attack&&(v<0x18||v>0x1B))wrong(which+" puts a command in the place of Attack that the menu has no place for");
        }
    }
    void bring(ValueList& values) const override {
        for(const std::string_view name:{std::string_view("experience_more"),std::string_view("cover")}){
            ValueRule rule;rule.name=name;rule.provider=me;
            values.add(std::move(rule));
        }
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<six.size();++i)at_[i]=std::size_t(values.need(six[i],me));
        at_[6]=std::size_t(values.need("attack",me));at_[7]=std::size_t(values.need("defence",me));
        at_[8]=std::size_t(values.need("hp",me));at_[9]=std::size_t(values.need("mp",me));
        at_[10]=std::size_t(values.need("experience_more",me));at_[11]=std::size_t(values.need("cover",me));
    }
    void meet(const Doors& doors) override {
        if(!doors.sockets)throw std::runtime_error("This game's rules do not fit together: ff7-materia needs the door sockets, which no provider of the ruleset offers.");
        sockets_=doors.sockets;
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=starts_)throw std::logic_error("ff7-materia: no such character");
        for(std::size_t k=0;k<16;++k){ // the number in the low byte, AP above; FFh none
            const auto word=std::uint32_t(start_[k/8]->listValue(std::size_t(c.row),k%8));
            c.stones.at(k)=(word&0xFF)==empty?Stone{}:Stone{int(word&0xFF),word>>8};
        }
    }
    void begin(Game& game) const override { // the stock of a new game: the number in the low byte, AP above; FFh none
        game.stock.assign(stock_.listSize(0),Stone{});
        for(std::size_t k=0;k<game.stock.size();++k){
            const auto word=std::uint32_t(stock_.listValue(0,k));
            if((word&0xFF)!=std::uint32_t(empty))game.stock[k]=Stone{int(word&0xFF),word>>8};
        }
    }
    std::size_t stock() const override {return stock_.listSize(0);}
    void choices(Choices& many) const override {many.magicOrder=int(orderCount_);}
    const StonesDoor* stones() const override {return this;}
    std::size_t count() const override {return many_;}
    std::string_view table() const override {return "materia";}
    std::uint32_t pointsFor(int kind,int level) const override {
        if(level<=1)return 0;
        if(level>=levels(kind))return done; // as the game leaves a Materia that has reached its last level
        return std::uint32_t(ap_.listValue(rowOf(kind),std::size_t(level-2)))*100;
    }

    int level(int kind,std::uint32_t points) const override { // 8001AC9C: the steps are AP / 100, FFFFh is none
        const auto row=rowOf(kind);
        for(int n=3;n>=0;--n){
            const auto step=ap_.listValue(row,std::size_t(n));
            if(step!=0xFFFF&&std::uint64_t(step)*100<=points)return n+2;
        }
        return 1;
    }
    int levels(int kind) const override {
        const auto row=rowOf(kind);
        int n=1;
        for(std::size_t k=0;k<4;++k)n+=ap_.listValue(row,k)!=0xFFFF;
        return n;
    }
    Gain gain(Character& c,std::uint32_t points) const override { // 8001726C
        Gain out;
        for(std::size_t k=0;k<c.stones.size();++k){
            auto& stone=c.stones[k];
            if(stone.kind<0||stone.kind==enemySkill||stone.points==done)continue;
            const std::uint32_t now=std::uint32_t((std::uint64_t(stone.points)+std::uint64_t(points)*std::uint64_t(sockets_->growthAt(c,k)))&done);
            const int reached=level(stone.kind,now);
            std::uint32_t kept=now;
            if(reached>level(stone.kind,stone.points)){
                out.rose|=1u<<k;
                if(reached==levels(stone.kind)){out.born.push_back(stone.kind);kept=done;}
            }
            stone.points=kept;
        }
        return out;
    }

    void stage(const Character& c,Stage& s) const override {
        const int order=s.choices?s.choices->magicOrder:0;
        if(order<0||std::size_t(order)>=orderCount_)throw std::runtime_error("The magic menu has no order number "+std::to_string(order)+".");
        // --- What stands while Materia are read (8001BDB0).
        std::array<int,12> percent{};
        std::array<int,6> plain{};
        std::array<int,5> party{};
        struct Chosen {int number,all,beside;};
        struct Known {int number,all,fourfold,times,beside,turbo;};
        std::vector<Chosen> commands;
        std::vector<Known> spells;
        std::array<int,16> calls{},fourfold{},times{},beside{},turbo{};
        std::array<bool,16> known{};
        std::array<std::optional<Spell>,24> skills;
        int magic=0,summon=0; // 1 has it, 2 has it twice (W-Magic, W-Summon)
        std::uint32_t flags=0;
        auto& reactions=s.abilities.reactions;
        const auto find=[&](int n){
            for(std::size_t i=0;i<commands.size();++i)if(commands[i].number==n)return int(i);
            return -1;
        };
        const auto command=[&](int n){ // 8001B834
            const int at=find(n);
            if(at>=0)return std::size_t(at);
            commands.push_back({n,0,0});
            return commands.size()-1;
        };
        const auto spell=[&](int n){ // 8001BCE8
            if(std::none_of(spells.begin(),spells.end(),[&](const Known& k){return k.number==n;}))spells.push_back({n,0,0,0,0,0});
        };
        const auto spellAt=[&](int n){
            for(std::size_t i=0;i<spells.size();++i)if(spells[i].number==n)return int(i);
            return -1;
        };
        const auto react=[&](int when,int number,int chance){if(reactions.size()<8)reactions.push_back({when&0xFF,number,chance});};
        const auto last=[&](int materia,int n){ // the value of the highest level not above n that has one
            while(n>0&&value(materia,std::size_t(n))==empty)--n;
            return value(materia,std::size_t(n));
        };
        command(attack);command(item);

        // --- Every Materia by itself (800197B8).
        for(const auto& stone:c.stones){
            if(stone.kind<0)continue;
            const int i=stone.kind;
            const auto row=rowOf(i);
            const int kind=kindOf(i),within=withinOf(i),n=level(i,stone.points),first=value(i,0);
            if(const auto effect=effect_.number(row);effect!=empty){
                for(std::size_t k=0;k<6;++k)plain[k]+=int(worn_.listValue(std::size_t(effect),k));
                percent[8]+=int(worn_.listValue(std::size_t(effect),6));percent[9]+=int(worn_.listValue(std::size_t(effect),7));
            }
            if(kind==0){
                if(within==0)flags|=first==0x62?8u:first==0x0C?1u:0u;
                else if(within==2&&i==counterAttack)react(9,9,value(i,std::size_t(n)));
                else if(within==2)percent[std::size_t(first)]+=value(i,std::size_t(n));
                else if(within==3&&i==longRange)flags|=4;
                else if(within==4)percent[std::size_t(first)]+=last(i,n);
            }else if(kind==1){
                if(i==enemyAway)party[4]+=last(i,n);
                else party[std::size_t(first)]+=last(i,n);
                if(i==preEmptive)party[3]=std::min(party[3],85);
            }else if(kind==2&&within==1)commands[0].number=last(i,n-1);
            else if(kind==3){
                if(first==wMagic){magic=2;commands[command(magicCommand)].all=n;}
                else if(first==wSummon){summon=2;commands[command(summonCommand)].all=n;}
                else if(first==wItem){
                    if(const int at=find(item);at>=0){commands[std::size_t(at)].number=wItem;commands[std::size_t(at)].all=n;}
                    else{ // the game's fault: a second W-Item finds no Item and writes before the list, into the plain sums
                        plain[4]=0x1700|(plain[4]&0xFF);
                        plain[5]=int(std::int16_t(std::uint16_t((plain[5]&0xFF00)|n)));
                    }
                }
            }else if(kind==6)command(last(i,n-1));
            else if(kind==7){
                for(std::size_t k=0;k<24;++k)if(stone.points>>k&1){
                    Spell skill;skill.number=int(k);skill.cost=cost(0x48+int(k));skill.targets=targets(0x48+int(k));
                    skills[k]=skill;
                }
                command(skillsCommand);
            }else if(kind==8){for(const int number:masterCommands)command(number);}
            else if(kind==9){
                for(int k=n-1;k>=0;--k)if(value(i,std::size_t(k))!=empty)spell(value(i,std::size_t(k)));
                command(magicCommand);magic=magic?magic:1;
            }else if(kind==10){
                for(int k=0;k<56;++k)spell(k);
                command(magicCommand);magic=magic?magic:1;
            }else if(kind==11){
                const auto k=std::size_t(first-0x38);
                known[k]=true;
                if(calls[k]!=empty)calls[k]=(calls[k]+n)&0xFF;
                command(summonCommand);summon=summon?summon:1;
            }else if(kind==12){
                calls.fill(empty);known.fill(true);
                command(summonCommand);summon=summon?summon:1;
            }
        }

        // --- Pairs (80017E68): one support Materia beside another kind.
        const auto pair=[&](const Stone& left,const Stone& right,bool onArmour){
            if(left.kind<0||right.kind<0||(kindOf(left.kind)==5)==(kindOf(right.kind)==5))return;
            const Stone& support=kindOf(left.kind)==5?left:right;
            const Stone& other=kindOf(left.kind)==5?right:left;
            const int si=support.kind,oi=other.kind,n=level(si,support.points),what=value(si,0);
            const int kind=kindOf(oi),on=level(oi,other.points),chance=value(si,std::size_t(n));
            std::vector<std::size_t> mine; // the spells the other Materia gives, as places in `spells`
            if(kind==9){
                for(int k=on;k>0;--k)if(value(oi,std::size_t(k-1))!=empty)
                    if(const int at=spellAt(value(oi,std::size_t(k-1)));at>=0)mine.push_back(std::size_t(at));
            }else if(kind==10)for(std::size_t k=0;k<spells.size();++k)mine.push_back(k);
            std::vector<std::size_t> called;
            if(kind==11)called.push_back(std::size_t(value(oi,0)-0x38));
            else if(kind==12)for(std::size_t k=0;k<16;++k)called.push_back(k);
            const int o0=value(oi,0),o1=value(oi,1);
            const auto whenOf=[](int w){return w==0x54?8:w==0x55?7:w==0x56?4:w==0x57?1:0;};
            const auto besideOf=[](int w){return w==0x59?1:w==0x5A?2:w==0x5C?0x10:w==0x5D?8:0;};
            if(what==0x51){for(const auto x:mine)spells[x].all=(spells[x].all+n)&0xFF;}
            else if(whenOf(what)){
                int when=whenOf(what);
                const bool byCommand=kind==6||kind==8;
                if((what==0x54&&!byCommand)||(what==0x55&&!(kind==9||kind==10||kind==11||kind==12)))return;
                if((what==0x56||what==0x57)&&byCommand)++when;
                if(kind==6){
                    if(among(std::array<int,7>{5,6,8,9,10,11,12},o0)&&find(o0)>=0)react(when,o0,chance);
                    if((o1==7||o1==0x11)&&find(o1)>=0)react(when,o1,chance);
                }else if(kind==9){
                    for(int k=on;k>0;--k)if(value(oi,std::size_t(k-1))!=empty){react(when,value(oi,std::size_t(k-1)),chance);break;}
                }else if(kind==11)react(when,o0,chance);
                else if(kind==8||kind==10||kind==12)react(when,kind==8?0xFD:kind==10?0xFE:0xFF,chance);
            }else if(what==0x58){
                for(const auto x:mine)spells[x].turbo=std::min(5,spells[x].turbo+n);
                for(const auto k:called)turbo[k]=std::min(5,turbo[k]+n);
            }else if(besideOf(what)){
                const int bit=besideOf(what);
                if(kind==6){
                    if(const int at=find(o0);at>=0)commands[std::size_t(at)].beside|=bit;
                    if(o1==7||o1==0x11)if(const int at=find(o1);at>=0)commands[std::size_t(at)].beside|=bit;
                }else if(kind==8)for(auto& chosen:commands)chosen.beside|=bit;
                for(const auto x:mine)spells[x].beside|=bit;
                for(const auto k:called)beside[k]|=bit;
            }else if(what==0x5E){
                if(const auto e=element_.number(rowOf(oi));e<32){
                    const auto bits=std::uint32_t(bits_.number(std::size_t(e)));
                    if(!onArmour)s.hitsWith|=bits;else if(n==1)s.halves|=bits;else if(n==2)s.nothingFrom|=bits;else s.healedBy|=bits;
                }
            }else if(what==0x5F){
                const auto row=rowOf(oi);
                const auto bits=std::uint32_t(statuses_.listValue(row,0)|statuses_.listValue(row,1)<<8|statuses_.listValue(row,2)<<16);
                (onArmour?s.keepsOut:s.gives)|=bits;
            }else if(what==0x63){
                for(const auto x:mine){spells[x].fourfold=(spells[x].fourfold+1)&0xFF;spells[x].times=(spells[x].times+n)&0xFF;}
                for(const auto k:called){fourfold[k]=(fourfold[k]+1)&0xFF;times[k]=(times[k]+n)&0xFF;}
            }
        };
        {
            const auto sockets=sockets_->sockets(c);
            for(std::size_t i=0;i<sockets.size();++i){
                const int partner=sockets[i].second.partner;
                if(partner>=0&&std::size_t(partner)>i)
                    pair(c.stones.at(std::size_t(sockets[i].first)),c.stones.at(std::size_t(sockets[std::size_t(partner)].first)),sockets[i].second.guards);
            }
        }

        // --- The menu of commands (8001B944).
        auto& menu=s.abilities.menu;
        menu.assign(16,std::nullopt);
        if(find(mug)>=0)commands.erase(std::remove_if(commands.begin(),commands.end(),[](const Chosen& x){return x.number==steal;}),commands.end());
        int hasMagic=magic,hasSummon=summon,count=0;
        for(auto& chosen:commands){
            if(chosen.number==magicCommand&&magic==2)chosen.number=wMagic;
            else if(chosen.number==summonCommand&&summon==2)chosen.number=wSummon;
            const int n=chosen.number;
            ++count;
            std::size_t at=0; // 8001BA54: the place in the menu
            if(n==attack||(n>=0x18&&n<=0x1B))at=0;
            else if(n==item||n==wItem)at=3;
            else if(n==magicCommand||n==wMagic)at=1;
            else if(n==summonCommand||n==wSummon)at=2;
            else if(!hasMagic){hasMagic=1;at=1;}   // the empty place of magic, then that of summons
            else if(!hasSummon){hasSummon=1;at=2;}
            else for(std::size_t k=4;k<16;++k)if(!menu[k]){at=k;break;}
            menu[at]=Command{n,chosen.all,chosen.beside};
        }
        s.abilities.columns=((count-1)>>2)+1;
        s.abilities.commands="commands";

        // --- The numbers (8001AEE4, 8001786C): what the core reckons with.
        for(std::size_t k=0;k<11;++k)percent[k]=std::min(100,percent[k]);
        percent[10]=std::min(32,percent[10]);
        for(std::size_t k=0;k<6;++k){
            s.percent[at_[k]]+=percent[k];
            s.plain[at_[k]]+=plain[k]<0?plain[k]:plain[k]&0xFF;
        }
        for(std::size_t k=6;k<10;++k)s.percent[at_[k]]+=percent[k];
        s.plain[at_[10]]+=percent[10]&0xFF;
        s.plain[at_[11]]+=percent[11]&0xFF;
        s.abilities.party={std::min(32,party[0])&0xFF,std::min(255,party[1])&0xFF,std::min(32,party[2])&0xFF,party[3]&0xFF,std::min(255,party[4])&0xFF};

        // --- Mega All (80019690).
        for(const auto& stone:c.stones)if(stone.kind>=0&&kindOf(stone.kind)==4){
            const int n=level(stone.kind,stone.points);
            for(auto& known:spells)known.all=(known.all+n)&0xFF;
            for(auto& chosen:menu)if(chosen&&among(forAll,chosen->number))chosen->all=(chosen->all+n)&0xFF;
            if(menu[0]&&menu[0]->number!=0x1A)menu[0]->number=0x18;
        }

        // --- The order of the magic menu (8001C0EC), and what each costs.
        const auto entry=[&](int n,int number,int all,int four,int often,int extra,int up){
            Spell out;
            const int plainCost=cost(number);
            out.number=n;out.cost=up?std::min(255,plainCost+1+plainCost*up/10):plainCost;out.targets=targets(number);
            out.all=all;out.fourfold=four;out.times=number==0x19||number==0x47?0:often;out.beside=extra;out.turbo=up;
            return out;
        };
        std::array<std::array<int,24>,4> rows;
        for(auto& row:rows)row.fill(-1);
        for(std::size_t n=0;n<places;++n){
            const auto p=place_.number(n);
            rows[std::size_t(orders_.listValue(std::size_t(order),std::size_t(p>>5)))][std::size_t(p&31)]=spellAt(int(n))>=0?int(n):-1;
        }
        SpellList listed;listed.name="magic";listed.table="attacks";
        for(const auto& row:rows)for(std::size_t k=0;k<24;k+=3){
            if(row[k]<0&&row[k+1]<0&&row[k+2]<0)continue;
            for(std::size_t j=k;j<k+3;++j){
                if(row[j]<0){listed.places.push_back(std::nullopt);continue;}
                const auto& known=spells[std::size_t(spellAt(row[j]))];
                listed.places.push_back(entry(row[j],row[j],known.all,known.fourfold,known.times,known.beside,known.turbo));
            }
        }
        if(listed.places.size()<56)listed.places.resize(56);
        SpellList summons;summons.name="summons";summons.table="attacks";summons.first=0x38;
        for(std::size_t k=0;k<16;++k)
            summons.places.push_back(known[k]?std::optional<Spell>(entry(int(k),0x38+int(k),calls[k],fourfold[k],times[k],beside[k],turbo[k])):std::nullopt);
        SpellList enemy;enemy.name="skills";enemy.table="attacks";enemy.first=0x48;
        enemy.places.assign(skills.begin(),skills.end());
        s.abilities.lists.push_back(std::move(listed));
        s.abilities.lists.push_back(std::move(summons));
        s.abilities.lists.push_back(std::move(enemy));
        s.abilities.marks|=flags;
    }
    void settle(const Character&,const Stage&,Worth& w) const override { // the end of 8001786C
        if(w.abilities.marks&8)std::swap(w.values[at_[8]],w.values[at_[9]]);
    }
private:
    std::size_t rowOf(int materia) const {
        if(materia<0||std::size_t(materia)>=many_)
            throw std::runtime_error("A character carries Materia number "+std::to_string(materia)+", and the module has "+std::to_string(many_)+".");
        return std::size_t(materia);
    }
    int kindOf(int materia) const {return int(kind_.number(rowOf(materia))&15);}
    int withinOf(int materia) const {return int(kind_.number(rowOf(materia))>>4);}
    int value(int materia,std::size_t k) const {return int(values_.listValue(rowOf(materia),k));}
    int cost(int number) const {return int(mp_.number(std::size_t(number))&0xFF);} // the routine reads one byte of it
    int targets(int number) const {return int(targets_.number(std::size_t(number)));}

    std::size_t many_;
    const Column &ap_,&effect_,&statuses_,&element_,&kind_,&values_,&worn_,&mp_,&targets_,&place_,&bits_,&orders_;
    std::size_t effects_,orderCount_;
    std::array<std::size_t,12> at_{}; // the six, attack, defence, HP, MP, more experience, cover: among the ruleset's values
    std::array<const Column*,2> start_;
    const Column& stock_;
    std::size_t starts_;
    const SocketsDoor* sockets_=nullptr;
};
}
std::unique_ptr<Provider> makeFf7Materia(const Tables& tables){return std::make_unique<Ff7Materia>(tables);}
}
