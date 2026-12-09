#include "battle_main_tail.h"
#include "battle_disappearance.h"
#include <algorithm>

namespace seraph {
void battleStatusDisplay(BattleState& b,std::array<BattlePlayerModel,13>& models,const FieldEffects& effects) {
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);if(!a.u8(0)) continue;
        const auto handle=a.u64(0x648);
        if(!handle || handle>effects.objects.size() ||
            std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(handle-1))==effects.objectPool.used.end())
            throw Unsupported("StatusDispExec requires an attached field battle object");
        if(!(a.u32(0xb4)&0xc0) && !(a.u32(0xb8)&0x400) &&
            (a.u32(0xb4)&0x2000) && a.u8(0x505) && a.i32(0x14)!=1)
            throw Unsupported("StatusDispExec float status requires original oscillation execution");
    }
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);if(!a.u8(0)) continue;
        auto& model=models[slot];model.statusOffsetY=0;model.displayFlags&=~3U;
        if(!(a.u32(0xb4)&0xc0) && !(a.u32(0xb8)&0x400) && a.i32(0x14)==0 && (a.u32(0xb8)&4))
            model.displayFlags|=a.u32(0x1dc);
        // Enemy float branch explicitly assigns zero, without the player sine work.
    }
}
void finishBattleMainTail(BattleMainWork& work,BattleState& b,FieldEffects& effects,
    std::array<BattlePlayerModel,13>& models,BattleInitWork& player,BattleEnemyWork& enemies,
    PaletteControllers& palettes,BattleRandom& random,const std::function<void(const char*)>& record,const std::function<void()>& animations,const std::function<void()>& runEffects,
    const std::function<void(int)>& directEffect) {
    const auto done=[&](const char* name){++work.tailStage;if(record) record(name);};
    if(work.tailStage==0) {battleStatusDisplay(b,models,effects);done("BattleMain.StatusDispExec");}
    if(work.tailStage==1) {
        // BattleMain runs SetBtlBgEffect's slots 0 and 1 itself (BC+0x28, +0x30), in that order.
        for(const unsigned at:{0x28U,0x30U}) if(const auto handle=b.view().u64(at)) {
            if(!directEffect) throw Unsupported(at==0x28?"BattleMain direct effect+28 Exec requires its controller owner":"BattleMain direct effect+30 Exec requires its controller owner");
            if(handle>effects.controllers.size()) throw Unsupported("BattleMain direct effect has no controller");
            directEffect(int(handle-1));
        }
        done("BattleMain.directEffects");
    }
    if(work.tailStage==2) {
        if(animations) animations();
        else if(!effects.animationPool.used.empty()) throw Unsupported("BattleMain AnmManager::Exec requires standalone animation ownership");
        done("BattleMain.AnmManager.Exec");
    }
    if(work.tailStage==3) {
        execBattleObjects(b,effects,models,player,enemies,work.objectOrder);done("BattleMain.ObjManager.Exec");
    }
    // The two original local event-result initializations precede EfcManager.
    // With no allocated controller the traversal cannot produce blend/sound output.
    if(work.tailStage==4) done("BattleMain.EfcEvent.Initialize");
    if(work.tailStage==5) done("BattleMain.EfcEvent.Initialize");
    if(work.tailStage==6) {
        if(runEffects) runEffects();
        else if(!effects.controllerPool.used.empty()) throw Unsupported("BattleMain EfcManager::Exec requires live effect controller execution");
        done("BattleMain.EfcManager.Exec");
    }
    if(work.tailStage==7) {
        execBattleParticles(effects);
        done("BattleMain.ParticleManager.Exec");
    }
    if(work.tailStage==8) {battleShakeExec(b,0x100,random);done("BattleMain.actorShake");}
    if(work.tailStage==9) {
        for(unsigned slot=0;slot<13;++slot) {
            const auto a=b.actor(slot);if(!a.u8(0)) continue;
            auto& offset=models[slot].placement.offset;
            const bool shake=a.u8(0x83d) && (b.view().u32(0x100)&1);
            offset={shake?float(b.view().i32(0x104)):0,shake?float(b.view().i32(0x108)):0,0};
        }
        done("BattleMain.objectShakeOffsets");
    }
    if(work.tailStage==10) {battleBackgroundExec(b,random);done("BattleMain.BtlBgExec");}
    if(work.tailStage==11) {battleScreenEffectExec(b,0x7c);done("BattleMain.ScreenEffectC");}
    if(work.tailStage==12) {battleScreenEffectExec(b,0xa8);done("BattleMain.ScreenEffectB");}
    if(work.tailStage==13) {palettes.exec();done("BattleMain.PaletteExec");}
    if(work.tailStage!=14) throw Unsupported("BattleMain tail has an invalid continuation stage");
    b.view().put32(0,b.view().u32(0)+1U);++work.completedFrames;
    work.tailStage=0;if(record) record("BattleMain.complete");
}
}
