#include "battle_hud.h"
#include <algorithm>

namespace seraph {
namespace {
using Draws=std::vector<BattleHudDraw>;
void text(Draws& out,std::string s,int x,int y,int flags=9,std::uint32_t color=0xffffffffU){out.push_back({BattleHudKind::text,{x,y,0,0},0,flags,color,std::move(s)});}
void icon(Draws& out,int id,int x,int y){if(id>=0)out.push_back({BattleHudKind::icon,{x,y,0,0},id,9});}
void fill(Draws& out,int x,int y,int w,int height,std::uint32_t color){out.push_back({BattleHudKind::fill,{x,y,w,height},0,0,color});}
bool show(ConstBattleImageView b,ConstBattleImageView a,unsigned timer){return a.i32(timer)>=b.i32(0x7de0)||(b.u32(0x7dbc)&1);}
int errorMessage(ConstBattleImageView a){
    for(auto pair:{std::pair<unsigned,int>{0x80,0x11f},{0,0x127},{0x1000,0x124},{0x800,0x123},{0x200,0x121},{0x4000,0x126},{0x400,0x122},{0x100,0x120}}){
        if(pair.first?(a.u32(0xb4)&pair.first):(a.u32(0xb8)&1))return pair.second;
    }
    return a.u32(0xb8)&0x40?0x152:-1;
}
void statusIcons(Draws& out,ConstBattleImageView b,ConstBattleImageView a,int x,int y,int language){
    const auto f=a.u32(0xb8);
    if(a.i32(0x140)!=32&&show(b,a,0x1b8))icon(out,a.i32(0x140)<32?0x71:0x70,x,y);
    if(a.i32(0x144)!=32&&show(b,a,0x1bc))icon(out,a.i32(0x144)>32?0x73:0x72,x+14,y);
    if(a.i32(0x14c)!=32&&show(b,a,0x1c0))icon(out,a.i32(0x14c)>32?0x75:0x74,x+28,y);
    if(f&2){if(show(b,a,0x1b0))icon(out,0x77,x+42,y);}
    else if(a.i32(0x138)!=16&&show(b,a,0x1b4))icon(out,a.i32(0x138)>15?0x76:0x78,x+42,y);
    if(!(a.u8(0xb4)&0xc0)&&(f&0x20)&&show(b,a,0x1e0))icon(out,0x79,x+56,y);
    if((f&0x80)&&((a.i32(0x1cc)/4)*std::int64_t(b.i32(0x7de0))>=b.i32(0x7de0)||(b.u32(0x7dbc)&1)))icon(out,language==2?0xb4:0x7a,x+70,y);
    if(a.i32(0x220)>0)for(unsigned i=0;i<8;++i)if(a.u32(0x224)&(1U<<i)){icon(out,0x7b+int(i),x+84,y);break;}
}
int gauge(int current,int maximum,int width){
    if(!maximum)return 0;
    const auto product=std::uint32_t(current)*std::uint32_t(width);
    const auto signedProduct=product<=INT32_MAX?std::int64_t(product):std::int64_t(product)-0x100000000LL;
    return std::min(width,int(signedProduct/maximum));
}
}
BattleHudAssets prepareBattleHudAssets(const std::filesystem::path& root){
    BattleHudAssets a;const auto data=Bytes::load(root/"sysanm.dat");a.animation=fieldAnimation(data,0);
    a.statusAnimation=std::make_shared<BattleAnimation>(fieldAnimation(data,3));
    for(unsigned i=0;i<4;++i){const auto p=root/("sysimg"+std::to_string(i)+"_0.png");a.images[i]=decodeFieldImage(Bytes::load(p));a.images[i].source=p;}return a;
}
bool battlePartyHudVisible(const BattleState& b){
    const auto v=b.view();if(v.i32(0x6de8)==0||v.u8(0x7d78))return false;
    return v.u8(0x7c4c)||!v.u8(0x6e0d)||std::uint32_t(v.u32(0x6e18)-2U)>3;
}
std::vector<BattleHudDraw> battlePartyHud(const BattleState& b,unsigned count,const BattleAnimation& animation,
    bool targets,const std::function<std::string(int)>& member,const std::function<std::string(int)>& message,int language,bool classic){
    if(count>5)throw Unsupported("Battle party HUD exceeds original active party slots");
    Draws out;const auto v=b.view();const int shift=classic?308:targets?0:168;
    out.push_back({BattleHudKind::window,{shift,275,640-shift,109}});
    std::optional<int> selected;if(v.u8(0x6e0d)&&v.u64(0x6e20)){const auto slot=battleActorSlot(v.u64(0x6e20));if(!slot)throw Unsupported("Battle party HUD lost its selected actor");selected=b.actor(*slot).i32(4);}
    for(unsigned slot=0;slot<count;++slot){const int row=105/int(count),y=int(slot)*row+280;const auto a=b.actor(slot);const bool active=selected&&*selected==int(slot);
        out.push_back({BattleHudKind::border,{shift+2,y-3,634-shift,row},active?2:0});
        if(!a.u8(0))continue;
        const auto name=member(a.i32(0x10));
        text(out,name,shift+12,y,9,active?0x000000ff:0xffffffff);
        if(active)text(out,name,shift+11,y-1,9,0xf8f800ff);
        const int numbers=shift+(targets?20:0);
        text(out,std::to_string(a.i32(0x30)),classic?410:numbers+152,y,12,a.i8(0xb4)<0?0xff0000ff:a.u8(0xbb)&0x20?0xf26522ff:0xffffffff);
        text(out,"/",classic?413:numbers+156,y);text(out,std::to_string(a.i32(0x2c)),classic?449:numbers+208,y,12);
        text(out,std::to_string(a.i32(0x38)),classic?476:numbers+250,y,12);
        if(!targets||classic){
            const auto& frame=animation.frames.at(0x88);const auto& inside=animation.frames.at(0x89);
            const int gaugeX=classic?481:422;
            const int gx=gaugeX+int(inside.x)-int(frame.x),gy=y+4+int(inside.y)-int(frame.y),width=int(inside.width);
            icon(out,0x88,gaugeX,y+4);
            const bool casting=a.u8(0xbe)&0x30;
            const int amount=casting?width:gauge(a.i32(0x408),a.i32(0x40c),width);
            if(amount>0){std::uint32_t dark,light;
                if(a.i32(0x408)>=a.i32(0x40c)&&(a.u8(0xbe)&0x38)){dark=0x283090ff;light=0xf8e000ff;}
                else if(a.i32(0x138)==16){dark=0xd0d0d0ff;light=0xf8f8f0ff;}
                else if(a.i32(0x138)<17){dark=0x10a0a0ff;light=0x28f8f8ff;}
                else {dark=0xb41818ff;light=0xf83030ff;}
                fill(out,gx,gy,amount,4,dark);fill(out,gx,gy+1,amount,2,light);
                if(casting){const int cast=a.i32(0x414)>0?gauge(a.i32(0x410),a.i32(0x414),width):width;
                    if(cast>0){fill(out,gx,gy,cast,4,0x00f878ff);fill(out,gx,gy+1,cast,2,0xf8f8f8ff);}}
            }
        }
        if(!classic||!targets)statusIcons(out,v,a,classic?538:targets?278:478,y,language);
        if(targets){constexpr std::array<unsigned,7> masks{64,2,1,4,8,16,32};constexpr std::array<int,7> icons{57,181,52,53,54,55,56};
            const int id=errorMessage(a);
            if(classic&&id>=0)text(out,message(id),538,y);
            else for(unsigned i=0;i<masks.size();++i)if(a.u32(0xb4)&masks[i])icon(out,icons[i],(classic?538:374)+14*int(i),y);
            if(!classic&&id>=0)text(out,message(id),504,y);
        }
    }
    return out;
}
std::vector<BattleHudDraw> battleEnemyHud(const BattleState& b,const std::function<std::string(int)>& enemy){
    std::array<std::array<int,2>,6> groups;for(auto& g:groups)g={-1,0};unsigned distinct=0,special=0;
    for(unsigned i=5;i<13;++i){const auto a=b.actor(i);if(!a.u8(0)||(a.u8(0xb4)&0xc0))continue;
        if(a.u8(0xba)&1){++special;continue;}
        for(unsigned j=0;j<5;++j)if(groups[j][0]==a.i32(0x10)||groups[j][0]==-1){if(groups[j][0]!=a.i32(0x10)){groups[j][0]=a.i32(0x10);++distinct;}++groups[j][1];break;}
    }
    if(special)groups[distinct]={0xdf,int(special)};
    Draws out{{BattleHudKind::window,{0,275,168,109}}};
    for(int i=0;i<5;++i)if(groups[i][0]!=-1){text(out,enemy(groups[i][0]),6,280+21*i);if(groups[i][1]>1)text(out,std::to_string(groups[i][1]),162,280+21*i,12);}
    return out;
}
namespace {
std::array<std::array<int,2>,6> enemyGroups(const BattleState& b){
    std::array<std::array<int,2>,6> groups;for(auto& g:groups)g={-1,0};unsigned distinct=0,special=0;
    for(unsigned i=5;i<13;++i){const auto a=b.actor(i);if(!a.u8(0)||(a.u8(0xb4)&0xc0))continue;
        if(a.u8(0xba)&1){++special;continue;}
        for(unsigned j=0;j<5;++j)if(groups[j][0]==a.i32(0x10)||groups[j][0]==-1){if(groups[j][0]!=a.i32(0x10)){groups[j][0]=a.i32(0x10);++distinct;}++groups[j][1];break;}
    }
    if(special)groups[distinct]={0xdf,int(special)};
    return groups;
}
void column(Draws& out,std::string s,int x,int y,int width,int flags=9,std::uint32_t color=0xffffffffU){
    out.push_back({BattleHudKind::text,{x,y,width,0},0,flags,color,std::move(s)});
}
}
std::vector<std::string> battleEnemyHudNames(const BattleState& b,const std::function<std::string(int)>& enemy){
    std::vector<std::string> names;
    const auto groups=enemyGroups(b);
    for(int i=0;i<5;++i)if(groups[i][0]!=-1)names.push_back(enemy(groups[i][0]));
    return names;
}
std::vector<BattleHudDraw> battleEnemyHud(const BattleState& b,const std::function<std::string(int)>& enemy,const BattleStrip& s){
    const auto groups=enemyGroups(b);
    Draws out{{BattleHudKind::window,s.enemy}};
    for(int i=0;i<5;++i)if(groups[i][0]!=-1){
        const int y=s.enemyTop+s.enemyRow*i;
        column(out,enemy(groups[i][0]),s.enemy[0]+s.enemyNameX,y,s.enemyNameWidth);
        if(groups[i][1]>1&&s.enemyCounts)column(out,std::to_string(groups[i][1]),s.enemy[0]+s.enemyCountRight,y,std::max(8,s.enemyCountRight-s.enemyNameX-s.enemyNameWidth),12);
    }
    return out;
}
std::vector<BattleHudDraw> battlePartyHud(const BattleState& b,unsigned count,const BattleAnimation& animation,
    bool targets,const std::function<std::string(int)>& member,const std::function<std::string(int)>& message,int language,const BattleStrip& s){
    if(count>5)throw Unsupported("Battle party HUD exceeds original active party slots");
    Draws out;const auto v=b.view();
    out.push_back({BattleHudKind::window,s.party});
    std::optional<int> selected;if(v.u8(0x6e0d)&&v.u64(0x6e20)){const auto slot=battleActorSlot(v.u64(0x6e20));if(!slot)throw Unsupported("Battle party HUD lost its selected actor");selected=b.actor(*slot).i32(4);}
    for(unsigned slot=0;slot<count;++slot){const int y=int(slot)*s.row+s.top;const auto a=b.actor(slot);const bool active=selected&&*selected==int(slot);
        out.push_back({BattleHudKind::border,s.partyRow(int(slot)),active?2:0});
        if(!a.u8(0))continue;
        const auto name=member(a.i32(0x10));
        column(out,name,s.nameX,y,s.nameWidth+2,9,active?0x000000ff:0xffffffff);
        if(active)column(out,name,s.nameX-1,y-1,s.nameWidth+2,9,0xf8f800ff);
        column(out,std::to_string(a.i32(0x30)),s.hpRight,y,s.numberWidth,12,a.i8(0xb4)<0?0xff0000ff:a.u8(0xbb)&0x20?0xf26522ff:0xffffffff);
        column(out,"/",s.slashX,y,s.maxRight-s.numberWidth-s.slashX);
        column(out,std::to_string(a.i32(0x2c)),s.maxRight,y,s.numberWidth,12);
        column(out,std::to_string(a.i32(0x38)),s.mpRight,y,s.mpWidth,12);
        {
            // The ATB gauge: the original frame and its fill, or the thin
            // bar of the Remaster look under the row.
            const auto& frame=animation.frames.at(0x88);const auto& inside=animation.frames.at(0x89);
            const int gx=s.thinGauge?s.gaugeX:s.gaugeX+int(inside.x)-int(frame.x);
            const int gy=s.thinGauge?y+s.gaugeDrop:y+4+int(inside.y)-int(frame.y);
            const int width=s.thinGauge?s.gaugeWidth:int(inside.width),thick=s.thinGauge?s.gaugeThick:4;
            if(s.thinGauge)fill(out,gx,gy,width,thick,0x00000080);
            else icon(out,0x88,s.gaugeX,y+4);
            const bool casting=a.u8(0xbe)&0x30;
            const int amount=casting?width:gauge(a.i32(0x408),a.i32(0x40c),width);
            if(amount>0){std::uint32_t dark,light;
                if(a.i32(0x408)>=a.i32(0x40c)&&(a.u8(0xbe)&0x38)){dark=0x283090ff;light=0xf8e000ff;}
                else if(a.i32(0x138)==16){dark=0xd0d0d0ff;light=0xf8f8f0ff;}
                else if(a.i32(0x138)<17){dark=0x10a0a0ff;light=0x28f8f8ff;}
                else {dark=0xb41818ff;light=0xf83030ff;}
                if(s.thinGauge)fill(out,gx,gy,amount,thick,light);
                else{fill(out,gx,gy,amount,4,dark);fill(out,gx,gy+1,amount,2,light);}
                if(casting){const int cast=a.i32(0x414)>0?gauge(a.i32(0x410),a.i32(0x414),width):width;
                    if(cast>0){
                        if(s.thinGauge)fill(out,gx,gy,cast,thick,0x00f878ff);
                        else{fill(out,gx,gy,cast,4,0x00f878ff);fill(out,gx,gy+1,cast,2,0xf8f8f8ff);}
                    }}
            }
        }
        // Status: the icons while commands are chosen; while a target is
        // chosen, what stops the member from being one, in words.
        const int id=targets?errorMessage(a):-1;
        if(id>=0&&s.statusWidth>0)column(out,message(id),s.statusX,y,s.statusWidth);
        else if(s.statusWidth>=14){
            Draws icons;statusIcons(icons,v,a,s.statusX,y,language);
            for(auto& d:icons)if(d.rect[0]+14<=s.statusX+s.statusWidth)out.push_back(std::move(d));
        }
    }
    return out;
}
int battleEnemyHudRow(const BattleState& b,unsigned slot){
    if(slot<5||slot>=13)return -1;
    std::array<int,6> groups;groups.fill(-1);unsigned distinct=0;bool special=false;
    const auto listed=[&](unsigned i){const auto a=b.actor(i);return a.u8(0)&&!(a.u8(0xb4)&0xc0);};
    if(!listed(slot))return -1;
    for(unsigned i=5;i<13;++i){
        if(!listed(i))continue;
        const auto a=b.actor(i);
        if(a.u8(0xba)&1){special=true;continue;}
        for(unsigned j=0;j<5;++j)if(groups[j]==a.i32(0x10)||groups[j]==-1){if(groups[j]==-1){groups[j]=a.i32(0x10);++distinct;}break;}
    }
    const auto a=b.actor(slot);
    if(a.u8(0xba)&1)return special&&distinct<5?int(distinct):-1;
    for(int j=0;j<5;++j)if(groups[std::size_t(j)]==a.i32(0x10))return j;
    return -1;
}
BattleDrawCommand battleHudIcon(const BattleHudAssets& assets,const BattleHudDraw& d){
    const auto& f=assets.animation.frames.at(d.value);const int texture=assets.animation.imageReferences.at(f.texture)[1];
    if(texture<0||texture>=4)throw Unsupported("Battle HUD icon requires its original system texture");
    return {texture,-1,0,0,{int(f.x),int(f.y),int(f.width),int(f.height)},
        {float(d.rect[0]),float(d.rect[1]),float(f.width),float(f.height)},0xffffffff};
}
}
