#include "field_event_reference.h"
#include <cstring>

namespace seraph {
namespace {
std::int32_t word(std::uint32_t v){std::int32_t s;std::memcpy(&s,&v,4);return s;}
int moveCell(const FieldTileMap* map,int layer,int value,int delta,bool vertical) {
    if(!map)throw Unsupported("Event coordinate movement requires the live map");
    auto sum=std::uint32_t(value)+std::uint32_t(delta);
    if(layer>=0 && std::size_t(layer)<map->layers.size() &&
       (vertical?map->layers[layer].wrapY:map->layers[layer].wrapX)) {
        const int n=vertical?map->start.height:map->start.width;
        const auto s=word(sum+std::uint32_t(n));
        // AArch64 SDIV truncates toward zero and returns zero for a zero divisor.
        const auto q=n?std::int64_t(s)/n:0;
        return word(std::uint32_t(s)-std::uint32_t(q)*std::uint32_t(n));
    }
    return word(sum);
}
}
std::int32_t fieldEventRecordReference(const std::vector<FieldEvent>& events,std::size_t event,int index,
    std::optional<std::size_t> runningRoot,std::optional<std::size_t> runningEvent,
    const std::function<std::size_t(std::size_t)>& depth,
    const std::function<std::array<std::size_t,2>(std::size_t,std::size_t)>& record) {
    if(event>=events.size())throw Unsupported("Event record query requires its loaded root");
    const bool running=runningEvent && *runningEvent==event;
    if(running && !runningRoot)throw Unsupported("Event record query requires its running root");
    const auto root=running?*runningRoot:event;
    const auto count=std::ptrdiff_t(depth(root))-(runningRoot && *runningRoot==root?1:0);
    const int back=index==3?(running?0:1):(index==5 || index==6)?(running?1:2):(running?10:11);
    const auto slot=std::size_t(std::max<std::ptrdiff_t>(count-back,0));
    const auto r=record(root,slot);
    if(index==5 || index==7)return events.at(r[0]).id();
    return std::int32_t(r[1]);
}
std::array<int,3> fieldPassFlagsQuery(int index,int x,int y,int layer,const std::array<int,16>& dirs) {
    const auto step=std::uint32_t(index-3);
    if(step<8)return {int(step>>2),word(std::uint32_t(x)+std::uint32_t(dirs[step&3])),word(std::uint32_t(y)+std::uint32_t(dirs[8+(step&3)]))};
    const int chosen=index-1;
    return {std::uint32_t(chosen)>1?layer:chosen,x,y};
}
std::int32_t fieldPassFlagsValue(std::uint32_t raw) {
    const auto v=word(raw);const int shifted=(v<0?v+15:v)>>4;
    return word(std::uint32_t(v&~shifted&0xf));
}
std::int32_t fieldEventReference(const FieldBanks& banks,int id,int type,int index,int controlId,
    const std::vector<FieldEvent>& events,const FieldActors* actors,const FieldTileMap* map,
    const FieldResources* resources,const FieldEventRecordQuery& record,unsigned* diagnostics) {
    const bool player=id==controlId;
    const auto at=std::find_if(events.begin(),events.end(),[&](const auto& e){return e.id()==id;});
    if(!player && at==events.end())throw Unsupported("Event reference requires loaded event "+std::to_string(id));
    const FieldEvent* event=player?nullptr:&*at;
    const auto bad=[&]()->std::int32_t {if(diagnostics)++*diagnostics;return 0;};
    const auto actor=[&]()->const FieldActor* {
        if(!actors)throw Unsupported("Event reference requires the live actor registry");
        // GetCharaOfEventID scans all64 slots, including literal -1 and duplicates.
        for(const auto& a:actors->slots())if(a[FieldActor::id]==id)return &a;
        return nullptr;
    };
    const auto requiredActor=[&]()->const FieldActor& {auto* a=actor();if(!a)throw Unsupported("Event reference requires actor "+std::to_string(id));return *a;};
    if(type==0) {
        if(index<0 || index>11)return bad();
        if(index==0)return id;
        if(index==4) {
            if(!banks.eventActiveReference)throw Unsupported("Event reference requires the live activity owner");
            return banks.eventActiveReference(banks,id);
        }
        if(index==9) return !player && event->header[7] ? (event->header[6]&3)<<6 : requiredActor()[FieldActor::flags];
        if(player)return index==11?1:bad();
        if(index==1 || index==2)return event->header[3+index];
        if(index==10)return event->header[8];
        if(index==11)return event->header[47];
        if(!record)throw Unsupported("Event reference requires the live record stacks");
        return record(std::size_t(at-events.begin()),index);
    }
    if(type==1) {
        int x,y,layer,direction;
        if(player || event->header[7]==0){const auto& a=requiredActor();x=a[FieldActor::x];y=a[FieldActor::y];layer=a[FieldActor::layer];direction=a[FieldActor::look];}
        else{x=event->header[2];y=event->header[3];layer=event->header[46];direction=0;}
        if(index<0 || index>22)return bad();
        const auto pack=[&](int px,int py){return word(std::uint32_t(px)|(std::uint32_t(layer)<<20)|(std::uint32_t(py)<<8));};
        if(!index)return pack(x,y);
        if(index<=4)return std::array<int,4>{x,y,layer,direction}[index-1];
        if(index==21)return layer==0;
        if(index==22)return direction^1;
        constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};
        if(index<=8){const int s=((index-5)&0xfe)-1;return pack(moveCell(map,layer,x,s*(index&1),false),moveCell(map,layer,y,s*((index-5)&1),true));}
        if(index<=12)return pack(moveCell(map,layer,x,dx[index-9],false),moveCell(map,layer,y,dy[index-9],true));
        if(index<=16)return moveCell(map,layer,x,dx[index-13],false);
        return moveCell(map,layer,y,dy[index-17],true);
    }
    if(type==2)return player?0:event->header[7]; // Index is ignored natively.
    if(type==3) {
        auto* a=actor();if(!a || index<0 || index>3)return bad();
        if(index==0)return (*a)[FieldActor::header40];
        if(index==3)return (*a)[FieldActor::anime];
        if(!resources)throw Unsupported("Event image reference requires its resource registry");
        const int image=(*a)[FieldActor::image];
        if(image<0 || std::size_t(image)>=resources->characters().size())throw Unsupported("Event image reference is outside its resource registry");
        const auto& info=resources->characters()[image];return index==1?info.image:info.palette;
    }
    if(type==4) {
        // GetPassFlags(chara, layer, x, y, 0xf) (FFOracle events.md "Target 6", c:117339): index 1 / 2
        // layer 0 / 1 at the chara; 3..10 one unwrapped step in direction (i-3)&3 on layer (i-3)>>2;
        // else the chara's layer. Returned as v & ~(v >> 4) & 0xf, the shift of v + 15 when negative.
        const auto* a=actor();if(!a)return bad();
        if(!banks.passFlagsReference)throw Unsupported("Event pass-flag reference requires the live collision owner");
        const auto q=fieldPassFlagsQuery(index,(*a)[FieldActor::x],(*a)[FieldActor::y],(*a)[FieldActor::layer]);
        return fieldPassFlagsValue(banks.passFlagsReference(std::size_t(a-actors->slots().data()),q[0],q[1],q[2]));
    }
    return bad(); // Original diagnostic-only invalid type/index path.
}
}
