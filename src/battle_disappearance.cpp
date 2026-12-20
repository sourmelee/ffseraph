#include "battle_disappearance.h"
#include <algorithm>
#include <cmath>
#include <cstring>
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
bool beginBattleZantetsukenDisappearance(FieldEffects& f,PaletteControllers& palettes,const BattleDisappearanceSource& source,bool split){
    if(source.textures.empty())return false;
    validateBattleParticles(f);
    for(int texture:source.textures)if(texture<19||texture>=35)throw Unsupported("Zantetsuken image is outside the original monster texture owners");
    for(int texture:source.textures)palettes.setEventFade(texture,0x00000000U,0xa0,0x3c,false,0);
    if(!split)return false;
    if(source.width<1||source.width>32767||source.height<1||source.height>32767||!std::isfinite(source.home[0])||!std::isfinite(source.home[1]))
        throw Unsupported("Zantetsuken requires original logical image dimensions and model origin");
    const float width=float(source.width),strip=float(source.height)/3.0f;
    for(int row=0;row<3;++row){const int id=f.particlePool.allocate();if(id<0)continue;
        auto& particle=f.particles[id];auto p=particle.image.view();particle.disappearance=true;p.put8(0,1);p.put16(0x18,0x101);p.put32(0x1c,1);p.put32(0x20,60);p.put64(0x1a8,unsigned(source.textures[0])+1U);
        particleReal(p,0x1c0,width);particleReal(p,0x1c4,strip);particleReal(p,0x1b0,width);particleReal(p,0x1b4,strip);particleReal(p,0x1b8,0);particleReal(p,0x1bc,strip*float(row));
        particleReal(p,0x24,source.home[0]);particleReal(p,0x3c,(source.home[1]-float(source.height)*0.5f)+strip*0.5f+float(row)*strip);particleReal(p,0x54,0);
        particleReal(p,0x28,(row&1)?width/60.0f:-(width/60.0f));particleReal(p,0x40,0);particleReal(p,0x58,0);
        // SetColorVelocity(0, 0, 0, 0xbc888889): alpha -1/60 per frame.
        std::uint32_t bits=0xbc888889U;float alpha;std::memcpy(&alpha,&bits,4);particleReal(p,0x148,alpha);
        ++f.particlesCreated;
    }
    return true;
}
void execBattleZantetsukenDeathAction(BattleState& b,unsigned slot,const BattleActionServices& s){
    auto a=b.actor(slot);auto v=b.view();const auto record=std::int64_t(0x508)+std::int64_t(a.i32(0x608))*32;
    if(record<0||record+32>std::int64_t(a.size()))throw Unsupported("Zantetsuken death action is outside its original stack");
    const auto at=unsigned(record);const auto step=a.i32(at+8);
    if(step==1){resetBattleAction(b,slot);
        if(a.i32(0x14)==1){a.put32(0xb4,a.u32(0xb4)|128U);if(a.u8(0x628))call(s.setAnimation,"dead animation",slot,9);else call(s.setVisible,"dead model visibility",slot,false);}return;}
    if(step!=0)return;
    call(s.startZantetsukenDisappearance,"Zantetsuken disappearance owners",slot);
    call(s.reserveSecondarySE,"Zantetsuken sound",0x68);
    v.put32(0x7df8,std::max(v.i32(0x7df8),0x3c));v.put32(0x7df4,v.u32(0x7df4)|2U);
    a.put32(at+8,1);
}
void execBattleParticles(FieldEffects& f){
    validateBattleParticles(f);const auto order=f.particlePool.used;
    for(int id:order){auto& particle=f.particles[id];execParticle(particle.image);++f.particlesExecuted;
        if(particle.image.view().i32(0x20)<1){initializeParticle(particle.image);particle.disappearance=false;particle.bossFragment=false;f.particlePool.release(id);++f.particlesReleased;}}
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
namespace {
void bossShake(BattleImageView v,bool on) {
    for(unsigned off=0xe4;off<=0xfc;off+=4)v.put32(off,0);
    if(on){v.put32(0xe4,1);v.put32(0xf0,4);v.put32(0xfc,2);}
}
void fragmentBoss(FieldEffects& effects,BattleRandom& random,BattlePlayerModel& model) {
    auto& crop=*model.disintegration;
    auto& position=model.placement.current;
    const float width=model.box[0];
    const int piece=std::max(4,int((width/20.0f)*0.25f));
    const float left=crop.offsetX+(position[0]-width*0.5f);
    const float top=position[1]-crop.height*0.5f;
    for(int x=0;float(x)<width;x+=piece) {
        const int id=effects.particlePool.allocate();
        if(id<0)continue;
        auto& fragment=effects.particles[id];fragment.disappearance=true;fragment.bossFragment=true;
        auto p=fragment.image.view();
        p.put8(0,1);p.put16(0x18,0x101);p.put32(0x1c,1);p.put32(0x20,20);
        p.put64(0x1a8,unsigned(model.textures.front())+1U);
        particleReal(p,0x1b0,float(piece));particleReal(p,0x1b4,4.0f);
        particleReal(p,0x1b8,float(x));particleReal(p,0x1bc,crop.top);
        particleReal(p,0x1c0,float(piece));particleReal(p,0x1c4,4.0f);
        particleReal(p,0x24,float(int(left)+x));particleReal(p,0x3c,float(int(top)));particleReal(p,0x54,0);
        particleReal(p,0x28,float(-100-random.rand(200))/100.0f);
        particleReal(p,0x40,float(-100-random.rand(300))/100.0f);
        particleReal(p,0x30,0.01f);particleReal(p,0x48,0.01f);
        particleReal(p,0x6c,1);particleReal(p,0x84,1);particleReal(p,0x9c,1);
        particleReal(p,0x70,-0.02f);particleReal(p,0x88,-0.02f);
        for(unsigned c=0;c<4;++c)particleReal(p,0xfc+24*c,1);
        particleReal(p,0x148,-0.04f);
        ++effects.particlesCreated;
    }
    position[1]+=2.0f;
    crop.top+=4.0f;
    crop.height=float(std::max(0,int(crop.height-4.0f)));
}
}
void execBattleBossDeath(BattleState& b,unsigned slot,BattlePlayerModel& model,FieldEffects& effects,
    PaletteControllers& palettes,BattleRandom& random,const BattleBossDeathServices& services) {
    auto a=b.actor(slot);auto v=b.view();
    const auto depth=a.i32(0x608);
    if(depth<0 || depth>24)throw Unsupported("Boss death action is outside its original stack");
    const auto rec=0x508U+32U*unsigned(depth);
    const auto step=a.u32(rec+8);
    if(step>4)return;
    if(step==0) {
        const int effect=call(services.playEffect,"boss death effect owner",slot);
        v.put64(0x48,effect<0?0:std::uint64_t(effect)+1);
        a.put32(rec+8,1);
        return;
    }
    const bool sliced=!a.u8(0x628)&&!model.textures.empty();
    if(step==1) {
        const auto effect=v.u64(0x48);
        if(effect&&call(services.effectBeforeDisintegration,"boss death effect clock",int(effect-1)))return;
        for(float size:model.box)if(!std::isfinite(size)||size<0||size>32767)
            throw Unsupported("Boss death needs the original model dimensions");
        if(sliced) {
            if(!model.singleImage || model.textures.front()<19 || model.textures.front()>=35)
                throw Unsupported("Boss disintegration needs its original static texture");
            validateBattleParticles(effects);
        }
        const int duration=int(model.box[1]);
        for(int texture:model.textures)if(texture>=0)palettes.setEventFade(texture,0xff000080U,192,duration,false,0);
        call(services.reserveSecondarySE,"boss disintegration sound",14);
        model.disintegration=BattlePlayerModel::Disintegration{0,model.box[1],0};
        bossShake(v,true);
        a.put32(rec+12,std::uint32_t(duration));a.put32(rec+8,2);
        return;
    }
    const int counter=a.i32(rec+12);
    if(step==2) {
        auto& crop=model.disintegration.value();
        if(!(counter&3)&&sliced)fragmentBoss(effects,random,model);
        const int offset=random.rand(8);
        crop.offsetX=float(counter&1?-offset:offset);
        if(counter<1)a.put32(rec+8,3);
        a.put32(rec+12,std::uint32_t(counter<1?9:counter-1));
        return;
    }
    a.put32(rec+12,std::uint32_t(counter)-1);
    if(counter>1)return;
    if(step==3) {
        bossShake(v,false);
        call(services.reserveSecondarySE,"boss disintegration end sound",0);
        a.put32(rec+12,60);a.put32(rec+8,4);
        return;
    }
    if(sliced) {
        model.placement.current[1]-=model.box[0]*0.5f;
        model.disintegration.reset();
    }
    resetBattleAction(b,slot);
    if(a.i32(0x14)!=1)return;
    a.put32(0xb4,a.u32(0xb4)|0x80U);
    if(a.u8(0x628))call(services.setAnimation,"dead animation",slot,9);
    else model.visible=false;
}
}
