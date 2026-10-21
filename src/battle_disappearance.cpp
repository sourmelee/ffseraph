#include "battle_disappearance.h"
#include <algorithm>
#include <cmath>
namespace seraph {
namespace {
template<class F,class... A> auto call(const F& f,const char* name,A... args){if(!f)throw Unsupported(std::string("Native battle action requires ")+name);return f(args...);}
}
void validateBattleParticles(const FieldEffects& f){
    const auto count=f.particlePool.used.size()+f.particlePool.free.size();
    if(count!=f.particles.size()||count>512)throw Unsupported("Particle manager capacity differs from its original owner");
    std::vector<bool> seen(count);
    for(const auto* list:{&f.particlePool.used,&f.particlePool.free})for(int id:*list){
        if(id<0||std::size_t(id)>=count||seen[id])throw Unsupported("Particle manager has an invalid/duplicate slot");seen[id]=true;}
    for(int id:f.particlePool.used){const auto& particle=f.particles[id];const auto p=particle.image.view();
        if(!particle.disappearance||p.i32(0x1c)!=1||!p.u8(0x18))throw Unsupported("BattleMain ParticleManager::Exec requires live particle execution");}
}
bool beginBattleDisappearance(FieldEffects& f,PaletteControllers& palettes,const BattleDisappearanceSource& source){
    if(source.textures.empty())return false;
    validateBattleParticles(f);
    if(source.width<1||source.width>32767||source.height<1||source.height>32767||!std::isfinite(source.home[0])||!std::isfinite(source.home[1]))
        throw Unsupported("Disappearance requires original logical image dimensions and model origin");
    for(int texture:source.textures)if(texture<19||texture>=35)throw Unsupported("Disappearance image is outside the original monster texture owners");
    for(int texture:source.textures)palettes.setStaticDisappearance(texture);
    const int strips=std::max(3,int(float(source.height)*0.125f));const float width=float(source.width),height=float(source.height),count=float(strips),strip=height/count;
    for(int row=0;row<strips;++row){const int id=f.particlePool.allocate();if(id<0)continue;
        auto& particle=f.particles[id];auto p=particle.image.view();particle.disappearance=true;p.put8(0,1);p.put16(0x18,0x101);p.put32(0x1c,1);p.put32(0x20,20);p.put64(0x1a8,unsigned(source.textures[0])+1U);
        particleReal(p,0x1c0,width);particleReal(p,0x1c4,strip);particleReal(p,0x1b0,width);particleReal(p,0x1b4,strip);particleReal(p,0x1b8,0);particleReal(p,0x1bc,float(row)*strip);
        particleReal(p,0x24,source.home[0]);particleReal(p,0x3c,(source.home[1]-height*0.5f)+strip*0.5f+float(row)*strip);particleReal(p,0x54,0);
        particleReal(p,0x28,(((width/20.f+width/20.f)/-3.f)/count)*float(strips-row));particleReal(p,0x40,0);particleReal(p,0x58,0);++f.particlesCreated;
    }
    return true;
}
void execBattleParticles(FieldEffects& f){
    validateBattleParticles(f);const auto order=f.particlePool.used;
    for(int id:order){auto& particle=f.particles[id];execParticle(particle.image);++f.particlesExecuted;
        if(particle.image.view().i32(0x20)<1){initializeParticle(particle.image);particle.disappearance=false;f.particlePool.release(id);++f.particlesReleased;}}
}
void execBattleEnemyDeathAction(BattleState& b,unsigned slot,const BattleActionServices& s){
    auto a=b.actor(slot);auto v=b.view();const auto record=std::int64_t(0x508)+std::int64_t(a.i32(0x608))*32;
    if(record<0||record+32>std::int64_t(a.size()))throw Unsupported("Enemy death action is outside its original stack");
    const auto at=unsigned(record);const auto step=a.i32(at+8);
    if(step==100){call(s.stopSecondarySE,"secondary sound stop");resetBattleAction(b,slot);
        if(a.i32(0x14)==1){a.put32(0xb4,a.u32(0xb4)|128U);if(a.u8(0x628))call(s.setAnimation,"dead animation",slot,9);else call(s.setVisible,"dead model visibility",slot,false);}return;}
    if(step!=0)return;
    if(!a.u8(0x628)){call(s.startEnemyDisappearance,"original enemy disappearance owners",slot);
        const bool flee=(a.u8(0xbe)&4U)!=0;call(s.reserveSecondarySE,"disappearance sound",flee?11:13);if(flee)a.put32(0xbc,a.u32(0xbc)&~0x40000U);
        v.put32(0x7df8,std::max(v.i32(0x7df8),20));v.put32(0x7df4,v.u32(0x7df4)|2U);}
    a.put32(at+8,100);
}
}
