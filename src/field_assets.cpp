#include "seraph.h"
#include <algorithm>

namespace seraph {
std::vector<MapPackEntry> mapPackIndex(const Bytes& b) {
    // InitMapDataInfo: skip four wrapper bytes, then three integer widths and pack count.
    b.require(0,8);
    auto countWidth=b.u8(4),idWidth=b.u8(5),sizeWidth=b.u8(6),packs=b.u8(7);
    for(auto width:{countWidth,idWidth,sizeWidth}) if(width!=1 && width!=2 && width!=4)
        throw Unsupported("Unsupported map index integer width");
    if(packs>127) throw Unsupported("Negative original map pack count");
    std::size_t at=8;
    auto read=[&](unsigned width) -> std::int64_t {
        b.require(at,width); std::int64_t value;
        if(width==1) { auto v=b.u8(at); value=v<128 ? int(v) : int(v)-256; }
        else if(width==2) value=b.sbe16(at);
        else { auto v=b.be32(at); value=v<=0x7fffffffU ? std::int64_t(v) : std::int64_t(v)-0x100000000LL; }
        at+=width; return value;
    };
    std::vector<MapPackEntry> result;
    for(unsigned pack=0;pack<packs;++pack) {
        auto count=read(countWidth);
        if(count<0 || std::uint64_t(count)>(b.data.size()-at)/(idWidth+sizeWidth))
            throw std::runtime_error("Map index count exceeds remaining data");
        std::size_t offset=0;
        for(std::int64_t i=0;i<count;++i) {
            auto id=read(idWidth),size=read(sizeWidth);
            if(size<0 || std::uint64_t(size)>0x7fffffffU-offset)
                throw Unsupported("Map pack length overflows original signed offset");
            result.push_back({pack,int(id),offset,std::size_t(size)}); offset+=std::size_t(size);
        }
    }
    return result;
}
Bytes mapPackChunk(const Bytes& pack,const MapPackEntry& entry) {
    pack.require(entry.offset,entry.size);
    return Bytes{{pack.data.begin()+entry.offset,pack.data.begin()+entry.offset+entry.size}};
}
namespace {
std::size_t eventStart(const Bytes& b) {
    auto relative=b.be32(0);
    if(b.data.size()<5 || relative>b.data.size()-5) throw std::runtime_error("Invalid field event offset");
    return std::size_t(relative)+4;
}
}
FieldMapStart fieldMapStart(const Bytes& b) {
    const auto end=eventStart(b);
    auto require=[&](std::size_t p,std::size_t n) {
        if(p>end || n>end-p) throw std::runtime_error("Field map data crosses event boundary");
    };
    require(4,22);
    FieldMapStart result{}; result.width=b.sbe16(8); result.height=b.sbe16(10);
    if(result.width<=0 || result.height<=0) throw Unsupported("Nonpositive map dimensions");
    std::copy_n(b.data.begin()+18,7,result.environment.begin());
    auto count=b.u8(25); std::size_t at=26;
    require(at,std::size_t(count)*7);
    std::vector<std::array<bool,3>> layers;
    for(unsigned i=0;i<count;++i,at+=7) {
        // RomReadBoolean normalizes nonzero bytes, then LoadMapInfo stores bools.
        layers.push_back({b.u8(at)!=0,b.u8(at+1)!=0,b.u8(at+2)!=0});
    }
    const auto cells=std::size_t(result.width)*std::size_t(result.height);
    for(const auto& layer:layers) if(layer[0]) {
        auto size=cells*(2+unsigned(layer[1])+unsigned(layer[2])); require(at,size); at+=size;
    }
    require(at,6);
    result.layer=b.u8(at); result.x=b.sbe16(at+1); result.y=b.sbe16(at+3); result.direction=b.u8(at+5);
    result.afterSpawn=at+6;
    return result;
}
FieldMapImages fieldMapImages(const Bytes& b) {
    const auto at=fieldMapStart(b).afterSpawn,end=eventStart(b);
    if(at>end || end-at<8) throw std::runtime_error("Field image metadata crosses event boundary");
    FieldMapImages out;
    for(unsigned i=0;i<2;++i) {const auto id=b.u8(at+i*2);out.ids[i]=id<128 ? int(id) : int(id)-256;out.palettes[i]=b.u8(at+i*2+1);}
    out.farEnabled=b.u8(at+4)!=0;out.backgroundAnimationEnabled=b.u8(at+7)!=0;return out;
}
FieldMapReferences fieldMapReferences(const Bytes& b) {
    const auto start=fieldMapStart(b);const auto at=start.afterSpawn,end=eventStart(b);
    if(at>end || end-at<19) throw std::runtime_error("Field map reference metadata crosses event boundary");
    const auto count=b.u8(at+18);
    if(std::size_t(count)*7>end-at-19) throw std::runtime_error("Field encounter records cross event boundary");
    std::int32_t weights=0;for(unsigned i=0;i<count;++i) weights+=b.u8(at+19+i*7+2);
    const auto& e=start.environment;
    FieldMapReferences out;out.values={e[6],count,e[2],e[3],e[0],e[1],weights,e[4],e[5],e[6],e[0],e[1]};
    out.flags={b.u8(at+16)!=0,b.u8(at+15)!=0};
    for(unsigned i=0;i<count;++i) {
        const auto p=at+19+i*7;
        const int x=std::min(int(b.u8(p+3)),start.width-1),y=std::min(int(b.u8(p+4)),start.height-1);
        out.areas.push_back({b.sbe16(p),b.u8(p+2),x,y,
            std::clamp(x+int(b.u8(p+5))-1,0,start.width-1),std::clamp(y+int(b.u8(p+6))-1,0,start.height-1)});
    }
    return out;
}
std::vector<FieldEvent> fieldEvents(const Bytes& b) {
    auto at=eventStart(b); auto count=b.u8(at++);
    std::vector<FieldEvent> events;
    for(unsigned i=0;i<count;++i) {
        b.require(at,65); FieldEvent event{}; event.sourceOffset=at;
        std::copy_n(b.data.begin()+at,63,event.header.begin());
        // Original GetBuffToWord uses LDRSB(high), LDRB(low), BFI: signed16.
        auto commands=b.sbe16(at+63); at+=65;
        if(commands<0 || std::size_t(commands)>b.data.size()-at)
            throw std::runtime_error("Field command count exceeds record data");
        for(int j=0;j<commands;++j) {
            auto size=b.u8(at++); b.require(at,size);
            event.commands.push_back({at,{b.data.begin()+at,b.data.begin()+at+size}}); at+=size;
        }
        events.push_back(std::move(event));
    }
    return events;
}
}
