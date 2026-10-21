#include "particle_runtime.h"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace seraph {
float particleReal(ConstBattleImageView p,unsigned at){const auto bits=p.u32(at);float value;std::memcpy(&value,&bits,4);return value;}
void particleReal(BattleImageView p,unsigned at,float value){std::uint32_t bits;std::memcpy(&bits,&value,4);p.put32(at,bits);}
void initializeParticle(ParticleImage& image){
    auto p=image.view();for(unsigned at=0x1c;at<=0x1c8;at+=4)if(at!=0x1a4)p.put32(at,0);
    for(unsigned n=0;n<16;++n){const unsigned at=0x24+24*n;p.put32(at+16,0x7f7fffee);p.put32(at+20,0xff7fffee);}
    for(unsigned n=3;n<6;++n){particleReal(p,0x24+24*n,1);p.put32(0x24+24*n+20,0);}
    for(unsigned n=9;n<13;++n){particleReal(p,0x24+24*n,1);particleReal(p,0x24+24*n+16,1);p.put32(0x24+24*n+20,0);}
}
void execParticle(ParticleImage& image){
    auto p=image.view();if(p.i32(0x1c8)>0){p.put32(0x1c8,p.u32(0x1c8)-1U);return;}if(p.i32(0x20)<1)return;
    for(unsigned n=0;n<16;++n){const unsigned at=0x24+24*n;const float velocity=particleReal(p,at+4),deceleration=particleReal(p,at+12);
        particleReal(p,at,std::min(particleReal(p,at+16),std::max(particleReal(p,at+20),particleReal(p,at)+velocity)));
        const float difference=particleReal(p,at+8)-deceleration;if(difference==0)continue;
        float positive=difference,negative=-difference;
        if(difference<0){const float amount=std::min(std::abs(velocity),std::abs(deceleration));positive=-amount;negative=amount;}
        particleReal(p,at+4,velocity+(velocity<0?negative:positive));
    }
    for(unsigned axis=0;axis<3;++axis){const unsigned at=0x28+24*axis;particleReal(p,at,particleReal(p,at)+particleReal(p,0x15c+24*axis));}
    p.put32(0x20,p.u32(0x20)-1U);
}
}
