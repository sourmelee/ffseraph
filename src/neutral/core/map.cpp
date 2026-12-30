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
         m.under>=1&&m.under<=layers&&sheets>=1&&m.facing<4&&b[26]<=layers-m.under&&b[27]<64&&(b[26]>0||!(b[27]&2)),"the head of the map is not one this format knows");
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
    // A byte a square; empty when all are zero.
    const auto plane=[&](const char* cut,auto&& right){
        need(cells<=b.size()-at,cut);
        std::vector<std::uint8_t> marks(b.begin()+std::ptrdiff_t(at),b.begin()+std::ptrdiff_t(at+cells));
        bool any=false;
        for(const auto mark:marks){need(right(unsigned(mark)),"a square has a mark this format does not know");any=any||mark;}
        at=filled(at+cells);
        if(!any)marks.clear();
        return marks;
    };
    const auto walls=[&]{
        auto marks=plane("the walls are cut off",[](unsigned mark){return mark<=ModuleMap::wallOpen||(mark>=ModuleMap::wallSides&&mark<ModuleMap::wallSides+15u);});
        if(marks.empty())marks.assign(cells,0);
        return marks;
    };
    const auto fronts=[&]{return plane("the marks of who lies in front are cut off",[](unsigned mark){return mark<4;});};
    m.levels.resize(1);
    m.levels[0].walls=walls();
    if(b[27]&1){
        m.levels[0].fronts=fronts();
        need(!m.levels[0].fronts.empty(),"no square has a mark of who lies in front");
    }
    m.edges.resize(layers);
    if(b[27]&4){
        need(4+4*std::size_t(layers)<=b.size()-at,"what is said of the edges is cut off");
        m.beyond=std::uint16_t(u16(at));m.round=b[at+2]&3u;m.freeView=(b[at+2]&4)!=0;
        need(b[at+2]<8&&!b[at+3]&&unsigned(m.beyond>>8)<sheets,"what is said of the edges is not what this format knows");
        bool says=m.beyond||b[at+2];
        at+=4;
        for(auto& e:m.edges){
            need(b[at]<4&&!b[at+3],"what is said of the edges is not what this format knows");
            e={b[at],int(b[at+1]),int(b[at+2])};
            says=says||e.round||e.paceX!=16||e.paceY!=16;
            at+=4;
        }
        need(says,"the part about the edges says nothing");
        m.levels[0].round=m.round;
    }
    if(b[27]&8){
        need(4<=b.size()-at&&b[at]>=1&&b[at]<=3,"the number of levels is not one this format knows");
        const unsigned more=b[at];
        m.levels.resize(1+more);
        for(unsigned n=1;n<=3;++n){
            const unsigned says=b[at+n];
            need(says<=4&&(!says||(n<=more&&says-1!=m.round)),"how one walks round on a level is not what this format knows");
            if(n<=more)m.levels[n].round=says?says-1:m.round;
        }
        at+=4;
        for(unsigned n=0;n<=more;++n){
            auto& level=m.levels[n];
            if(n){level.walls=walls();level.fronts=fronts();}
            level.lifts=plane("the lifts of a level are cut off",[&](unsigned mark){return mark<=more+1&&mark!=n+1;});
        }
    }
    if(b[27]&16){
        need(12<=b.size()-at,"what lies behind is cut off");
        auto& far=m.behind;
        far.red=b[at];far.green=b[at+1];far.blue=b[at+2];far.pictures=b[at+3];far.ticks=int(u16(at+4));
        far.driftX=std::int8_t(b[at+6]);far.driftY=std::int8_t(b[at+7]);far.edge={3,int(b[at+8]),int(b[at+9])};
        need(!b[at+10]&&!b[at+11],"what lies behind is not what this format knows");
        at+=12;
        if(far.pictures){
            auto end=at;
            while(end<b.size()&&b[end]!=0)++end;
            need(end<b.size(),"the name of what lies behind is cut off");
            far.name.assign(reinterpret_cast<const char*>(b.data())+at,end-at);
            need(validModuleName(far.name)&&(far.pictures>1?far.ticks>0:far.ticks==0),"what lies behind is not what this format knows");
            at=filled(end+1);
            if(!far.ticks)far.ticks=1;
        }else need((far.red||far.green||far.blue)&&!far.ticks&&!far.driftX&&!far.driftY&&far.edge.paceX==16&&far.edge.paceY==16,"what lies behind is not what this format knows");
    }
    if(b[27]&32){
        need(4<=b.size()-at&&u16(at)&&!u16(at+2),"the tiles that move are not what this format knows");
        const std::size_t many=u16(at);
        at+=4;
        need(8*many<=b.size()-at,"the tiles that move are cut off");
        for(std::size_t i=0;i<many;++i,at+=8){
            Moving one;one.tile=std::uint16_t(u16(at));one.pictures=b[at+2];one.back=b[at+3]==1;one.ticks=int(u16(at+4));
            need(one.tile&&unsigned(one.tile>>8)<sheets&&one.pictures>=2&&(one.tile&255)+one.pictures<=256&&b[at+3]<2&&one.ticks&&!u16(at+6)&&(m.moving.empty()||m.moving.back().tile<one.tile),"a tile that moves is not one this format knows");
            m.moving.push_back(one);
        }
    }
    need(at==b.size(),"bytes after the last part");
    need(m.startX<m.width&&m.startY<m.height&&!m.blocked(m.startX,m.startY),"the start does not lie on a free square of the map");
    return m;
}
}
