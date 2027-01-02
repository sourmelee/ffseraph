#include "battle_screen.h"
#include <algorithm>

namespace seraph::neutral {
namespace {
constexpr std::uint32_t bit(std::size_t place){return 1u<<place;}
int count(std::uint32_t bits){int n=0;for(;bits;bits&=bits-1)++n;return n;}
// How long things stand on the screen, in steps of the clock: long enough to read, no longer.
constexpr int actsFor=34,hitsFor=40,fallsFor=24,wordsLeast=70,stepsALetter=2,turnsEvery=5;
}

BattleScreen::BattleScreen(const Rules& rules,Game& game,const Met& battle,Setting setting):rules_(rules),game_(game),before_(game),setting_(setting){begin(battle);}
void BattleScreen::begin(const Met& battle){
    if(!game_.boosts.original())game_.assisted=true;
    battle_=rules_.fight(game_,battle,setting_.speed);
    last_.assign(battle_->places(),{});
    end_=Battle::End::no;
    autoBattle_=false;
    runToggle_=false;
    drop();
    look();
    take();
}
void BattleScreen::look(){
    shown_.clear();
    for(std::size_t i=0;i<battle_->places();++i)shown_.push_back(battle_->at(i));
}
std::string BattleScreen::itemName(int number) const {
    const auto* bag=rules_.bag();
    const auto* kind=bag?bag->kindOf(number):nullptr;
    return kind?rules_.name(kind->table,number-kind->first):std::string();
}

// --- The clock ------------------------------------------------------------------------------
void BattleScreen::step(bool runs){
    ++pictures_;
    runs_=runs||runToggle_;
    if(open_==Open::wheels)++turned_;
    if(open_==Open::results)return;
    if(!shows_.empty()){
        if(++at_<shows_.front().length)return;
        apply(shows_.front());
        shows_.pop_front();at_=0;
        if(shows_.empty()){look();deed_={};}
        return;
    }
    if(end_!=Battle::End::no){finish();return;}
    if(!stands()){
        battle_->tick(runs_);
        for(int i=0;i<64&&shows_.empty()&&battle_->act();++i)take();
        if(shows_.empty())look();
        if(battle_->end()!=Battle::End::no)end_=battle_->end();
    }
    if(end_!=Battle::End::no){drop();return;}
    const auto& ready=battle_->ready();
    if(who_>=0&&std::find(ready.begin(),ready.end(),who_)==ready.end())drop(); // whoever was asked can no longer act
    if(open_==Open::targets){ // whom the hand was on may be gone
        aims_=battle_->aims(std::size_t(who_),order_);
        aimed_&=aims_.at;
        if(!aimed_)aim();
    }
    if(who_<0)ask();
    if(autoBattle_&&who_>=0&&open_==Open::commands)autoAct();
}
void BattleScreen::autoAct(){
    const auto place=std::size_t(who_);
    const auto pickTarget=[&](const Order& candidate)->std::uint32_t{
        const auto how=battle_->aims(place,candidate);
        if(!how.at)return 0;
        if(!how.hand||how.everybody)return how.at;
        if(candidate.at&&(candidate.at&how.at)){
            // Keep prior target(s) if still alive/valid.
            std::uint32_t alive=0;
            for(std::size_t i=0;i<shown_.size();++i)if((candidate.at&how.at&bit(i))&&!battle_->at(i).down)alive|=bit(i);
            if(alive)return alive;
        }
        std::uint32_t side=0;
        for(std::size_t i=0;i<shown_.size();++i)if(how.at&bit(i)&&battle_->at(i).foe==how.foes)side|=bit(i);
        if(!side)side=how.at;
        if(how.all)return side;
        if(!how.foes&&(side&bit(place)))return bit(place);
        for(std::size_t i=0;i<shown_.size();++i)if((side&bit(i))&&!battle_->at(i).down)return bit(i);
        return side&(~side+1);
    };
    const auto tryOrder=[&](Order candidate)->bool{
        candidate.who=who_;
        if(candidate.second>=0){
            Order secondAsk=candidate;secondAsk.what=candidate.second;secondAsk.at=candidate.secondAt;
            candidate.secondAt=pickTarget(secondAsk);
        }
        candidate.at=pickTarget(candidate);
        if(!candidate.at)return false;
        if(battle_->order(candidate)){drop();return true;}
        return false;
    };
    if(place<last_.size()&&last_[place].order){
        Order repeated=*last_[place].order;
        // Skip wheel-based orders in auto-battle; repeat simple commands/spells/items.
        if(repeated.stops.empty()&&tryOrder(repeated))return;
    }
    // Fall back to the first usable non-list command (typically Attack).
    for(const auto& cmd:commands()){
        if(!battle_->can(place,cmd))continue;
        Order fallback;fallback.who=who_;fallback.command=cmd.number;
        if(!battle_->choices(place,fallback).empty()||battle_->sum(place,fallback)!=0)continue;
        if(!battle_->wheels(place,fallback).empty())continue;
        if(tryOrder(fallback))return;
    }
    // Otherwise disable auto-battle so the player can choose manually.
    autoBattle_=false;
}
void BattleScreen::ask(){
    const auto& ready=battle_->ready();
    if(ready.empty())return;
    who_=ready.front();
    open_=Open::commands;
    order_=Order{};order_.who=who_;second_=false;beside_=-1;
    const auto many=commands().size();
    command_=many?std::min(last_[std::size_t(who_)].command,many-1):0;
    cursor_=command_;
    if(!many&&!battle_->besides(std::size_t(who_)).empty())beside_=0;
}
void BattleScreen::drop(){
    who_=-1;open_=Open::nothing;order_=Order{};second_=false;all_=false;aimed_=0;beside_=-1;cursor_=0;
    choices_.clear();wheels_.clear();
}

// --- What happened, one thing after the other -------------------------------------------------
void BattleScreen::take(){
    using Kind=Happening::Kind;
    std::uint32_t met=0; // whom the last group has a number for
    const auto fresh=[&](int length){shows_.push_back({{},{},length});met=0;};
    const auto words=[&](std::string text){
        fresh(std::max<int>(wordsLeast,int(text.size())*stepsALetter+30));
        shows_.back().text=std::move(text);
    };
    bool open=false; // a group that more can join
    for(auto& h:battle_->take()){
        switch(h.kind){
        case Kind::acts:fresh(actsFor);shows_.back().all.push_back(std::move(h));open=false;break;
        case Kind::hurts:case Kind::heals:case Kind::misses:
            if(!open||(h.whom>=0&&met&bit(std::size_t(h.whom)))){fresh(hitsFor);open=true;}
            if(h.whom>=0)met|=bit(std::size_t(h.whom));
            shows_.back().all.push_back(std::move(h));
            break;
        case Kind::falls:case Kind::rises:case Kind::leaves:case Kind::joins:case Kind::statuses:
            if(!open){fresh(h.kind==Kind::statuses?1:fallsFor);open=true;}
            shows_.back().length=std::max(shows_.back().length,h.kind==Kind::statuses?1:fallsFor);
            shows_.back().all.push_back(std::move(h));
            break;
        case Kind::words:words(h.text);open=false;break;
        case Kind::takes:if(const auto name=itemName(h.what);!name.empty())words((h.who>=0&&!battle_->at(std::size_t(h.who)).foe?"Got ":"Has ")+name+".");open=false;break;
        case Kind::ends:break;
        }
    }
    if(!shows_.empty()&&at_==0&&!shows_.front().all.empty()&&shows_.front().all.front().kind==Kind::acts){
        const auto& h=shows_.front().all.front();
        deed_={h.who,h.command,h.text};
    }
}
void BattleScreen::apply(const Show& show){
    using Kind=Happening::Kind;
    for(const auto& h:show.all){
        if(h.whom<0||std::size_t(h.whom)>=shown_.size())continue;
        auto& one=shown_[std::size_t(h.whom)];
        const auto now=battle_->at(std::size_t(h.whom));
        const long long by=h.kind==Kind::heals?h.number:-h.number;
        switch(h.kind){
        case Kind::hurts:case Kind::heals:
            if(h.magic)one.mp=int(std::clamp<long long>(one.mp+by,0,one.mpMost));
            else one.hp=std::clamp<long long>(one.hp+by,0,one.hpMost);
            break;
        case Kind::falls:one.down=true;one.hp=0;break;
        case Kind::rises:one.down=false;one.hp=now.hp;break;
        case Kind::leaves:one.there=false;break;
        case Kind::joins:one=now;break;
        case Kind::statuses:one.statuses=now.statuses;one.ailments=now.ailments;break;
        default:break;
        }
    }
    if(shows_.size()>1&&!shows_[1].all.empty()&&shows_[1].all.front().kind==Kind::acts){
        const auto& h=shows_[1].all.front();
        deed_={h.who,h.command,h.text};
    }
}

// --- An order, a piece at a time ---------------------------------------------------------------
std::vector<Command> BattleScreen::commands() const {
    std::vector<Command> out;
    if(who_>=0)for(const auto& c:battle_->abilities(std::size_t(who_)).menu)if(c)out.push_back(*c);
    return out;
}
int BattleScreen::face(std::size_t wheel) const {
    if(wheel>=wheels_.size()||wheels_[wheel].faces.empty())return 0;
    if(wheel<order_.stops.size())return order_.stops[wheel];
    return int((turned_/turnsEvery+long(wheel)*2)%long(wheels_[wheel].faces.size())); // each a little on from the one before it
}
int BattleScreen::columns() const {return open_==Open::list?2:1;}
void BattleScreen::choose(){
    const auto place=std::size_t(who_);
    switch(open_){
    case Open::commands:{
        const auto all=beside_>=0?battle_->besides(place):commands();
        const auto at=beside_>=0?std::size_t(beside_):cursor_;
        if(at>=all.size()||!battle_->can(place,all[at])){event_=Menu::Event::refused;return;}
        order_=Order{};order_.who=who_;order_.command=all[at].number;second_=false;
        if(beside_<0)last_[place].command=command_=cursor_;
        after(Open::commands);
        return;
    }
    case Open::list:
        if(cursor_>=choices_.size()||!choices_[cursor_].can){event_=Menu::Event::refused;return;}
        if(second_)order_.second=choices_[cursor_].number;
        else{order_.what=choices_[cursor_].number;first_=cursor_;last_[place].line=cursor_;}
        after(Open::list);
        return;
    case Open::sum:after(Open::sum);return;
    case Open::wheels:
        order_.stops.push_back(face(order_.stops.size()));
        if(order_.stops.size()==wheels_.size())after(Open::wheels);
        return;
    case Open::targets:
        (second_?order_.secondAt:order_.at)=aimed_;
        after(Open::targets);
        return;
    default:event_=Menu::Event::refused;
    }
}
// What an order still needs, in the order the player is asked: what of the command, how much, whom, the second of two, the wheels.
void BattleScreen::after(Open done){
    const auto place=std::size_t(who_);
    if(done==Open::commands){
        choices_=battle_->choices(place,order_);
        if(!choices_.empty()){
            open_=Open::list;
            cursor_=last_[place].command==command_&&beside_<0?std::min(last_[place].line,choices_.size()-1):0;
            return;
        }
        if(const auto most=battle_->sum(place,order_)){open_=Open::sum;order_.what=int(std::min<long long>(most,1));return;}
        aim();
        return;
    }
    if(done==Open::list||done==Open::sum){aim();return;}
    if(done==Open::targets){
        if(!second_&&battle_->twice(place,order_)){
            auto left=battle_->choices(place,order_);
            if(std::any_of(left.begin(),left.end(),[](const Choice& c){return c.can;})){
                choices_=std::move(left);second_=true;open_=Open::list;cursor_=std::min(first_,choices_.size()-1);
                return;
            }
        }
        wheels_=battle_->wheels(place,order_);
        if(!wheels_.empty()){open_=Open::wheels;turned_=0;return;}
    }
    give();
}
void BattleScreen::aim(){
    const auto place=std::size_t(who_);
    auto asked=order_;
    if(second_)asked.what=order_.second;
    aims_=battle_->aims(place,asked);
    all_=aims_.all;
    if(!aims_.at){event_=Menu::Event::refused;back();return;}
    if(!aims_.hand||aims_.everybody){
        aimed_=aims_.at;
        (second_?order_.secondAt:order_.at)=aimed_;
        after(Open::targets);
        return;
    }
    open_=Open::targets;
    std::uint32_t side=0;
    for(std::size_t i=0;i<shown_.size();++i)if(aims_.at&bit(i)&&battle_->at(i).foe==aims_.foes)side|=bit(i);
    if(!side)side=aims_.at;
    if(all_)aimed_=side;
    else{
        aimed_=side&(~side+1); // the first of them; of the own side whoever is asked
        if(!aims_.foes&&side&bit(place))aimed_=bit(place);
        else for(std::size_t i=0;i<shown_.size();++i)if(side&bit(i)&&!battle_->at(i).down){aimed_=bit(i);break;}
    }
}
void BattleScreen::give(){
    const auto placed=order_;
    if(battle_->order(order_)){
        if(placed.who>=0&&std::size_t(placed.who)<last_.size())last_[std::size_t(placed.who)].order=placed;
        drop();event_=Menu::Event::ok;
    }else{drop();event_=Menu::Event::refused;}
}
void BattleScreen::back(){
    const auto place=std::size_t(who_);
    switch(open_){
    case Open::list:
        if(second_){ // to whom the first is for
            second_=false;order_.second=-1;order_.secondAt=0;
            aim();
            return;
        }
        [[fallthrough]];
    case Open::sum:open_=Open::commands;cursor_=command_;order_.what=-1;choices_.clear();return;
    case Open::targets:
        if(second_){choices_=battle_->choices(place,order_);open_=Open::list;cursor_=0;for(std::size_t i=0;i<choices_.size();++i)if(choices_[i].number==order_.second)cursor_=i;order_.second=-1;return;}
        {
            auto asked=order_;asked.what=-1;
            choices_=battle_->choices(place,asked);
            if(!choices_.empty()){open_=Open::list;cursor_=std::min(first_,choices_.size()-1);order_.what=-1;return;}
            if(battle_->sum(place,asked)){open_=Open::sum;return;}
        }
        open_=Open::commands;cursor_=command_;
        return;
    default:return; // a wheel that turns is stopped
    }
}
bool BattleScreen::stand(std::size_t line){
    switch(open_){
    case Open::commands:if(line>=commands().size())return false;beside_=-1;cursor_=line;return true;
    case Open::list:if(line>=choices_.size())return false;cursor_=line;return true;
    case Open::targets:{
        if(line>=shown_.size()||!(aims_.at&bit(line)))return false;
        if(!all_){aimed_=bit(line);return true;}
        const bool foe=battle_->at(line).foe;
        aimed_=0;
        for(std::size_t i=0;i<shown_.size();++i)if(aims_.at&bit(i)&&battle_->at(i).foe==foe)aimed_|=bit(i);
        return true;
    }
    default:return false;
    }
}
bool BattleScreen::move(Key key){
    const auto place=std::size_t(who_);
    const bool up=key==Key::up,down=key==Key::down,left=key==Key::left,right=key==Key::right;
    if(open_==Open::commands){
        const auto many=commands().size();
        const auto besides=battle_->besides(place);
        const std::size_t rows=std::size_t(commandRows),column=cursor_/rows,last=many?(many-1)/rows:0;
        if(beside_>=0){ // back onto the menu, from the side it lies at
            if(many&&((beside_==0&&right)||(beside_==1&&left))){beside_=-1;return true;}
            if(!many&&besides.size()>1&&(left||right)){beside_=!beside_;return true;}
            return false;
        }
        if(up||down){
            const std::size_t top=column*rows,here=std::min(rows,many-top);
            cursor_=top+(cursor_-top+(down?1:here-1))%here;
            return here>1;
        }
        if(left){if(column>0){cursor_-=rows;return true;}if(!besides.empty()){beside_=0;return true;}return false;}
        if(right){if(column<last){cursor_=std::min(cursor_+rows,many-1);return true;}if(besides.size()>1){beside_=1;return true;}return false;}
        return false;
    }
    if(open_==Open::list){
        const std::size_t many=choices_.size(),wide=std::size_t(columns()),old=cursor_;
        if(up)cursor_=cursor_>=wide?cursor_-wide:cursor_;
        else if(down)cursor_=cursor_+wide<many?cursor_+wide:cursor_/wide<(many-1)/wide?many-1:cursor_;
        else if(left)cursor_=cursor_?cursor_-1:0;
        else if(right)cursor_=std::min(cursor_+1,many-1);
        else if(key==Key::previous)cursor_=cursor_>8*wide?cursor_-8*wide:0;
        else if(key==Key::next)cursor_=std::min(cursor_+8*wide,many-1);
        return cursor_!=old;
    }
    if(open_==Open::sum){
        const long long most=battle_->sum(place,order_),old=order_.what,by=left||right?1:key==Key::previous||key==Key::next?1000:100;
        order_.what=int(std::clamp<long long>(old+(up||right||key==Key::next?by:-by),1,most));
        return order_.what!=old;
    }
    if(open_==Open::targets){
        // Up and Down go through the side the hand is on, Left and Right to the other one; the other side lies to the left.
        std::uint32_t sides[2]={0,0};
        for(std::size_t i=0;i<shown_.size();++i)if(aims_.at&bit(i))sides[battle_->at(i).foe]|=bit(i);
        const bool foe=(aimed_&sides[1])!=0;
        if(key==Key::order||key==Key::next||key==Key::previous){ // one or all
            if(!aims_.either)return false;
            all_=!all_;
            if(all_)aimed_=sides[foe];else aimed_&=~aimed_+1;
            return true;
        }
        if(left||right){
            const bool to=left;
            if(to==foe||!sides[to])return false;
            aimed_=all_?sides[to]:sides[to]&(~sides[to]+1);
            return true;
        }
        if(all_||count(sides[foe])<2)return false;
        std::size_t at=0;while(!(aimed_&bit(at)))++at;
        do at=(at+(down?1:shown_.size()-1))%shown_.size();while(!(sides[foe]&bit(at)));
        aimed_=bit(at);
        return true;
    }
    return false;
}
bool BattleScreen::press(Key key){
    event_=Menu::Event::none;
    if(open_==Open::results){
        if(key!=Key::ok&&key!=Key::back)return true;
        event_=Menu::Event::ok;
        if(++leaf_<leaves_.size())return true;
        left_=true;
        return false;
    }
    if(open_==Open::nothing){
        if(key==Key::ok&&!shows_.empty()&&!shows_.front().text.empty()&&at_>8)at_=shows_.front().length; // words that are read
        return !left_;
    }
    switch(key){
    case Key::ok:event_=Menu::Event::ok;choose();break;
    case Key::back:
        if(open_==Open::commands||open_==Open::wheels){if(beside_>=0&&!commands().empty()){beside_=-1;event_=Menu::Event::back;}break;}
        event_=Menu::Event::back;back();
        break;
    case Key::next:case Key::previous:
        if(open_==Open::commands){ // somebody else who is ready is asked first
            const auto& ready=battle_->ready();
            const auto at=std::find(ready.begin(),ready.end(),who_);
            if(ready.size()>1&&at!=ready.end()){
                const auto many=ready.size(),here=std::size_t(at-ready.begin());
                last_[std::size_t(who_)].command=cursor_;
                const int next=ready[(here+(key==Key::next?1:many-1))%many];
                drop();ask();who_=next;order_.who=next;
                const auto all=commands().size();
                beside_=all?-1:0;cursor_=command_=all?std::min(last_[std::size_t(next)].command,all-1):0;
                event_=Menu::Event::move;
            }
            break;
        }
        [[fallthrough]];
    default:if(move(key))event_=Menu::Event::move;
    }
    return true;
}

// --- When it is over -----------------------------------------------------------------------------
void BattleScreen::finish(){
    const auto next=battle_->next();
    const auto line=[](std::string text,bool heading=false){Menu::Line l;l.text=std::move(text);l.heading=heading;return l;};
    leaves_.clear();leaf_=0;
    if(end_==Battle::End::lost){
        battle_->settle(game_);
        if(!setting_.keepDefeat){
            const auto chance=game_.chance;
            game_=before_;game_.chance=chance;
        }
        leaves_.push_back({"The party has fallen",{}});
        if(!setting_.ends&&!setting_.keepDefeat)leaves_.back().lines.push_back(line("Everything is as it was before the battle."));
        open_=Open::results;
        return;
    }
    const auto got=battle_->settle(game_);
    look();
    if(end_==Battle::End::won){
        if(next>=0){begin({next,false});return;}
        const auto number=[](std::uint32_t n){return std::to_string(n);};
        Leaf sums{"Victory",{line("Experience "+number(got.experience)),line("AP "+number(got.points)),line("Gil "+number(got.gil))}};
        for(const int item:got.items){
            const auto name=itemName(item);
            const auto same=std::find_if(sums.lines.begin()+3,sums.lines.end(),[&](const Menu::Line& l){return l.text.compare(0,name.size(),name)==0;});
            if(name.empty())continue;
            if(same==sums.lines.end())sums.lines.push_back(line(name));
            else{const auto at=same->text.rfind(" x ");same->text=name+" x "+std::to_string(at==std::string::npos?2:std::stoi(same->text.substr(at+3))+1);}
        }
        leaves_.push_back(std::move(sums));
        const auto materia=[&](int row){return rules_.stones()?rules_.name(rules_.stones()->table(),row):std::string();};
        for(const auto& one:got.grown){
            Leaf leaf{rules_.name("characters",one.character),{}};
            if(one.to>one.from)leaf.lines.push_back(line("Level "+std::to_string(one.from)+" to "+std::to_string(one.to)));
            for(const int row:one.breaks)leaf.lines.push_back(line("Learned "+(rules_.limit()?rules_.name(rules_.limit()->table(),row):std::string())));
            if(rules_.abilities()&&!one.learnt.empty())for(const auto& c:game_.characters)if(c.row==one.character){
                for(const auto& [place,ability]:rules_.abilities()->list(c))if(std::find(one.learnt.begin(),one.learnt.end(),place)!=one.learnt.end())leaf.lines.push_back(line("Learned "+rules_.name(ability.table,ability.row)));
                break;
            }
            for(const int row:one.stones)leaf.lines.push_back(line(materia(row)+" rose"));
            for(const int row:one.born)leaf.lines.push_back(line("A new "+materia(row)+" was born"));
            if(!leaf.lines.empty())leaves_.push_back(std::move(leaf));
        }
    }else if(end_==Battle::End::stopped)leaves_.push_back({"Battle ended",{}});
    else leaves_.push_back({"Got away",{line("The battle was left.")}});
    open_=Open::results;
}
}
