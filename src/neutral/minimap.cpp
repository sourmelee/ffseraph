#include "minimap.h"
#include <algorithm>
#include <array>

namespace seraph::neutral {
namespace {
constexpr std::array<std::uint8_t,4> rgba(std::uint8_t r,std::uint8_t g,std::uint8_t b,std::uint8_t a){return {r,g,b,a};}
void plot(ImagePixels& img,int x,int y,std::array<std::uint8_t,4> c){
    if(x<0||y<0||x>=img.width||y>=img.height)return;
    auto* d=&img.rgba[(std::size_t(y)*std::size_t(img.width)+std::size_t(x))*4];
    d[0]=c[0];d[1]=c[1];d[2]=c[2];d[3]=c[3];
}
void fillRect(ImagePixels& img,int x,int y,int w,int h,std::array<std::uint8_t,4> c){
    for(int j=0;j<h;++j)for(int i=0;i<w;++i)plot(img,x+i,y+j,c);
}
}

ImagePixels renderMinimap(const Traveller& traveller,const Game* game,int maxTiles,int opacity){
    const auto& walker=traveller.walker();
    const auto& map=walker.map();
    if(map.width<=0||map.height<=0)return {};
    maxTiles=std::clamp(maxTiles,8,96);
    const std::uint8_t alpha=std::uint8_t(std::clamp(opacity,0,255));
    const int level=walker.level();
    const int px=walker.x(),py=walker.y();
    const int viewW=std::min(map.width,maxTiles),viewH=std::min(map.height,maxTiles);
    const bool wrapX=(map.round&1)!=0,wrapY=(map.round&2)!=0;
    const auto startFor=[](int pos,int total,int view,bool wrap){
        if(total<=view)return 0;
        const int half=pos-view/2;
        return wrap?half:std::clamp(half,0,total-view);
    };
    const int startX=startFor(px,map.width,viewW,wrapX);
    const int startY=startFor(py,map.height,viewH,wrapY);
    const int cell=(viewW<=32&&viewH<=32)?3:2;
    const int border=2;
    ImagePixels out;
    out.width=viewW*cell+2*border;
    out.height=viewH*cell+2*border;
    out.rgba.assign(std::size_t(out.width)*std::size_t(out.height)*4,0);

    const auto borderColor=rgba(200,214,236,std::uint8_t(std::min(255,int(alpha)+30)));
    const auto bgColor=rgba(10,16,34,alpha);
    const auto wallColor=rgba(20,30,58,alpha);
    const auto floorColor=rgba(96,128,168,alpha);
    const auto exitColor=rgba(96,220,255,255);
    const auto npcColor=rgba(128,236,144,255);
    const auto chestColor=rgba(255,212,72,255);
    const auto playerColor=rgba(255,76,76,255);
    const auto playerRing=rgba(255,255,255,255);

    // Frame and background
    fillRect(out,0,0,out.width,out.height,bgColor);
    for(int x=0;x<out.width;++x){plot(out,x,0,borderColor);plot(out,x,out.height-1,borderColor);}
    for(int y=0;y<out.height;++y){plot(out,0,y,borderColor);plot(out,out.width-1,y,borderColor);}

    const auto wrapCoord=[](int v,int total,bool wrap){
        if(!wrap)return v;
        return (v%total+total)%total;
    };
    for(int j=0;j<viewH;++j)for(int i=0;i<viewW;++i){
        const int tx=wrapCoord(startX+i,map.width,wrapX);
        const int ty=wrapCoord(startY+j,map.height,wrapY);
        const bool blocked=map.blocked(tx,ty,level);
        fillRect(out,border+i*cell,border+j*cell,cell,cell,blocked?wallColor:floorColor);
    }

    const auto toView=[&](int tx,int ty)->std::optional<std::array<int,2>>{
        int dx=tx-startX,dy=ty-startY;
        if(wrapX){dx=(dx%map.width+map.width)%map.width;}
        if(wrapY){dy=(dy%map.height+map.height)%map.height;}
        if(dx<0||dy<0||dx>=viewW||dy>=viewH)return std::nullopt;
        return std::array<int,2>{border+dx*cell,border+dy*cell};
    };

    // Exits / doors
    const Story emptyStory;
    const Story& story=game?game->story:emptyStory;
    for(const auto* w:traveller.ways().onMap(traveller.map(),level,story)){
        for(int dy=0;dy<w->high;++dy)for(int dx=0;dx<w->wide;++dx){
            if(const auto pos=toView(w->x+dx,w->y+dy))fillRect(out,(*pos)[0],(*pos)[1],cell,cell,exitColor);
        }
    }

    // NPCs
    for(const auto& spot:traveller.crowd().peopleSpots()){
        if(spot[2]!=level)continue;
        if(const auto pos=toView(spot[0],spot[1]))fillRect(out,(*pos)[0],(*pos)[1],cell,cell,npcColor);
    }

    // Unopened chests
    for(const auto* c:traveller.crowd().chests()){
        if(c->level!=level)continue;
        if(game&&chestOpened(*game,c->mark))continue;
        if(const auto pos=toView(c->x,c->y))fillRect(out,(*pos)[0],(*pos)[1],cell,cell,chestColor);
    }

    // Player marker (contrasting bright dot with subtle ring)
    if(const auto pos=toView(px,py)){
        fillRect(out,(*pos)[0]-1,(*pos)[1]-1,cell+2,cell+2,playerRing);
        fillRect(out,(*pos)[0],(*pos)[1],cell,cell,playerColor);
    }
    return out;
}
}
