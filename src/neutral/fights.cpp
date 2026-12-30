#include "fights.h"
#include "walk.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
[[noreturn]] void wrong(const std::string& what){throw std::runtime_error("The module's table fights "+what+" Build the module again.");}
struct Columns {
    const Table& table;
    const Column* find(std::string_view name,bool needed) const {
        const auto* c=table.find(name);
        if(!c&&needed)wrong("has no column "+std::string(name)+".");
        if(c&&(c->kind==ColumnKind::text||c->kind==ColumnKind::list))wrong("has a column "+std::string(name)+" that holds no numbers.");
        return c;
    }
    const Column* list(std::string_view name) const {
        const auto* c=table.find(name);
        if(c&&c->kind!=ColumnKind::list)wrong("has a column "+std::string(name)+" that is no list.");
        return c;
    }
    std::int64_t of(const Column* c,std::size_t row,std::int64_t otherwise,std::int64_t least,std::int64_t most) const {
        const auto v=c?c->number(row):otherwise;
        if(v<least||v>most)wrong("says something in row "+std::to_string(row)+" that no fight of a module is.");
        return v;
    }
};
}
Fights::Fights(const Tables& tables){
    const auto* t=tables.find("fights");
    if(!t||!t->find("mark"))return;
    const auto rowsOf=[&](const char* name){const auto* found=tables.find(name);return found?std::int64_t(found->rows):0;};
    const auto maps=rowsOf("maps"),figures=rowsOf("figures"),lines=rowsOf("talk");
    const Columns c{*t};
    const WhenColumns when(*t);
    const Column* repeat=c.find("repeat",false);
    const Column *map=c.find("map",true),*x=c.find("x",true),*y=c.find("y",true),*battle=c.find("battle",true),*mark=c.find("mark",true),*wide=c.find("wide",false),*high=c.find("high",false),
        *needs=c.find("needs",false),*asked=c.find("asked",false),*figure=c.find("figure",false),*facing=c.find("facing",false),*there=c.find("there",false),*says=c.list("says"),*after=c.list("after");
    for(std::size_t i=0;i<t->rows;++i){
        Waits w;
        w.repeat=c.of(repeat,i,0,0,1)!=0;
        if(w.repeat&&!c.of(asked,i,0,0,1))wrong("can repeat only a fight the player asks for.");
        w.row=int(i);w.map=int(c.of(map,i,0,0,maps-1));w.x=int(c.of(x,i,0,-4096,4096));w.y=int(c.of(y,i,0,-4096,4096));w.wide=int(c.of(wide,i,1,1,1024));w.high=int(c.of(high,i,1,1,1024));
        w.battle=int(c.of(battle,i,0,0,1<<30));w.mark=int(c.of(mark,i,0,0,65535));w.needs=int(c.of(needs,i,-1,-1,65535));w.asked=c.of(asked,i,0,0,1)!=0;
        w.figure=int(c.of(figure,i,-1,-1,figures-1));w.facing=unsigned(c.of(facing,i,1,0,3));
        for(const auto& [from,to]:{std::pair{says,&w.says},std::pair{after,&w.after}})for(std::size_t k=0;from&&k<from->listSize(i);++k){
            const auto line=from->listValue(i,k);
            if(line<0||line>=lines)wrong("says a line in row "+std::to_string(i)+" that is not there.");
            to->push_back(int(line));
        }
        w.when=when.row(i);w.when.needs=w.when.without=-1;
        if(c.of(there,i,1,0,1))all_.push_back(std::move(w));
    }
}
bool Fights::won(const Game& game,int mark){return std::binary_search(game.fought.begin(),game.fought.end(),mark);}
void Fights::win(Game& game,int mark){if(!won(game,mark))game.fought.insert(std::upper_bound(game.fought.begin(),game.fought.end(),mark),mark);}
const Waits* Fights::at(const Game& game,int map,int x,int y,bool asked) const {
    for(const auto& w:all_)if(w.map==map&&w.asked==asked&&w.holds(x,y)&&waits(game,w))return &w;
    return nullptr;
}

Guards::Guards(const std::filesystem::path& folder,const Tables& tables,const Fights& fights,int map,const ModuleMap& land){
    for(const auto& w:fights.all())if(w.map==map&&w.figure>=0&&land.inside(w.x,w.y)){
        here_.push_back(&w);
        if(!sheets_.count(w.figure))sheets_.emplace(w.figure,figureSheet(folder,figureOf(tables,std::size_t(w.figure)).name));
    }
}
const Waits* Guards::at(const Game& game,int x,int y) const {
    for(const auto* w:here_)if(w->x==x&&w->y==y&&Fights::waits(game,*w))return w;
    return nullptr;
}
std::vector<Shown> Guards::shown(const Game& game,const ModuleMap& land) const {
    std::vector<Shown> out;
    for(const auto* w:here_)if(Fights::waits(game,*w))
        out.push_back({&sheets_.at(w->figure),FigureSheet::walking(w->facing,0),w->x*land.dots+land.dots/2,w->y*land.dots+land.dots/2,land.front(w->x,w->y)});
    return out;
}
}
