#include "people.h"
#include "rules.h"
#include "walk.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr int stepX[]{0,0,-1,1},stepY[]{-1,1,0,0};
constexpr int farthest=8; // the most squares between the party and somebody who is spoken to
[[noreturn]] void wrong(const std::string& table,const std::string& what){throw std::runtime_error("The module's table "+table+" "+what+" Build the module again.");}
// The columns of a table in the common form: numbers, each with what holds where there is none.
struct Columns {
    const Table& t;
    std::string name;
    const Column* find(std::string_view column,bool needed) const {
        const auto* c=t.find(column);
        if(!c&&needed)wrong(name,"has no column "+std::string(column)+".");
        if(c&&(c->kind==ColumnKind::text||c->kind==ColumnKind::list))wrong(name,"has a column "+std::string(column)+" that holds no numbers.");
        return c;
    }
    // A number of a row within its bounds.
    std::int64_t of(const Column* c,std::size_t row,std::int64_t otherwise,std::int64_t least,std::int64_t most) const {
        const auto v=c?c->number(row):otherwise;
        if(v<least||v>most)wrong(name,"says something in row "+std::to_string(row)+" that cannot be.");
        return v;
    }
};
}

Residents::Residents(const Tables& tables){
    const auto* maps=tables.find("maps");
    const auto* file=maps?maps->find("map"):nullptr;
    if(!file||file->kind!=ColumnKind::text)return;
    const auto lastMap=std::int64_t(maps->rows)-1;
    if(const auto* people=tables.find("people");people&&people->find("says")){
        const Columns c{*people,"people"};
        const auto* says=people->find("says");
        const auto* talk=tables.find("talk");
        const auto* speaker=talk?talk->find("speaker"):nullptr;
        const auto* text=talk?talk->find("text"):nullptr;
        if(says->kind!=ColumnKind::list||!text||!speaker||text->kind!=ColumnKind::text||speaker->kind!=ColumnKind::text)wrong("people","has a column says that is no list of rows of talk.");
        for(std::size_t i=0;i<talk->rows;++i)talk_.push_back({speaker->texts[i],text->texts[i]});
        const auto *figures=tables.find("figures");
        const auto lastFigure=figures?std::int64_t(figures->rows)-1:-1;
        const Column *map=c.find("map",true),*x=c.find("x",true),*y=c.find("y",true),*figure=c.find("figure",true),*facing=c.find("facing",false),*solid=c.find("solid",false),
            *turns=c.find("turns",false),*moves=c.find("moves",false),*treads=c.find("treads",false),*pause=c.find("pause",false),*pace=c.find("pace",false),*areaX=c.find("area_x",false),
            *areaY=c.find("area_y",false),*areaWide=c.find("area_wide",false),*areaHigh=c.find("area_high",false),*over=c.find("over",false),*heals=c.find("heals",false),*level=c.find("level",false),*there=c.find("there",false);
        const auto* keeps=people->find("keeps");
        if(keeps&&keeps->kind!=ColumnKind::list)wrong("people","has a column keeps that is no list.");
        constexpr std::int64_t far=4096,wide=65535;
        const WhenColumns when(*people);
        const auto* shops=tables.find("shops");
        const auto* opens=c.find("opens_shop",false);
        for(std::size_t i=0;i<people->rows;++i){
            Person p;
            p.shop=int(c.of(opens,i,-1,-1,shops?std::int64_t(shops->rows)-1:-1));
            p.row=int(i);p.map=int(c.of(map,i,0,0,lastMap));p.x=int(c.of(x,i,0,-far,far));p.y=int(c.of(y,i,0,-far,far));
            p.figure=int(c.of(figure,i,-1,-1,lastFigure));p.facing=unsigned(c.of(facing,i,1,0,3));
            p.solid=c.of(solid,i,1,0,1)!=0;p.turns=c.of(turns,i,1,0,1)!=0;p.walks=c.of(moves,i,0,0,1)!=0;p.treads=c.of(treads,i,0,0,1)!=0;p.over=int(c.of(over,i,0,0,farthest));p.heals=int(c.of(heals,i,0,0,7));p.level=int(c.of(level,i,0,-1,3));
            if(p.level<0&&(p.solid||p.walks||says->listSize(i)))wrong("people","has somebody in row "+std::to_string(i)+" who is on no level of the map and yet more than seen.");
            p.pause=int(c.of(pause,i,95,1,wide));p.pace=int(c.of(pace,i,12,1,255));
            p.areaX=int(c.of(areaX,i,0,-far,far));p.areaY=int(c.of(areaY,i,0,-far,far));p.areaWide=int(c.of(areaWide,i,0,0,wide));p.areaHigh=int(c.of(areaHigh,i,0,0,wide));
            for(std::size_t k=0;keeps&&k<keeps->listSize(i);++k){
                const auto square=keeps->listValue(i,k);
                if(square<0||square>=(std::int64_t(1)<<24))wrong("people","names a square in row "+std::to_string(i)+" that no map has.");
                p.keeps.push_back(int(square));
            }
            std::sort(p.keeps.begin(),p.keeps.end());
            for(std::size_t k=0;k<says->listSize(i);++k){
                const auto line=says->listValue(i,k);
                if(line<0||std::size_t(line)>=talk_.size())wrong("people","says a line in row "+std::to_string(i)+" that is not there.");
                p.says.push_back(int(line));
            }
            p.when=when.row(i);p.there=c.of(there,i,1,0,1)!=0;
            people_.push_back(std::move(p));
        }
    }
    if(const auto* chests=tables.find("chests");chests&&chests->find("mark")){
        const Columns c{*chests,"chests"};
        const Column *map=c.find("map",true),*x=c.find("x",true),*y=c.find("y",true),*mark=c.find("mark",true),*number=c.find("number",false),*count=c.find("count",false),
            *gil=c.find("gil",false),*stone=c.find("stone",false),*solid=c.find("solid",false),*closed=c.find("closed",false),*opened=c.find("opened",false),*level=c.find("level",false),*there=c.find("there",false);
        for(std::size_t i=0;i<chests->rows;++i){
            Chest b;
            b.row=int(i);b.map=int(c.of(map,i,0,0,lastMap));b.x=int(c.of(x,i,0,-4096,4096));b.y=int(c.of(y,i,0,-4096,4096));b.mark=int(c.of(mark,i,0,0,65535));
            b.number=int(c.of(number,i,-1,-1,1<<30));b.count=int(c.of(count,i,1,1,65535));b.gil=std::uint32_t(c.of(gil,i,0,0,std::numeric_limits<std::uint32_t>::max()));
            b.stone=int(c.of(stone,i,-1,-1,65535));
            b.solid=c.of(solid,i,1,0,1)!=0;b.closed=int(c.of(closed,i,0,0,65535));b.opened=int(c.of(opened,i,0,0,65535));b.level=int(c.of(level,i,0,0,3));
            if(c.of(there,i,1,0,1))chests_.push_back(b);
        }
    }
}
std::vector<const Person*> Residents::on(int map) const {
    std::vector<const Person*> out;
    for(const auto& p:people_)if(p.map==map)out.push_back(&p);
    return out;
}
std::vector<const Chest*> Residents::chestsOn(int map) const {
    std::vector<const Chest*> out;
    for(const auto& c:chests_)if(c.map==map)out.push_back(&c);
    return out;
}

