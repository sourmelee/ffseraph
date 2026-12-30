#include "vehicles.h"
#include <algorithm>
#include <map>
#include <stdexcept>

namespace seraph::neutral {
namespace {
[[noreturn]] void wrong(const char* table,const std::string& what){throw std::runtime_error(std::string("The module's table ")+table+" "+what+" Build the module again.");}
struct Numbers {
    const char* name;
    const Table& table;
    const Column* find(std::string_view column) const {
        const auto* c=table.find(column);
        if(c&&(c->kind==ColumnKind::text||c->kind==ColumnKind::list))wrong(name,"has a column "+std::string(column)+" that holds no numbers.");
        return c;
    }
    const Column& need(std::string_view column) const {const auto* c=find(column);if(!c)wrong(name,"has no column "+std::string(column)+".");return *c;}
    // The number of a row, and that it lies between two; without the column what holds then.
    int of(const Column* c,std::size_t row,int least,int most,int otherwise) const {
        if(!c)return otherwise;
        const auto v=c->number(row);
        if(v<least||v>most)wrong(name,"says something in row "+std::to_string(row)+" that no vehicle is.");
        return int(v);
    }
};
}

int Waters::divesTo(int vehicle,int x,int y) const {return bit(2,vehicle,x,y)?rules_[of_[std::size_t(y)*std::size_t(width_)+std::size_t(x)]].to:-1;}

Vehicles::Vehicles(const Tables& tables){
    const auto* t=tables.find("vehicles");
    if(!t||!t->find("gets_in"))return;
    const Numbers n{"vehicles",*t};
    if(t->rows>most)wrong("vehicles","has more than "+std::to_string(most)+" rows.");
    const auto* name=t->find("name");
    if(!name||name->kind!=ColumnKind::text)wrong("vehicles","has no column name.");
    const auto* maps=tables.find("maps");
    const int lastMap=maps?int(maps->rows)-1:-1,last=int(t->rows)-1;
    const Column &in=n.need("gets_in"),&out=n.need("gets_out"),&figure=n.need("figure");
    const Column *waits=n.find("waits"),*enters=n.find("enters"),*becomes=n.find("becomes"),*quick=n.find("quick"),*battles=n.find("battles"),*song=n.find("song"),*looks=n.find("looks"),*rests=n.find("rests"),*there=n.find("there"),
        *map=n.find("map"),*x=n.find("x"),*y=n.find("y");
    for(std::size_t i=0;i<t->rows;++i){
        Vehicle v;
        v.name=name->texts[i];
        const auto of=figure.number(i);
        if(of<0)wrong("vehicles","has a row "+std::to_string(i)+" without a figure.");
        v.figure=figureOf(tables,std::size_t(of));
        v.rests=rests&&rests->number(i)>=0?figureOf(tables,std::size_t(rests->number(i))).name:v.figure.name;
        v.in=Vehicle::In(n.of(&in,i,0,2,0));
        v.leavesByAsking=n.of(&out,i,0,1,0)!=0;
        v.waits=n.of(waits,i,0,1,1)!=0;v.enters=n.of(enters,i,0,1,0)!=0;v.battles=n.of(battles,i,0,1,1)!=0;
        v.quick=n.of(quick,i,1,8,1);v.song=n.of(song,i,-1,65535,-1);v.looks=unsigned(n.of(looks,i,0,3,1));
        v.becomes=becomes&&becomes->number(i)>=0?n.of(becomes,i,0,last,-1):-1;
        if(v.becomes==int(i))wrong("vehicles","has a row "+std::to_string(i)+" that becomes itself.");
        v.there=n.of(there,i,0,1,0)!=0;
        if(v.there&&v.in!=Vehicle::In::carried){v.map=n.of(map,i,0,lastMap,-1);v.x=n.of(x,i,0,1023,0);v.y=n.of(y,i,0,1023,0);if(v.map<0)wrong("vehicles","does not say where row "+std::to_string(i)+" waits.");}
        all_.push_back(std::move(v));
    }
    const auto* s=tables.find("vehicle_squares");
    if(!s)throw std::runtime_error("The module has vehicles, and no table vehicle_squares that says where they go. Build the module again.");
    const Numbers q{"vehicle_squares",*s};
    const Column &of=q.need("map"),&tile=q.need("tile"),&by=q.need("by"),&lets=q.need("out");
    const Column *dives=q.find("dives"),*to=q.find("dives_to");
    const int bits=(1<<int(t->rows))-1;
    for(std::size_t i=0;i<s->rows;++i){
        Square one;
        one.map=q.of(&of,i,0,lastMap,0);one.tile=std::uint16_t(q.of(&tile,i,0,65535,0));
        one.rule.bits={std::uint16_t(q.of(&by,i,0,bits,0)),std::uint16_t(q.of(&lets,i,0,bits,0)),std::uint16_t(q.of(dives,i,0,bits,0))};
        if(one.rule.bits[2])one.rule.to=q.of(to,i,0,lastMap,-1);
        squares_.push_back(one);
    }
}

Waters Vehicles::waters(int row,const ModuleMap& map) const {
    Waters out;
    std::map<std::uint16_t,std::uint16_t> places; // of a tile its rule
    out.rules_.emplace_back();
    for(const auto& s:squares_)if(s.map==row&&places.emplace(s.tile,std::uint16_t(out.rules_.size())).second)out.rules_.push_back(s.rule);
    if(places.empty()||map.layers.empty())return out;
    out.width_=map.width;out.height_=map.height;
    out.of_.reserve(map.layers[0].size());
    for(const auto tile:map.layers[0]){const auto at=places.find(tile);out.of_.push_back(at==places.end()?std::uint16_t(0):at->second);}
    return out;
}
Fleet Vehicles::begun(const std::vector<std::string>& files) const {
    Fleet out;
    for(const auto& v:all_){
        Fleet::One one;
        one.name=v.name;one.here=v.there;
        if(v.there&&v.in!=Vehicle::In::carried&&std::size_t(v.map)<files.size()){one.map=files[std::size_t(v.map)];one.x=v.x;one.y=v.y;}
        out.all.push_back(std::move(one));
    }
    return out;
}
std::vector<std::size_t> Vehicles::called() const {
    std::vector<std::size_t> out;
    for(std::size_t i=0;i<all_.size();++i)if(std::none_of(all_.begin(),all_.begin()+std::ptrdiff_t(i),[&](const Vehicle& v){return v.becomes==int(i);}))out.push_back(i);
    return out;
}
}
