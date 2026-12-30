#include "travel.h"
#include "core/parties.h"
#include <algorithm>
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
        *there=numbers(*exits,"there"),*asked=numbers(*exits,"asked"),*facing=numbers(*exits,"facing_to"),*level=numbers(*exits,"level"),*toLevel=numbers(*exits,"to_level");
    const WhenColumns when(*exits);
    on_.resize(files_.size());
    for(std::size_t i=0;i<exits->rows;++i){
        const auto or_=[&](const Column* c,std::int64_t otherwise){return c?c->number(i):otherwise;};
        const auto from=map->number(i),kind=way->number(i),across=or_(wide,1),down=or_(high,1),looks=or_(facing,4),on=or_(level,-1),onto=or_(toLevel,0);
        if(from<0||std::size_t(from)>=files_.size()||kind<0||kind>2||across<1||across>1024||down<1||down>1024||looks<0||looks>4||on<-1||on>3||onto<0||onto>3||
           toMap->number(i)>=std::int64_t(files_.size())||std::abs(x->number(i))>4096||std::abs(y->number(i))>4096||
           std::abs(toX->number(i))>4096||std::abs(toY->number(i))>4096)
            wrong("says something in row "+std::to_string(i)+" that no way of a module is.");
        if(!or_(there,1))continue;
        Way w;
        w.map=int(from);w.x=int(x->number(i));w.y=int(y->number(i));w.wide=int(across);w.high=int(down);
        w.toMap=int(std::max<std::int64_t>(-1,toMap->number(i)));w.toX=int(toX->number(i));w.toY=int(toY->number(i));
        w.when=when.row(i);w.kind=Way::Kind(kind);w.remembers=or_(remembers,1)!=0;w.asked=or_(asked,0)!=0;w.facing=int(looks);w.level=int(on);w.toLevel=int(onto);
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
const Way* Ways::at(int row,int x,int y,bool asked,int level,const Story& story) const {
    if(row<0||std::size_t(row)>=on_.size())return nullptr;
    for(const auto i:on_[std::size_t(row)])
        if(ways_[i].asked==asked&&(ways_[i].level<0||ways_[i].level==level)&&ways_[i].holds(x,y)&&ways_[i].when.holds(story))return &ways_[i];
    return nullptr;
}
const Way* Ways::into(int row) const {
    for(const auto& w:ways_)if(w.kind==Way::Kind::to&&w.remembers&&w.toMap==row&&w.map!=row&&!file(w.map).empty())return &w;
    return nullptr;
}

Traveller::Traveller(const Module& module):module_(module),ways_(module.tables),residents_(module.tables),fights_(module.tables),walker_(std::make_unique<Walker>(module)){
    figure_=figureOfCharacter(module.tables,std::size_t(module.ruleset.startParty.front())); // the walker above has refused a module that begins with nobody
    map_=ways_.row(module.startMap);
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
    Spot to{way.toMap,way.toX,way.toY,way.toLevel};
    if(way.kind==Way::Kind::back){
        if(!behind_.empty())to=behind_.back();
        else if(const auto* in=ways_.into(map_))to={in->map,in->x,in->y,std::max(0,in->level)};
        else{said_="The way out of here leads to a place that is not in the module yet.";return false;}
    }
    if(ways_.file(to.map).empty()){
        const auto& name=ways_.place(to.map);
        said_=name.empty()?"This leads to a place that is not in the module yet.":"This leads to "+name+", which is not in the module yet.";
        return false;
    }
    try{
        next_=open(to.map);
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
        walker_->wear(figure,sheet);
        if(next_)next_->wear(figure,sheet);
        figure_=figure;
    }catch(const std::exception&){} // who has no figure to walk with: whoever walked goes on
}
void Traveller::tick(std::optional<unsigned> direction){
    follow();
    crowd_->said();
    arrived_=false;
    const bool still=dark_!=0; // while the picture changes nobody moves
    step(direction);
    if(!still&&!dark_)crowd_->tick([this](int x,int y,int level){return walker_->on(x,y,level);});
}
void Traveller::step(std::optional<unsigned> direction){
    if(dark_){
        if(dark_==fade)change();
        if(++dark_>2*fade)dark_=0;
        return;
    }
    const int before=walker_->steps();
    const bool stood=walker_->blocked();
    const auto faced=walker_->facing();
    walker_->tick(direction);
    if(walker_->steps()!=before){
        said_.clear();
        if(const auto* way=ways_.at(map_,walker_->x(),walker_->y(),false,walker_->level(),story()))take(*way);
        arrived_=!dark_;
    }else if(walker_->blocked()&&(!stood||walker_->facing()!=faced)){ // against a door that is a closed square, or past the map's edge; once, however long the key is held
        const auto [x,y]=walker_->before();
        if(!walker_->map().blocked(x,y,walker_->level()))return; // only a side is shut
        if(const auto* way=ways_.at(map_,x,y,false,walker_->level(),story()))take(*way);
    }
}
Traveller::Answer Traveller::address(const std::function<bool(const Person&)>& speaks,const std::function<bool(int,int)>& asked){
    if(dark_||walker_->walking())return {};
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
    const auto* way=ways_.at(map_,walker_->x(),walker_->y(),true,walker_->level(),story());
    if(const auto to=walker_->before();!way)way=ways_.at(map_,to.x,to.y,true,walker_->level(),story());
    return way&&take(*way);
}
Whereabouts Traveller::whereabouts() const {
    Whereabouts out{map_<0?module_.startMap:ways_.file(map_),walker_->x(),walker_->y(),walker_->facing(),{},walker_->level()};
    for(const auto& square:behind_)out.behind.push_back({ways_.file(square.map),square.x,square.y,square.level});
    return out;
}
void Traveller::goOn(const Whereabouts& there){
    const int row=ways_.row(there.map);
    std::unique_ptr<Walker> walker;
    if(row>=0||there.map==module_.startMap)try{
        walker=row>=0?open(row):std::make_unique<Walker>(module_);
        walker->stand(there.x,there.y,there.facing,there.level);
    }catch(const std::exception&){walker.reset();}
    const bool found=bool(walker);
    if(!found)walker=std::make_unique<Walker>(module_);
    walker->setThroughWalls(walker_->throughWalls());
    walker_=std::move(walker);
    map_=found?row:ways_.row(module_.startMap);
    next_.reset();nextCrowd_.reset();taken_.reset();behind_.clear();said_.clear();dark_=0;
    settle(gather(map_,*walker_,arrivals_));
    if(found)for(const auto& square:there.behind)if(const int from=ways_.row(square.map);from>=0){
        behind_.push_back({from,square.x,square.y,square.level});
        if(behind_.size()>kept)behind_.pop_front();
    }
}
ImagePixels Traveller::render(int width,int height) const {
    auto others=crowd_->shown();
    if(game_)for(auto& one:guards_.shown(*game_,walker_->map()))others.push_back(one);
    auto out=walker_->render(width,height,others,crowd_->patches([this](int mark){return opened(mark);}));
    if(!dark_)return out;
    const int light=dark_<=fade?fade-dark_:dark_-fade; // down to nothing, and up again
    for(std::size_t i=0;i+3<out.rgba.size();i+=4)for(std::size_t c=0;c<3;++c)out.rgba[i+c]=std::uint8_t(out.rgba[i+c]*light/fade);
    return out;
}
}