Crowd::Crowd(const std::filesystem::path& folder,const Tables& tables,const Residents& all,int map,int arrivals,const ModuleMap& land,
    std::function<bool(int,int,unsigned,int)> may,Asks way,const Story& story):folder_(folder),tables_(&tables),all_(&all),row_(map),map_(&land),may_(std::move(may)),way_(std::move(way)){
    lots_=(std::uint32_t(map)+1U)*2654435761U+std::uint32_t(arrivals)*40503U;
    if(!lots_)lots_=1;
    for(const auto* p:all.on(map)){
        if(!p->there||!p->when.holds(story)||!land.inside(p->x,p->y))continue;
        if(!p->keeps.empty()&&p->keeps.back()>=land.width*land.height)wrong("people","names a square in row "+std::to_string(p->row)+" that its map does not have.");
        Somebody one{p,p->x,p->y,p->facing};
        one.level=p->level<0?-1:land.on(p->level);
        one.animFacing=p->facing;one.animWalking=p->treads;
        if(p->walks)one.wait=p->pause*below(101)/100+1;
        here_.push_back(one);
        dress(*p);
    }
    const auto sheets=int(land.sheets.size());
    for(const auto* c:all.chestsOn(map)){
        if(!land.inside(c->x,c->y))continue;
        if((c->closed>>8)>=sheets||(c->opened>>8)>=sheets)wrong("chests","draws a square in row "+std::to_string(c->row)+" from a sheet that its map does not have.");
        chests_.push_back(c);
    }
}
void Crowd::dress(const Person& p){
    if(p.figure<0||figures_.count(p.figure))return;
    const auto figure=figureOf(*tables_,std::size_t(p.figure));
    sheets_.emplace(p.figure,figureSheet(folder_,figure.name));
    figures_.emplace(p.figure,figure);
}
Crowd::Somebody* Crowd::find(int row){
    for(auto& s:here_)if(s.who->row==row)return &s;
    return nullptr;
}
Crowd::Somebody& Crowd::add(const Person& p){ // in the order of the table
    turned_=nullptr;
    dress(p);
    Somebody one{&p,p.x,p.y,p.facing};
    one.level=p.level<0?-1:map_->on(p.level);
    one.animFacing=p.facing;one.animWalking=p.treads;
    one.wait=p.pause;
    return *here_.insert(std::find_if(here_.begin(),here_.end(),[&](const Somebody& s){return s.who->row>p.row;}),one);
}
std::optional<Crowd::Where> Crowd::where(int row) const {
    for(const auto& s:here_)if(s.who->row==row)return Where{s.x,s.y,s.walking};
    return std::nullopt;
}
void Crowd::look(int row,unsigned facing){
    if(auto* s=find(row);s&&!s->walking){
        s->facing=facing&3u;s->pose=-1;
        if(s->animFacing!=s->facing||!s->who->treads){s->animFacing=s->facing;s->animWalking=s->who->treads;s->animPhase=0;}
    }
}
void Crowd::pose(int row,int cell,bool turned){if(auto* s=find(row);s&&!s->walking){s->pose=cell;s->turned=turned;}}
void Crowd::stand(int row,int x,int y,unsigned facing){
    auto* s=find(row);
    if(!s)s=&add(all_->people().at(std::size_t(row)));
    s->x=x;s->y=y;s->facing=s->animFacing=facing&3u;s->walking=false;s->elapsed=0;s->pose=-1;
    s->animWalking=s->who->treads;s->animPhase=0;
    gone_.erase(row);
}
void Crowd::leave(int row){
    turned_=nullptr;
    here_.erase(std::remove_if(here_.begin(),here_.end(),[&](const Somebody& s){return s.who->row==row;}),here_.end());
    gone_.insert(row);
}
void Crowd::refresh(const Story& story){
    turned_=nullptr;
    here_.erase(std::remove_if(here_.begin(),here_.end(),[&](const Somebody& s){return s.who->there&&!s.who->when.holds(story);}),here_.end());
    for(const auto* p:all_->on(row_))if(p->there&&p->when.holds(story)&&!find(p->row)&&!gone_.count(p->row)&&map_->inside(p->x,p->y))add(*p);
}
std::optional<unsigned> towards(int x,int y,const Goes& to){
    const auto across=to.x<x?std::optional(2u):to.x>x?std::optional(3u):std::nullopt,along=to.y<y?std::optional(0u):to.y>y?std::optional(1u):std::nullopt;
    return to.along?(along?along:across):(across?across:along);
}
void Crowd::advanceAnim(Somebody& s) const {
    if(!s.animWalking)return;
    ++s.animPhase;
    if(const auto it=figures_.find(s.who->figure);it!=figures_.end()){
        const int cycle=int(it->second.walk.size())*it->second.ticks;
        if(cycle>0&&s.animPhase>=cycle)s.animPhase%=cycle;
    }
}
void Crowd::staged(const Sent& sent){
    for(auto& s:here_){
        const auto to=sent.find(s.who->row);
        s.pace=to!=sent.end()?to->second.pace:s.who->pace;
        if(to!=sent.end()&&!s.walking)if(const auto d=towards(s.x,s.y,to->second)){
            s.facing=*d;s.walking=true;s.elapsed=0;s.pose=-1;
            if(!s.animWalking||s.animFacing!=s.facing){s.animWalking=true;s.animFacing=s.facing;s.animPhase=0;}
        }
        if(s.walking){
            if(++s.elapsed>=s.pace){arrive(s);s.wait=s.who->pause;}
        }else if(s.who->treads){
            if(!s.animWalking||s.animFacing!=s.facing){s.animWalking=true;s.animFacing=s.facing;s.animPhase=0;}
        }else{
            s.animWalking=false;s.animPhase=0;s.animFacing=s.facing;
        }
        advanceAnim(s);
    }
}
void Crowd::arrive(Somebody& s) const {
    const auto to=map_->next(s.x,s.y,s.facing,s.level);
    s.x=to.x;s.y=to.y;s.walking=false;s.elapsed=0;
    if(s.level>=0)s.level=map_->lifted(s.x,s.y,s.level);
}
bool Crowd::on(const Somebody& s,int x,int y,int level) const {return s.level==level&&((s.x==x&&s.y==y)||(s.walking&&map_->next(s.x,s.y,s.facing,s.level)==ModuleMap::Square{x,y}));}
int Crowd::below(int n){
    lots_^=lots_<<13;lots_^=lots_>>17;lots_^=lots_<<5;
    return int((lots_>>8)%std::uint32_t(n));
}
int Crowd::pause(const Person& p){return std::max(1,p.pause*(80+below(41))/100);}
bool Crowd::taken(int x,int y,int level,const Somebody* but) const {
    return std::any_of(here_.begin(),here_.end(),[&](const Somebody& s){return &s!=but&&s.who->solid&&on(s,x,y,level);})||
        std::any_of(chests_.begin(),chests_.end(),[&](const Chest* c){return c->solid&&c->x==x&&c->y==y&&map_->on(c->level)==level;});
}
bool Crowd::taken(int x,int y,int level) const {return taken(x,y,level,nullptr);}
bool Crowd::free(const Somebody& s,unsigned d,const Asks& party) const {
    const auto& p=*s.who;
    const auto [x,y]=map_->next(s.x,s.y,d,s.level);
    if(p.areaWide&&(x<p.areaX||y<p.areaY||x>=p.areaX+p.areaWide||y>=p.areaY+p.areaHigh))return false;
    if(!p.keeps.empty()&&!std::binary_search(p.keeps.begin(),p.keeps.end(),y*map_->width+x))return false;
    if(!may_(s.x,s.y,d,s.level)||way_(x,y,s.level))return false;
    return !p.solid||(!taken(x,y,s.level,&s)&&!party(x,y,s.level));
}
void Crowd::tick(const Asks& party){
    said();
    for(auto& s:here_){
        const auto& p=*s.who;
        s.pace=p.pace;
        if(s.walking){
            if(++s.elapsed>=p.pace){arrive(s);s.wait=pause(p);}
            advanceAnim(s);
            continue;
        }
        if(!p.walks||--s.wait>0){
            if(p.treads){
                if(!s.animWalking||s.animFacing!=s.facing){s.animWalking=true;s.animFacing=s.facing;s.animPhase=0;}
            }else{
                s.animWalking=false;s.animPhase=0;s.animFacing=s.facing;
            }
            advanceAnim(s);
            continue;
        }
        std::vector<unsigned> left{0,1,2,3};
        while(!left.empty()){
            const auto at=left.begin()+below(int(left.size()));
            const unsigned d=*at;
            left.erase(at);
            if(free(s,d,party)){s.facing=d;s.walking=true;s.elapsed=0;s.pose=-1;break;}
        }
        if(s.walking){
            if(!s.animWalking||s.animFacing!=s.facing){s.animWalking=true;s.animFacing=s.facing;s.animPhase=0;}
        }else{
            s.wait=pause(p);
            if(p.treads){
                if(!s.animWalking||s.animFacing!=s.facing){s.animWalking=true;s.animFacing=s.facing;s.animPhase=0;}
            }else{
                s.animWalking=false;s.animPhase=0;s.animFacing=s.facing;
            }
        }
        advanceAnim(s);
    }
}
void Crowd::said(){if(turned_)turned_->facing=looked_;turned_=nullptr;}
Crowd::Answer Crowd::ask(int x,int y,unsigned facing,int level,const std::function<bool(int)>& opened,const std::function<bool(const Person&)>& speaks){
    said();
    const auto front=map_->next(x,y,facing,level);
    const int i=front.x,j=front.y;
    // Somebody with something to say, `between` squares behind the one before the party.
    const auto somebody=[&](int between)->Somebody*{
        const auto there=map_->next(x,y,facing,level,between+1);
        for(auto& s:here_)if((s.who->shop>=0||!s.who->says.empty()||(speaks&&speaks(*s.who)))&&s.who->over>=between&&on(s,there.x,there.y,level))return &s;
        return nullptr;
    };
    auto* found=somebody(0);
    if(!found){
        for(const auto* c:chests_)if(map_->on(c->level)==level&&((c->x==i&&c->y==j)||(c->x==x&&c->y==y))&&!opened(c->mark))return {nullptr,c};
        if(map_->inside(i,j)&&map_->blocked(i,j,level)&&std::none_of(here_.begin(),here_.end(),[&](const Somebody& s){return on(s,i,j,level);}))
            for(int between=1;between<=farthest&&!found;++between)found=somebody(between);
    }
    if(!found)return {};
    if(found->who->turns&&!found->walking){
        if(!found->who->walks){turned_=found;looked_=found->facing;}
        found->facing=facing^1U;found->pose=-1;
    }
    return {found->who,nullptr};
}
std::vector<Shown> Crowd::shown() const {
    std::vector<Shown> out;
    const int dots=map_->dots;
    for(const auto& s:here_){
        const auto& p=*s.who;
        if(p.figure<0)continue;
        const auto& figure=figures_.at(p.figure);
        const auto& sheet=sheets_.at(p.figure);
        const int pace=s.pace?s.pace:p.pace,way=s.walking?dots*s.elapsed/pace:0;
        auto front=map_->front(s.x,s.y,map_->on(s.level));
        if(s.walking){const auto to=map_->next(s.x,s.y,s.facing,s.level);front&=map_->front(to.x,to.y,map_->on(s.level));}
        // Match regular FFSeraph (field_motor.cpp): continuous per-actor 30 Hz animation phase.
        const int column=figure.column(s.animWalking,s.animPhase);
        out.push_back({&sheet,s.pose<0?FigureSheet::walking(s.facing,column):FigureSheet::numbered(s.pose,s.turned),s.x*dots+dots/2+stepX[s.facing]*way,s.y*dots+dots/2+stepY[s.facing]*way,front,s.level<0?0:int(map_->levels[std::size_t(s.level)].round)});
    }
    return out;
}
std::vector<Patch> Crowd::patches(const std::function<bool(int)>& opened) const {
    std::vector<Patch> out;
    for(const auto* c:chests_)if(const int tile=opened(c->mark)?c->opened:c->closed)out.push_back({c->x,c->y,tile});
    return out;
}
std::string Crowd::state() const {
    std::string out;
    for(const auto& s:here_){
        if(!out.empty())out+=' ';
        for(const int v:{s.who->row,s.x,s.y,int(s.facing),int(s.walking)})out+=std::to_string(v)+' ';
        out+=std::to_string(s.elapsed);
        if(s.level)out+=' '+std::to_string(s.level);
    }
    return out;
}

