#include "field_world_map.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace seraph {
namespace {
constexpr float viewSize=384.0f;
float low(float zoom) {return -(zoom*384.0f)- -384.0f;}
float clampView(float value,float zoom) {return std::min(0.0f,std::max(value,low(zoom)));}
}
// MoveValue(float, float, float): one step of |step| toward the target, landing on it.
float fieldMoveValue(float from,float to,float step) {
    const float d=to-from,s=std::fabs(step);
    if(s<=std::fabs(d)) {
        if(0.0f<=d) return 0.0f<d?s+from:to;
        return from-s;
    }
    return to;
}
void FieldWorldMap::createList(int next) {
    const int kind=tabKind(next);
    tab=next;
    std::vector<std::int64_t> keys;
    for(std::size_t i=0;i<places.size()&&keys.size()<256;++i)
        if(places[i].kind==kind)keys.push_back(std::int64_t(std::int32_t(std::uint32_t(i)|std::uint32_t(places[i].order)<<8)));
    // GameClass::QuickSort over GameClass+0x185c0: the record index in the low byte makes
    // every key unique, so the native partitioning settles on plain ascending order.
    std::sort(keys.begin(),keys.end());
    list.clear();for(const auto k:keys)list.push_back(int(k&0xff));
    // The previous list's highlighted item carries into the new one (SetFirstSelectID).
    if(list.empty())selection=-1;
    else if(selection>=int(list.size()))selection=int(list.size())-1;
}
std::array<float,2> FieldWorldMap::scale() const {
    return {viewSize/float(image.width)*zoom[0],viewSize/float(image.height)*zoom[1]};
}
std::array<float,2> FieldWorldMap::point(int x,int y) const {
    const auto s=scale();
    const float fw=float(image.width-0x24)/float(mapSize[0]),fh=float(image.height-0x24)/float(mapSize[1]);
    // The original fuses both multiply-adds (ARM fmadd; FFOracle worldmap_oracle).
    return {std::fmaf(s[0],std::fmaf(fw,float(x),18.0f),view[0]),std::fmaf(s[1],std::fmaf(fh,float(y),18.0f),view[1])};
}
void FieldWorldMap::center(int place) {
    const auto& p=places.at(std::size_t(place));
    const auto s=scale();
    const float fw=float(image.width-0x24)/float(mapSize[0]),fh=float(image.height-0x24)/float(mapSize[1]);
    // ExecWorldMap list event 2: fmadd(fmadd(fw, cell, 18), scale, view), checked on ARM by
    // FFOracle's tools/worldmap_oracle.py (9,600 cases, 0 mismatches).
    const float ax=std::fmaf(std::fmaf(fw,float(p.x),18.0f),s[0],view[0]),ay=std::fmaf(std::fmaf(fh,float(p.y),18.0f),s[1],view[1]);
    target[0]=std::min(0.0f,std::max((192.0f-ax)+view[0],low(zoom[0])));
    target[1]=std::min(0.0f,std::max((192.0f-ay)+view[1],low(zoom[1])));
}
void FieldWorldMap::ease() {
    for(auto& z:zoom)z=std::max(1.0f,std::min(z,3.5f));
    target[0]=clampView(target[0],zoom[0]);
    target[1]=clampView(target[1],zoom[1]);
    if(target[0]!=view[0]) {
        const float step=std::max(8.0f,std::min(::fabsf(target[0]-view[0])*0.25f,32.0f));
        view[0]=fieldMoveValue(view[0],target[0],step*zoom[0]);
    }
    if(target[1]!=view[1]) {
        // The original measures the vertical step from the horizontal target (+0xc68).
        const float step=std::max(8.0f,std::min(::fabsf(target[0]-view[1])*0.25f,32.0f));
        view[1]=fieldMoveValue(view[1],target[1],step*zoom[1]);
    }
    view[0]=clampView(view[0],zoom[0]);
    view[1]=clampView(view[1],zoom[1]);
}
bool FieldWorldMap::step(std::uint32_t pressed,const std::function<void(int)>& soundEffect) {
    ++frames;
    // Tab buttons first: a changed tab rebuilds the list and ends the frame.
    if(pressed&0x50000U) {
        const int next=(pressed&0x10000U)?0:1;
        if(next!=tab)createList(next);
        return false;
    }
    if(pressed&0x400000U) {soundEffect(1);return true;}
    // List event 2: the highlighted item's place becomes the view target.
    if(pressed&0xa0000U) {
        if(list.empty())return false;
        if(selection<0)selection=0;
        else if(pressed&0x20000U)selection=std::max(0,selection-1);
        else selection=std::min(int(list.size())-1,selection+1);
        center(list[std::size_t(selection)]);
        return false;
    }
    if((pressed&0x100000U)&&highlighted()>=0) {center(highlighted());return false;}
    if(pressed&0x280U) {
        // Pinch stand-in: zoom about the view centre, then follow it at once.
        for(unsigned axis=0;axis<2;++axis) {
            const float before=zoom[axis];
            const float after=std::max(1.0f,std::min(3.5f,before+((pressed&0x200U)?0.5f:-0.5f)));
            const float u=(192.0f-view[axis])/before;
            zoom[axis]=after;
            view[axis]=target[axis]=clampView(192.0f-u*after,after);
        }
    }
    ease();
    return false;
}
std::vector<int> fieldEventDestinations(const FieldEvent& event) {
    std::vector<int> maps;
    const auto word=[](const std::vector<std::uint8_t>& b,std::size_t at){return int(std::int16_t(std::uint16_t(b[at]<<8|b[at+1])));};
    const auto add=[&](int map){if(map>0&&std::find(maps.begin(),maps.end(),map)==maps.end())maps.push_back(map);};
    for(std::size_t i=0;i<event.commands.size();++i) {
        const auto& b=event.commands[i].bytes;
        if(b.size()>=12&&b[0]==0x41&&!(b[1]&1))add(word(b,2));
        if(b.size()<3||b[0]!=0x6b||i+1>=event.commands.size())continue;
        const auto& call=event.commands[i+1].bytes;
        if(call.size()<5||call[0]!=0x66||call[1]!=1||word(call,3)!=0x104)continue;
        for(std::size_t k=0,at=3;k<b[2]&&at+6<=b.size();++k,at+=6)
            if(!word(b,at)&&!word(b,at+2))add(word(b,at+4));
    }
    return maps;
}
FieldWorldMap fieldWorldMap(const std::vector<FieldEvent>& local,const std::function<bool(const FieldEvent&)>& appears,
    const FieldWorldMapCell& charaCell,std::array<int,2> mapSize,ImagePixels image) {
    if(mapSize[0]<=0||mapSize[1]<=0)throw Unsupported("World map requires the loaded map size");
    if(image.width<=0x24||image.height<=0x24)throw Unsupported("World map requires its sys_etc_img0_0 texture");
    FieldWorldMap m;m.mapSize=mapSize;m.image=std::move(image);
    for(std::size_t i=0;i<local.size();++i) {
        const auto& e=local[i];const auto& h=e.header;
        if(!appears(e)||!h[0x2f])continue;
        FieldWorldMapPlace p;p.event=int(i);p.kind=h[0x2f];
        p.message=std::int16_t(std::uint16_t(h[0x30]<<8|h[0x31]));
        p.order=int(h[0x32])<<8|h[0x33];
        if(h[7]){p.x=h[2];p.y=h[3];p.width=h[4];p.height=h[5];}
        else {
            const auto cell=charaCell(e);
            if(!cell)throw Unsupported("World map place requires its event character");
            p.x=(*cell)[0]&255;p.y=(*cell)[1]&255;
        }
        m.places.push_back(p);
    }
    m.createList(0);
    return m;
}
}
