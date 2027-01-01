#include "travel.h"
#include "core/parties.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <stdexcept>

namespace seraph::neutral {
namespace {
[[noreturn]] void wrong(const std::string& what){throw std::runtime_error("The module's table exits "+what+" Build the module again.");}
// A column of numbers of any size; nullptr when the table has none of that name.
const Column* numbers(const Table& t,std::string_view name){
    const auto* c=t.find(name);
    if(c&&(c->kind==ColumnKind::text||c->kind==ColumnKind::list))wrong("has a column "+std::string(name)+" that holds no numbers.");
    return c;
}
}

Ways::Ways(const Tables& tables){
    const auto* maps=tables.find("maps");
    const auto* file=maps?maps->find("map"):nullptr;
    if(!file||file->kind!=ColumnKind::text)return;
    files_=file->texts;
    places_.resize(files_.size());
    if(const auto* title=maps->find("title");title&&title->kind==ColumnKind::text)places_=title->texts; // what a place is called
    const auto* exits=tables.find("exits");
    if(!exits||!exits->find("way"))return;
    const auto need=[&](std::string_view name){const auto* c=numbers(*exits,name);if(!c)wrong("has no column "+std::string(name)+".");return c;};
    const Column *map=need("map"),*x=need("x"),*y=need("y"),*toMap=need("to_map"),*toX=need("to_x"),*toY=need("to_y"),*way=need("way");
    const Column *wide=numbers(*exits,"wide"),*high=numbers(*exits,"high"),*remembers=numbers(*exits,"remembers"),
        *there=numbers(*exits,"there"),*asked=numbers(*exits,"asked"),*facing=numbers(*exits,"facing_to"),*level=numbers(*exits,"level"),*toLevel=numbers(*exits,"to_level"),
        *by=numbers(*exits,"by"),*rides=numbers(*exits,"rides");
    const WhenColumns when(*exits);
    on_.resize(files_.size());
    for(std::size_t i=0;i<exits->rows;++i){
        const auto or_=[&](const Column* c,std::int64_t otherwise){return c?c->number(i):otherwise;};
        const auto from=map->number(i),kind=way->number(i),across=or_(wide,1),down=or_(high,1),looks=or_(facing,4),on=or_(level,-1),onto=or_(toLevel,0);
        if(from<0||std::size_t(from)>=files_.size()||kind<0||kind>2||across<1||across>1024||down<1||down>1024||looks<0||looks>4||on<-1||on>3||onto<0||onto>3||
           toMap->number(i)>=std::int64_t(files_.size())||std::abs(x->number(i))>4096||std::abs(y->number(i))>4096||
           std::abs(toX->number(i))>4096||std::abs(toY->number(i))>4096||or_(by,0)<0||or_(by,0)>65535)
            wrong("says something in row "+std::to_string(i)+" that no way of a module is.");
        if(!or_(there,1))continue;
        Way w;
        w.map=int(from);w.x=int(x->number(i));w.y=int(y->number(i));w.wide=int(across);w.high=int(down);
        w.toMap=int(std::max<std::int64_t>(-1,toMap->number(i)));w.toX=int(toX->number(i));w.toY=int(toY->number(i));
        w.when=when.row(i);w.kind=Way::Kind(kind);w.remembers=or_(remembers,1)!=0;w.asked=or_(asked,0)!=0;w.facing=int(looks);w.level=int(on);w.toLevel=int(onto);w.by=unsigned(or_(by,0));w.rides=w.by&&or_(rides,0)!=0;
        on_[std::size_t(from)].push_back(ways_.size());ways_.push_back(w);
    }
}
int Ways::row(const std::string& map) const {
    const auto at=std::find(files_.begin(),files_.end(),map);
    return map.empty()||at==files_.end()?-1:int(at-files_.begin());
}
const std::string& Ways::file(int row) const {
    static const std::string none;
    return row<0||std::size_t(row)>=files_.size()?none:files_[std::size_t(row)];
}
const std::string& Ways::place(int row) const {
    static const std::string none;
    return row<0||std::size_t(row)>=places_.size()?none:places_[std::size_t(row)];
}
const Way* Ways::at(int row,int x,int y,bool asked,int level,const Story& story,int vehicle,bool enters) const {
    if(row<0||std::size_t(row)>=on_.size())return nullptr;
    for(const auto i:on_[std::size_t(row)])
        if(ways_[i].asked==asked&&(ways_[i].level<0||ways_[i].level==level)&&ways_[i].holds(x,y)&&(ways_[i].by?vehicle>=0&&(ways_[i].by>>vehicle&1):vehicle<0||enters)&&ways_[i].when.holds(story))return &ways_[i];
    return nullptr;
}
const Way* Ways::into(int row,int vehicle) const {
    for(const auto& w:ways_)if(w.kind==Way::Kind::to&&w.remembers&&w.toMap==row&&w.map!=row&&(vehicle<0?!w.by:(w.by>>vehicle&1))&&!file(w.map).empty())return &w;
    return nullptr;
}
std::vector<const Way*> Ways::onMap(int row,int level,const Story& story) const {
    std::vector<const Way*> out;
    if(row<0||std::size_t(row)>=on_.size())return out;
    for(const auto i:on_[std::size_t(row)]){
        const auto& w=ways_[i];
        if((level<0||w.level<0||w.level==level)&&w.when.holds(story))out.push_back(&w);
    }
    return out;
}

Traveller::Traveller(const Module& module):module_(module),ways_(module.tables),residents_(module.tables),fights_(module.tables),vehicles_(module.tables),walker_(std::make_unique<Walker>(module)){
    figure_=figureOfCharacter(module.tables,std::size_t(module.ruleset.startParty.front())); // the walker above has refused a module that begins with nobody
    map_=ways_.row(module.startMap);
    waters_=std::make_shared<const Waters>(vehicles_.waters(map_,walker_->map()));
    ready();
    settle(gather(map_,*walker_,0));
}
std::unique_ptr<Crowd> Traveller::gather(int row,const Walker& walker,int arrivals) const {
    return std::make_unique<Crowd>(module_.folder,module_.tables,residents_,row,arrivals,walker.map(),
        [&walker](int x,int y,unsigned d,int level){return walker.may(x,y,d,level);},
        [this,row](int x,int y,int level){return ways_.at(row,x,y,false,level,story())||ways_.at(row,x,y,true,level,story());},story());
}
void Traveller::settle(std::unique_ptr<Crowd> crowd){
    crowd_=std::move(crowd);
    guards_=Guards(module_.folder,module_.tables,fights_,map_,walker_->map());
    walker_->setTaken([this,who=crowd_.get()](int x,int y,int level){return who->taken(x,y,level)||(game_&&guards_.at(*game_,x,y));});
}
const std::string& Traveller::place() const {return ways_.place(map_);}
void Traveller::setThroughWalls(bool on){walker_->setThroughWalls(on);if(next_)next_->setThroughWalls(on);}
std::unique_ptr<Walker> Traveller::open(int row) const {
    return std::make_unique<Walker>(module_.folder,loadModuleMap(module_.folder,ways_.file(row)),figure_);
}

bool Traveller::leads(const Way& way) const {
    if(way.kind==Way::Kind::back)return !behind_.empty()||ways_.into(map_);
    return !ways_.file(way.toMap).empty();
}
void Traveller::setGame(Game* game){game_=game;fleet_=game?&game->fleet:&own_;if(game)story_=&game->story;ready();}
void Traveller::ready(){
    const auto& all=vehicles_.all();
    if(fleet_->all.size()==all.size()&&std::equal(all.begin(),all.end(),fleet_->all.begin(),[](const Vehicle& v,const Fleet::One& one){return v.name==one.name;}))return;
    auto now=vehicles_.begun(ways_.files());
    for(std::size_t i=0;i<fleet_->all.size();++i)for(std::size_t k=0;k<now.all.size();++k)if(now.all[k].name==fleet_->all[i].name){now.all[k]=fleet_->all[i];if(int(i)==fleet_->in)now.in=int(k);}
    *fleet_=std::move(now);
}
const ImagePixels& Traveller::craft(const std::string& sheet) const {
    const auto found=crafts_.find(sheet);
    return found!=crafts_.end()?found->second:crafts_.emplace(sheet,figureSheet(module_.folder,sheet)).first->second;
}
void Traveller::dress(Walker& walker,const std::shared_ptr<const Waters>& waters,const Fleet& fleet) const {
    if(fleet.in<0){walker.setCrosses({});walker.wear(figure_,figureSheet(module_.folder,figure_.name));return;}
    walker.setCrosses([waters,in=fleet.in](int x,int y){return waters->crosses(in,x,y);});
    const auto& figure=vehicles_.all()[std::size_t(fleet.in)].figure;
    walker.wear(figure,craft(figure.name));
}
int Traveller::waiting(const Fleet& fleet,int row,int x,int y,Boards how) const {
    const auto& file=ways_.file(row);
    if(file.empty())return -1;
    for(std::size_t i=0;i<fleet.all.size();++i){
        const auto& one=fleet.all[i];
        const auto in=vehicles_.all()[i].in;
        if(one.here&&one.x==x&&one.y==y&&one.map==file&&(how==Boards::ask?in==Vehicle::In::asked:in==Vehicle::In::step||(how==Boards::none&&in==Vehicle::In::carried)))return int(i);
    }
    return -1;
}
void Traveller::leave(Fleet& fleet,int x,int y,bool beforeDoor) const {
    if(fleet.in<0)return;
    const auto& v=vehicles_.all()[std::size_t(fleet.in)];
    auto& one=fleet.all[std::size_t(fleet.in)];
    const bool carried=v.in==Vehicle::In::carried;
    one.here=beforeDoor||carried||v.waits;
    one.map.clear();one.x=one.y=0;
    if(beforeDoor||(v.waits&&!carried)){one.map=ways_.file(map_);one.x=x;one.y=y;}
    fleet.in=-1;
}
void Traveller::sit(Fleet& fleet,int vehicle){
    auto& one=fleet.all[std::size_t(vehicle)];
    one.here=true;one.map.clear();one.x=one.y=0;
    fleet.in=vehicle;
}
void Traveller::begin(unsigned direction){
    const auto& all=vehicles_.all();
    if(all.empty())return;
    const int in=fleet_->in,x=walker_->x(),y=walker_->y();
    const auto [i,j]=walker_->map().next(x,y,direction,walker_->level());
    if(in>=0&&all[std::size_t(in)].leavesByAsking)return; // it goes where it crosses, over whatever waits there
    if(const int waits=waiting(*fleet_,map_,i,j,Boards::step);waits>=0){
        if(in>=0){leave(*fleet_,x,y,false);dress(*walker_,waters_,*fleet_);}
        boards_=waits;walker_->allow(i,j);
        return;
    }
    if(in<0?walker_->passes(direction):waters_->crosses(in,i,j))return;
    for(std::size_t k=0;k<all.size();++k)if(int(k)!=in&&all[k].in==Vehicle::In::carried&&fleet_->all[k].here&&waters_->crosses(int(k),i,j)){
        if(in>=0)leave(*fleet_,x,y,false);
        sit(*fleet_,int(k));dress(*walker_,waters_,*fleet_);
        return;
    }
    if(in>=0&&letsOut(in,i,j)&&walker_->may(x,y,direction,walker_->level())&&walker_->passes(direction)){leave(*fleet_,x,y,false);dress(*walker_,waters_,*fleet_);}
}
bool Traveller::askVehicle(){
    const auto& all=vehicles_.all();
    const int in=fleet_->in,x=walker_->x(),y=walker_->y();
    if(all.empty())return false;
    if(in<0){
        const int waits=waiting(*fleet_,map_,x,y,Boards::ask);
        if(waits<0)return false;
        said_.clear();sit(*fleet_,waits);dress(*walker_,waters_,*fleet_);
        return true;
    }
    const auto& v=all[std::size_t(in)];
    if(const auto* way=ways_.at(map_,x,y,true,walker_->level(),story(),in,v.enters);way&&take(*way))return true;
    if(const int to=waters_->divesTo(in,x,y);to>=0){
        Way dive;
        dive.map=map_;dive.x=x;dive.y=y;dive.toMap=to;dive.toX=x;dive.toY=y;dive.remembers=false;dive.by=1u<<in;dive.rides=true;
        if(take(dive))return true;
    }
    if(v.becomes>=0&&waters_->letsOut(in,x,y)){
        said_.clear();
        fleet_->all[std::size_t(in)]={v.name,false,{},0,0};
        sit(*fleet_,v.becomes);dress(*walker_,waters_,*fleet_);
        return true;
    }
    if(!v.leavesByAsking||!letsOut(in,x,y))return false;
    said_.clear();leave(*fleet_,x,y,false);dress(*walker_,waters_,*fleet_);
    return true;
}
std::string Traveller::offer() const {
    if(dark_||walker_->walking()||vehicles_.all().empty())return {};
    const auto& all=vehicles_.all();
    const int in=fleet_->in,x=walker_->x(),y=walker_->y();
    if(in<0){const int waits=waiting(*fleet_,map_,x,y,Boards::ask);return waits<0?std::string():"take "+all[std::size_t(waits)].name;}
    if(const int to=waters_->divesTo(in,x,y);to>=0&&!ways_.file(to).empty())return "to "+(ways_.place(to).empty()?ways_.file(to):ways_.place(to));
    const auto& v=all[std::size_t(in)];
    if(v.becomes>=0&&waters_->letsOut(in,x,y))return all[std::size_t(v.becomes)].name;
    return v.leavesByAsking&&letsOut(in,x,y)?"get out here":std::string();
}
std::vector<bool> Traveller::shore() const {
    const auto& land=walker_->map();
    const auto size=land.at(0,land.height);
    std::vector<bool> out(size),seen(size*land.levels.size());
    struct Stand {int x=0,y=0,level=0;};
    std::deque<Stand> todo;
    const auto add=[&](Stand s){const auto n=std::size_t(s.level)*size+land.at(s.x,s.y);if(!seen[n]){seen[n]=true;todo.push_back(s);}};
    add({walker_->x(),walker_->y(),walker_->level()});
    while(!todo.empty()){
        const auto now=todo.front();todo.pop_front();
        for(unsigned d=0;d<4;++d){
            const auto to=land.next(now.x,now.y,d,now.level);
            if(!land.inside(to.x,to.y))continue;
            out[land.at(to.x,to.y)]=true;
            if(!walker_->may(now.x,now.y,d,now.level))continue; // what lies behind a closed square is reached by a way at most
            const int level=land.lifted(to.x,to.y,now.level);
            if(const auto* way=ways_.at(map_,to.x,to.y,false,level,story());way&&leads(*way))continue;
            add({to.x,to.y,level});
        }
    }
    return out;
}
std::string Traveller::call(std::size_t vehicle){
    const auto& v=vehicles_.all().at(vehicle);
    if(fleet_->in>=0)return "Get out of what you are in first: "+vehicles_.all()[std::size_t(fleet_->in)].name+".";
    if(dark_||walker_->walking()||ways_.file(map_).empty())return "Not now.";
    auto& one=fleet_->all[vehicle];
    if(v.in==Vehicle::In::carried){one={v.name,true,{},0,0};return v.name+": the party has it with it now.";}
    const auto& land=walker_->map();
    const int x=walker_->x(),y=walker_->y(),wide=land.width;
    using Rank=std::array<long,6>; // the least comes first
    std::optional<std::pair<Rank,std::pair<int,int>>> best;
    const auto offers=[&](long body,long top,long left,int i,int j){
        const Rank rank{-body,top,left,std::labs(long(i)-x)+std::labs(long(j)-y),j,i};
        if(!best||rank<best->first)best={{rank,{i,j}}};
    };
    if(v.in==Vehicle::In::asked){
        for(int j=0;j<land.height;++j)for(int i=0;i<wide;++i)if(letsOut(int(vehicle),i,j))offers(0,0,0,i,j);
    }else{
        // Of the waters that touch the land one can walk on the largest, and there the square nearest to the party.
        const auto beside=shore();
        std::vector<bool> seen(beside.size());
        for(int top=0;top<land.height;++top)for(int left=0;left<wide;++left){
            if(seen[land.at(left,top)]||!waters_->crosses(int(vehicle),left,top))continue;
            std::vector<std::pair<int,int>> body{{left,top}};
            seen[land.at(left,top)]=true;
            for(std::size_t n=0;n<body.size();++n)for(unsigned d=0;d<4;++d){
                const auto to=land.next(body[n].first,body[n].second,d);
                if(waters_->crosses(int(vehicle),to.x,to.y)&&!seen[land.at(to.x,to.y)]){seen[land.at(to.x,to.y)]=true;body.push_back({to.x,to.y});}
            }
            for(const auto& [i,j]:body)if(beside[land.at(i,j)])offers(long(body.size()),top,left,i,j);
        }
    }
    if(!best)return v.name+": there is no place on this map where one could board it.";
    if(v.becomes>=0)fleet_->all[std::size_t(v.becomes)]={vehicles_.all()[std::size_t(v.becomes)].name,false,{},0,0};
    const auto [i,j]=best->second;
    one={v.name,true,ways_.file(map_),i,j};
    const auto steps=[](int n,const char* less,const char* more){return std::to_string(std::abs(n))+(std::abs(n)==1?" square ":" squares ")+(n<0?less:more);};
    const int across=i-x,down=j-y;
    return v.name+(across||down?" waits "+(across?steps(across,"to the west","to the east"):std::string())+(across&&down?" and ":"")+(down?steps(down,"to the north","to the south"):std::string())+".":" waits where you stand.");
}

bool Traveller::go(int map,int x,int y,unsigned facing){
    Way way;
    way.toMap=map;way.toX=x;way.toY=y;way.remembers=false;way.facing=int(facing);
    return take(way,true);
}
void Traveller::staged(const Sent& sent){
    follow();
    arrived_=false;
    if(dark_){step(std::nullopt);return;} // nobody moves while the picture changes
    const auto leads=sent.find(-1);
    walker_->send(leads==sent.end()||walker_->walking()?std::nullopt:towards(walker_->x(),walker_->y(),leads->second));
    crowd_->staged(sent);
}
bool Traveller::take(const Way& way,bool there){
    said_.clear();
    const int rides=way.rides?fleet_->in:-1; // in the vehicle, or on foot
    Spot to{way.toMap,way.toX,way.toY,way.toLevel};
    nextFleet_=*fleet_;
    if(rides<0)leave(nextFleet_,walker_->x(),walker_->y(),true);
    if(way.kind==Way::Kind::back){
        if(!behind_.empty())to=behind_.back();
        else if(const auto* in=ways_.into(map_,rides))to={in->map,in->x,in->y,std::max(0,in->level)};
        else{said_="The way out of here leads to a place that is not in the module yet.";return false;}
    }
    if(ways_.file(to.map).empty()){
        const auto& name=ways_.place(to.map);
        said_=name.empty()?"This leads to a place that is not in the module yet.":"This leads to "+name+", which is not in the module yet.";
        return false;
    }
    try{
        next_=open(to.map);
        nextWaters_=std::make_shared<const Waters>(vehicles_.waters(to.map,next_->map()));
        if(rides<0&&!there){ // to the very square, when a vehicle waits there: into it
            int waits=waiting(nextFleet_,to.map,to.x,to.y,Boards::none);
            if(waits<0&&next_->map().blocked(to.x,to.y,next_->map().on(to.level)))waits=waiting(nextFleet_,to.map,to.x,to.y,Boards::ask);
            if(waits>=0)sit(nextFleet_,waits);
        }
        dress(*next_,nextWaters_,nextFleet_);
        const auto facing=way.facing<4?unsigned(way.facing):walker_->facing();
        if(there)next_->place(to.x,to.y,facing,to.level);else next_->stand(to.x,to.y,facing,to.level);
        next_->setThroughWalls(walker_->throughWalls());
        nextCrowd_=gather(to.map,*next_,arrivals_+1);
    }catch(const std::exception& error){next_.reset();said_=error.what();return false;}
    arrival_=to;taken_=way;dark_=1;
    return true;
}
void Traveller::change(){
    switch(taken_->kind){
    case Way::Kind::back:if(!behind_.empty())behind_.pop_back();break;
    case Way::Kind::out:behind_.clear();break;
    case Way::Kind::to:
        if(!taken_->remembers)break;
        behind_.push_back({map_,walker_->x(),walker_->y(),walker_->level()});
        if(behind_.size()>kept)behind_.pop_front();
    }
    walker_=std::move(next_);map_=arrival_.map;taken_.reset();++arrivals_;
    *fleet_=std::move(nextFleet_);waters_=std::move(nextWaters_);
    settle(std::move(nextCrowd_));
}

void Traveller::follow(){
    const int who=game_?leader(*game_):-1;
    if(who<0)return;
    const std::pair now{who,game_->characters[std::size_t(who)].job};
    if(now==walks_)return;
    walks_=now;
    try{
        const auto figure=figureOfCharacter(module_.tables,std::size_t(who),now.second);
        if(figure.name==figure_.name)return;
        const auto sheet=figureSheet(module_.folder,figure.name);
        if(fleet_->in<0)walker_->wear(figure,sheet);
        if(next_&&nextFleet_.in<0)next_->wear(figure,sheet);
        figure_=figure;
    }catch(const std::exception&){} // who has no figure to walk with: whoever walked goes on
}
void Traveller::tick(std::optional<unsigned> direction,bool dash){
    follow();
    crowd_->said();
    arrived_=false;
    const bool still=dark_!=0; // while the picture changes nobody moves
    // Who sits in something quick goes several steps of who walks, a square at most.
    // Animation advances once per 30 Hz game tick (matching regular FFSeraph's single motor tick).
    // Dash applies on foot only; vehicles keep their own `quick` speed.
    const bool onFootDash=dash&&fleet_->in<0;
    const auto many=[&]{return quick_&&!still&&fleet_->in>=0&&boards_<0?std::min(walkSteps,vehicles_.all()[std::size_t(fleet_->in)].quick):1;};
    for(int n=0;n<many()&&(!n||!dark_);++n)step(direction,n==0,onFootDash);
    if(!still&&!dark_)crowd_->tick([this](int x,int y,int level){return walker_->on(x,y,level);});
}
void Traveller::step(std::optional<unsigned> direction,bool advanceAnimation,bool dash){
    if(dark_){
        if(dark_==fade)change();
        if(++dark_>2*fade)dark_=0;
        return;
    }
    const int before=walker_->steps();
    const bool stood=walker_->blocked();
    const auto faced=walker_->facing();
    if(direction&&!walker_->walking())begin(*direction);
    walker_->tick(direction,advanceAnimation,dash&&fleet_->in<0);
    if(walker_->steps()!=before){
        said_.clear();
        if(boards_>=0){sit(*fleet_,std::exchange(boards_,-1));dress(*walker_,waters_,*fleet_);}
        const auto* sits=fleet_->in<0?nullptr:&vehicles_.all()[std::size_t(fleet_->in)];
        if(const auto* way=ways_.at(map_,walker_->x(),walker_->y(),false,walker_->level(),story(),fleet_->in,sits&&sits->enters))take(*way);
        arrived_=arrived_||(!dark_&&(!sits||sits->battles));
    }else if(fleet_->in<0&&walker_->blocked()&&(!stood||walker_->facing()!=faced)){ // against a door that is a closed square, or past the map's edge; once, however long the key is held
        const auto [x,y]=walker_->before();
        if(!walker_->map().blocked(x,y,walker_->level()))return; // only a side is shut
        if(const auto* way=ways_.at(map_,x,y,false,walker_->level(),story()))take(*way);
    }
}
Traveller::Answer Traveller::address(const std::function<bool(const Person&)>& speaks,const std::function<bool(int,int)>& asked){
    if(dark_||walker_->walking())return {};
    if(fleet_->in>=0)return {nullptr,nullptr,ask()}; // from what one sits in one speaks to nobody
    const auto found=crowd_->ask(walker_->x(),walker_->y(),walker_->facing(),walker_->level(),[this](int mark){return opened(mark);},speaks);
    if(found.person||found.chest)return {found.person,found.chest,false};
    if(const auto front=walker_->before();asked&&asked(front.x,front.y))return {nullptr,nullptr,false,nullptr,true};
    if(game_){
        const int x=walker_->x(),y=walker_->y();
        const auto [i,j]=walker_->before();
        const auto* fight=guards_.at(*game_,i,j); // whoever stands there, however the fight begins
        if(!fight)fight=fights_.at(*game_,map_,x,y,true);
        if(!fight)fight=fights_.at(*game_,map_,i,j,true);
        if(fight)return {nullptr,nullptr,false,fight};
    }
    return {nullptr,nullptr,ask()};
}
bool Traveller::ask(){
    if(dark_||walker_->walking())return false;
    if(fleet_->in>=0)return askVehicle();
    const auto* way=ways_.at(map_,walker_->x(),walker_->y(),true,walker_->level(),story());
    if(const auto to=walker_->before();!way)way=ways_.at(map_,to.x,to.y,true,walker_->level(),story());
    return (way&&take(*way))||askVehicle();
}
Whereabouts Traveller::whereabouts() const {
    Whereabouts out{map_<0?module_.startMap:ways_.file(map_),walker_->x(),walker_->y(),walker_->facing(),{},walker_->level()};
    for(const auto& square:behind_)out.behind.push_back({ways_.file(square.map),square.x,square.y,square.level});
    return out;
}
void Traveller::goOn(const Whereabouts& there){
    ready();
    const int row=ways_.row(there.map);
    const auto lost=[&]{auto& one=fleet_->all[std::size_t(std::exchange(fleet_->in,-1))];one={one.name,false,{},0,0};};
    std::unique_ptr<Walker> walker;
    if(row>=0||there.map==module_.startMap)try{
        walker=row>=0?open(row):std::make_unique<Walker>(module_);
        const auto waters=std::make_shared<const Waters>(vehicles_.waters(row,walker->map()));
        try{dress(*walker,waters,*fleet_);walker->stand(there.x,there.y,there.facing,there.level);}
        catch(const std::exception&){ // what one sat in goes nowhere on this map by now: one is on foot
            if(fleet_->in<0)throw;
            lost();dress(*walker,waters,*fleet_);
            walker->stand(there.x,there.y,there.facing,there.level);
        }
    }catch(const std::exception&){walker.reset();}
    const bool found=bool(walker);
    if(!found){
        if(fleet_->in>=0)lost();
        walker=std::make_unique<Walker>(module_);
    }
    walker->setThroughWalls(walker_->throughWalls());
    walker_=std::move(walker);
    map_=found?row:ways_.row(module_.startMap);
    waters_=std::make_shared<const Waters>(vehicles_.waters(map_,walker_->map()));
    next_.reset();nextCrowd_.reset();taken_.reset();behind_.clear();said_.clear();dark_=0;boards_=-1;
    settle(gather(map_,*walker_,arrivals_));
    if(found)for(const auto& square:there.behind)if(const int from=ways_.row(square.map);from>=0){
        behind_.push_back({from,square.x,square.y,square.level});
        if(behind_.size()>kept)behind_.pop_front();
    }
}
ImagePixels Traveller::render(int width,int height) const {
    auto others=crowd_->shown();
    if(game_)for(auto& one:guards_.shown(*game_,walker_->map()))others.push_back(one);
    const int dots=walker_->map().dots;
    for(std::size_t i=0;i<fleet_->all.size()&&i<vehicles_.all().size();++i)if(const auto& one=fleet_->all[i];one.here&&!one.map.empty()&&one.map==ways_.file(map_))
        others.push_back({&craft(vehicles_.all()[i].rests),FigureSheet::walking(vehicles_.all()[i].looks,0),one.x*dots+dots/2,one.y*dots+dots/2,walker_->map().front(one.x,one.y)});
    auto out=walker_->render(width,height,others,crowd_->patches([this](int mark){return opened(mark);}));
    if(!dark_)return out;
    const int light=dark_<=fade?fade-dark_:dark_-fade; // down to nothing, and up again
    for(std::size_t i=0;i+3<out.rgba.size();i+=4)for(std::size_t c=0;c<3;++c)out.rgba[i+c]=std::uint8_t(out.rgba[i+c]*light/fade);
    return out;
}
}