bool chestOpened(const Game& game,int mark){return std::binary_search(game.opened.begin(),game.opened.end(),mark);}
std::string openChest(Game& game,const Rules& rules,const Chest& chest){
    if(chestOpened(game,chest.mark))return "It is empty.";
    std::string found;
    if(chest.number>=0){
        const auto* bag=rules.bag();
        const auto* kind=bag?bag->kindOf(chest.number):nullptr;
        if(!kind)return "What is in it is not in the module yet.";
        const auto name=rules.name(kind->table,chest.number-kind->first);
        const auto before=game.bag;
        if(bag->add(game,chest.number,chest.count)<chest.count){
            game.bag=before;
            return "There is no room for "+name+" in the bag. The chest stays closed.";
        }
        found="Found "+name+(chest.count>1?" x "+std::to_string(chest.count):"")+".";
    }
    if(chest.stone>=0){
        const auto* stones=rules.stones();
        if(!stones||std::size_t(chest.stone)>=stones->count())return "What is in it is not in the module yet.";
        const auto name=rules.name(stones->table(),chest.stone);
        const auto place=std::find_if(game.stock.begin(),game.stock.end(),[](const Stone& s){return s.kind<0;});
        if(place==game.stock.end())return "There is no room for "+name+" in the stock. It stays where it is.";
        *place={chest.stone,0};
        found="Found "+name+".";
    }
    if(chest.gil){
        game.gil=chest.gil>std::numeric_limits<std::uint32_t>::max()-game.gil?std::numeric_limits<std::uint32_t>::max():game.gil+chest.gil;
        found+=(found.empty()?"Found ":" And ")+std::to_string(chest.gil)+" gil.";
    }
    game.opened.insert(std::upper_bound(game.opened.begin(),game.opened.end(),chest.mark),chest.mark);
    return found.empty()?"It is empty.":found;
}
}
