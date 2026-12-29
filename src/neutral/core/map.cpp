#include "map.h"
#include <cstring>
#include <stdexcept>

namespace seraph::neutral {
namespace {
[[noreturn]] void refuse(const char* why){throw std::runtime_error(std::string("The module's map is damaged (")+why+").");}
void need(bool ok,const char* why){if(!ok)refuse(why);}
}
bool validModuleName(const std::string& name){
    if(name.empty()||name.size()>63)return false;
    for(std::size_t i=0;i<name.size();++i){
        const char c=name[i];
        const bool plain=(c>='a'&&c<='z')||(c>='0'&&c<='9');
        if(!(plain||(i>0&&(c=='_'||c=='-'))))return false;
    }
    return true;
}
ModuleMap ModuleMap::read(const std::vector<std::uint8_t>& b){
    const auto u16=[&](std::size_t at){return unsigned(b[at])|unsigned(b[at+1])<<8;};
    need(b.size()>=28&&std::memcmp(b.data(),"FFMP",4)==0,"this is not a packed map of a module");
    need(u16(4)==1&&u16(6)==0,"this version is not read here");
    const std::size_t size=std::size_t(u16(8))|std::size_t(u16(10))<<16;
    need(size==b.size()&&size%4==0,"the size in the head does not fit the file");
    ModuleMap m;
    m.width=int(u16(12));m.height=int(u16(14));m.dots=int(u16(16));
    const unsigned layers=b[18],sheets=b[20];
    m.under=b[19];m.facing=b[21];m.startX=int(u16(22));m.startY=int(u16(24));
    need(m.width>=1&&m.width<=1024&&m.height>=1&&m.height<=1024&&(m.dots==16||m.dots==32)&&layers>=1&&layers<=8&&
         m.under>=1&&m.under<=layers&&sheets>=1&&m.facing<4&&b[26]<=layers-m.under&&b[27]<4&&(b[26]>0||!(b[27]&2)),"the head of the map is not one this format knows");
    m.top=b[26];m.light=(b[27]&2)!=0;
    std::size_t at=28;
    for(unsigned i=0;i<sheets;++i){
        std::size_t end=at;
        while(end<b.size()&&b[end]!=0)++end;
        need(end<b.size()&&end>at,"the name of a sheet is cut off or empty");
        std::string name(reinterpret_cast<const char*>(b.data())+at,end-at);
        need(validModuleName(name),"the name of a sheet is not a name of a module");
        for(const auto& other:m.sheets)need(other!=name,"a sheet is there twice");
        m.sheets.push_back(std::move(name));
        at=end+1;
    }
    // What fills a part up to a multiple of 4 is zero.
    const auto filled=[&](std::size_t from){
        const auto end=from+(4-from%4)%4;
        need(end<=b.size(),"a part is cut off");
        for(auto i=from;i<end;++i)need(b[i]==0,"what fills a part up is not zero");
        return end;
    };
    at=filled(at);
    const auto cells=std::size_t(m.width)*std::size_t(m.height);
    for(unsigned l=0;l<layers;++l){
        need(cells*2<=b.size()-at,"a layer is cut off");
        std::vector<std::uint16_t> tiles(cells);
        for(std::size_t i=0;i<cells;++i){
            tiles[i]=std::uint16_t(u16(at+2*i));
            need(unsigned(tiles[i]>>8)<sheets,"a tile names a sheet the map has not");
        }
        m.layers.push_back(std::move(tiles));
        at=filled(at+2*cells);
    }
    need(cells<=b.size()-at,"the walls are cut off");
    m.walls.assign(b.begin()+std::ptrdiff_t(at),b.begin()+std::ptrdiff_t(at+cells));
    for(const auto mark:m.walls)
        need(mark<=ModuleMap::wallOpen||(mark>=ModuleMap::wallSides&&mark<ModuleMap::wallSides+15),"a square has a mark this format does not know");
    at=filled(at+cells);
    if(b[27]&1){
        need(cells<=b.size()-at,"the marks of who lies in front are cut off");
        m.fronts.assign(b.begin()+std::ptrdiff_t(at),b.begin()+std::ptrdiff_t(at+cells));
        bool any=false;
        for(const auto mark:m.fronts){need(mark<4,"a square has a mark this format does not know");any=any||mark;}
        need(any,"no square has a mark of who lies in front");
        at=filled(at+cells);
    }
    need(at==b.size(),"bytes after the last part");
    need(m.startX<m.width&&m.startY<m.height&&!m.blocked(m.startX,m.startY),"the start does not lie on a free square of the map");
    return m;
}
}
