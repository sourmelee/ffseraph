#include "battle_enemy_transform.h"
namespace seraph {
namespace {
unsigned record(ConstBattleImageView a){const auto p=std::int64_t(0x508)+std::int64_t(a.i32(0x608))*32;if(p<0||p+32>std::int64_t(a.size()))throw Unsupported("Enemy transformation action record outside actor");return unsigned(p);}
void startEnemyTransform(BattleState& b,const BattlePersistentState& game,unsigned slot,int image,int variant,bool animate,
    const BattleActionServices& actions,const BattleEnemyTransformServices& services) {
    if(!services.model)throw Unsupported("Enemy transformation requires original alternate model ownership");
    auto a=b.actor(slot);
    services.model(slot,image,variant);
    if(a.i32(0x608)<1)setBattleStartAction(b,game,slot,21,actions);else setBattlePlayAction(b,game,slot,21,actions);
    a.put32(record(a)+8,animate?0:100);
    a.put32(0xbc,a.u32(0xbc)&~0x4000U);
}
}
void setBattleEnemyTransformStatus(BattleState& b,const BattlePersistentState& game,unsigned slot,bool animate,const BattleActionServices& actions,const BattleEnemyTransformServices& services){
    auto a=b.actor(slot);if(!a.u8(0)||a.i32(0x14)!=1||!(a.u32(0xbc)&0x4000U))return;
    if(!services.model)throw Unsupported("Enemy transformation requires original alternate model ownership");
    int image,palette=0;
    if(a.u32(0xb8)&0x10000U)image=66;
    else if(a.u32(0xb4)&0x20U)image=82;
    else if(a.u32(0xb4)&0x10U)image=83;
    else{const auto it=game.monsters.find(a.i32(0x10));if(it==game.monsters.end())throw Unsupported("Enemy transformation requires its original monster definition");const auto m=it->second.view();image=m.i16(0x46);palette=m.i8(0x48);}
    startEnemyTransform(b,game,slot,image,palette,animate,actions,services);
}
bool setBattleScriptEnemyModel(BattleState& b,const BattlePersistentState& game,int selected,int image,int variant,bool animate,
    const BattleActionServices& actions,const BattleEnemyTransformServices& services) {
    if(std::uint32_t(selected)>=BattleState::actorCount)return false;
    const auto slot=unsigned(selected);
    auto a=b.actor(slot);
    if(a.i32(0x14)!=1)return false;
    a.put32(0xbc,a.u32(0xbc)|0x4000U);
    if(a.u8(0))startEnemyTransform(b,game,slot,image,variant,animate,actions,services);
    return true;
}
void execBattleEnemyTransform(BattleState& b,unsigned slot,const BattleActionServices& actions,const BattleEnemyTransformServices& services){
    auto a=b.actor(slot);const unsigned r=record(a);const int step=a.i32(r+8),bank=a.i32(0x830);
    if(bank<0||bank>1)throw Unsupported("Enemy transformation controller outside original two banks");
    if(step==100){
        if(!services.disposeTexture||!services.copyController||!actions.waitAnimation||!actions.restoreStatusPalette)throw Unsupported("Enemy transformation requires original controller/texture completion owners");
        services.disposeTexture(bank+a.i32(4)*2+9);a.put32(0x830,1-bank);services.copyController(slot,1-bank);
        actions.waitAnimation(slot);actions.restoreStatusPalette(slot);resetBattleAction(b,slot);return;
    }
    if(step!=0&&step!=1)return;
    if(!services.copyController||(step==0&&!actions.reserveSecondarySE))throw Unsupported("Enemy transformation requires original animation/sound owners");
    if(step==0){a.put64(r+20,3);a.put64(r+12,0x200000002ULL);actions.reserveSecondarySE(a.i32(0xa4)?95:45);a.put32(r+8,a.u32(r+8)+1);}
    const int old=a.i32(r+16);a.put32(r+16,a.u32(r+16)-1);if(old<1){
        const int index=(a.i32(r+24)+bank)%2;if(index<0)throw Unsupported("Enemy transformation selects invalid original controller");services.copyController(slot,unsigned(index));
        const int count=a.i32(r+20);a.put32(r+20,a.u32(r+20)-1);a.put32(r+24,a.u32(r+24)+1);int delay;
        if(count<1){const int oldDelay=a.i32(r+12);a.put32(r+20,3);delay=int(a.u32(r+12)-1);a.put32(r+12,std::uint32_t(delay));if(oldDelay<1){a.put32(r+8,100);return;}}
        else delay=a.i32(r+12);a.put32(r+16,std::uint32_t(delay));
    }
}
}
