#include "battle_control_draw.h"
#include <cmath>
namespace seraph {
std::vector<BattleDrawCommand> battleDoomNumberDraw(ConstBattleImageView a,unsigned flags,bool visible,
    std::array<float,2> position,std::array<float,2> size,float offset){
    if(!a.u8(0)||(a.u8(0xb4)&0xc0U)||(a.u8(0xb9)&4U)||!visible||!(a.u8(0xb8)&1U)||a.u8(0x504))return {};
    const int count=a.i32(0x1f0);if(count<0||count>99)throw Unsupported("Doom display requires its original bounded counter");
    const auto integer=[](float v){if(!std::isfinite(v)||double(v)<INT32_MIN||double(v)>INT32_MAX)throw Unsupported("Doom display requires representable original geometry");return int(v);};
    const float half=size[0]*0.5f;int x=integer(float(integer(position[0]))-half),y=integer(position[1]+offset-size[1]*0.5f);
    if(a.i32(0x14)==1){y-=16;x=integer(half+float(x)-16.f);}
    const bool reverse=flags&4U;if(reverse)x+=16;std::vector<BattleDrawCommand> out;
    const auto digit=[&](int number,int dx){out.push_back({2,a.i32(4),9,int(reverse),{number*16,0,15,15},{float(dx),float(y),16,16}});};
    if(count/10>0)digit(count/10,x);digit(count%10,x+(reverse?-16:16));return out;
}
}
