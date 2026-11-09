#include "battle_end.h"
#include "battle_appearance.h"
#include "battle_message.h"
#include "battle_startup.h"
#include <algorithm>
#include <limits>

namespace seraph {
namespace {
void startBattleExitFade(BattleImageView v,int frames) {
    if(v.u32(0x7dec)&0x800U) return;
    v.put32(0xbc,frames);v.put32(0xc0,frames);
    v.put32(0xb4,0);v.put32(0xb8,255);
    v.put32(0xac,255);v.put32(0xb0,255);
    v.put32(0xa8,(v.u32(0xa8)&~15U)|3U);
    v.put32(0x7df4,v.u32(0x7df4)|0x20U);
}
}
void stepBattleScheduleDefeat(BattleState& b,const std::function<std::string(int)>& systemMessage) {
    auto v=b.view();
    if(v.i32(0x6dfc)!=4) throw Unsupported("BattleScaduleLose requires phase4");
    switch(v.i32(0x6e00)) {
    case 0:
        if(!systemMessage) throw Unsupported("BattleScaduleLose requires the defeat message");
        startBattleTopMessage(b,systemMessage(0xfd),-1);
        v.put8(0x38,1);v.put32(0x3c,0x01100020);v.put32(0x40,10);
        v.put32(0x7df4,v.u32(0x7df4)|1U);
        v.put32(0x6e00,1);
        break;
    case 1:
        startBattleExitFade(v,30);
        v.put32(0x6e00,2);
        break;
    case 2:
        if(!(v.u8(0x7dd4)&2U)) v.put32(0x8bb0,1);
        v.put32(0x6dec,4);
        break;
    }
}
void stepBattleScheduleEscape(BattleState& b,unsigned count,std::array<BattlePlayerModel,13>& models,
    FieldEffects& effects,const BattleScheduleEscapeServices& services) {
    auto v=b.view();
    if(v.i32(0x6dfc)!=5) throw Unsupported("BattleScaduleEscape requires phase5");
    switch(v.i32(0x6e00)) {
    case 0: {
        if(count>5) throw Unsupported("BattleScaduleEscape party exceeds the original five player slots");
        const bool playSound=(v.u8(0x7de8)&0x40U)==0;
        if(!services.endMenu) throw Unsupported("BattleScaduleEscape requires EndBattleMenu");
        if(playSound && !services.reserveSE) throw Unsupported("BattleScaduleEscape requires ReserveSE");
        // Preflight every eligible actor before changing flags or starting any run.
        std::array<int,5> objects;objects.fill(-1);
        for(unsigned i=0;i<count;++i) {
            const auto actor=b.actor(i);
            if(!actor.u8(0) || (actor.u32(0xb4)&0xc0U)) continue;
            const auto handle=actor.u64(0x648);
            if(!handle || handle>effects.objects.size() ||
                std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(handle-1))==effects.objectPool.used.end())
                throw Unsupported("BattleScaduleEscape requires the live party object owner");
            if(actor.u64(0x188)&&!services.hideStatus) throw Unsupported("SetChrStatusNoDisp requires the owned wait-effect release");
            objects[i]=int(handle-1);
        }
        v.put8(0x7c4c,0);v.put32(0x7dec,v.u32(0x7dec)|0x400U);
        services.endMenu();
        for(unsigned i=0;i<count;++i) {
            if(objects[i]<0) continue;
            auto actor=b.actor(i);
            if(services.hideStatus)services.hideStatus(i);else hideBattleStatusDisplay(actor);
            moveBattleActorForEscape(models[i],actor,effects.objects[std::size_t(objects[i])]);
        }
        v.put32(0x7df4,v.u32(0x7df4)|4U);
        if(playSound) services.reserveSE(0xb);
        v.put32(0x6e00,v.u32(0x6e00)+1U);
        break;
    }
    case 1:startBattleExitFade(v,15);v.put32(0x6e00,2);break;
    case 2:v.put8(0x7c6c,0);v.put32(0x6dec,4);break;
    }
}
void stepBattleScheduleEnd(BattleState& b) {
    auto v=b.view();
    if(v.i32(0x6dfc)!=6) throw Unsupported("BattleScaduleEnd requires phase6");
    // Source72223. Do not replace full screen/wait behavior with the isolated
    // end_phase test driver, whose deliberately narrower guards are not source.
    if(v.i32(0x6e00)==1) v.put32(0x6dec,4);
    else if(v.i32(0x6e00)==0) {
        startBattleExitFade(v,15);
        v.put32(0x6e00,1);
    }
}
void writeBackBattleParty(BattleState& b,BattlePersistentState& game,unsigned count) {
    if(count>5) throw Unsupported("EndBattle party exceeds the original five player slots");
    std::vector<CleanupMember> input(count);
    std::vector<int> members(count,-1);
    // Validate every native member binding before the first persistent write.
    for(unsigned i=0;i<count;++i) {
        const auto a=b.actor(i);if(!a.u8(0)) continue;
        const auto handle=a.u64(8);
        if(!handle || handle>std::uint64_t(std::numeric_limits<int>::max())+1 ||
            !game.members.count(int(handle-1)))
            throw Unsupported("EndBattle requires the actual persistent member owner");
        members[i]=int(handle-1);const auto m=game.members.at(members[i]).view();
        input[i]={true,{a.i32(0x28),a.i32(0x2c),a.i32(0x30),a.i32(0x34),a.i32(0x38)},a.u32(0xb4),
            {m.i32(0x118),m.i32(0x11c),m.i32(0x1f0),m.i32(0x1f4),m.u32(0x120),m.u8(0xb0),
             m.i32(0x174),m.i32(0x178),m.i32(0x17c),m.i32(0x180)}};
    }
    const auto output=writeBackParty(input,b.view().u32(0x7dec));
    for(unsigned i=0;i<count;++i) if(input[i].active) {
        const auto& result=output[i];auto m=game.members.at(members[i]).view();
        m.put32(0x118,std::uint32_t(result.persistent.hp));m.put32(0x11c,std::uint32_t(result.persistent.mp));
        b.actor(i).put32(0xb4,result.battleStatus);
        m.put8(0xb0,result.persistent.rawB0);m.put32(0x120,result.persistent.status);
    }
}
void releaseBattleActorAnimation(BattleImageView a,unsigned controller) {
    if(controller>1) throw Unsupported("EndBattle animation controller outside original pair");
    const unsigned base=0x650+controller*0xf0;
    // MtxAnmCtrl::Release36665. Retain rect, flag18 and other untouched words.
    for(const auto off:{0x28,0x48,0x50,0x58,0xa0,0xa8,0xc0,0xb8,0xd0,0xc8,0xe0,0xd8,0xe8}) a.put64(base+off,0);
    a.put32(base+0x30,0);a.put32(base+0x1a,0x101);a.put16(base+0x1e,1);a.put8(base+0x20,1);
    a.put64(base+0x70,0x3f800000);a.put64(base+0x68,0x3f8000003f800000ULL);a.put8(base+0x34,0);
    a.put64(base+0x60,0xffffffff00000000ULL);a.put64(base+0x78,0x3f8000003f800000ULL);
    a.put64(base+0x80,0x3f800000);a.put64(base+0x88,0xffffffff00000000ULL);
    a.put64(base+0xad,0);a.put64(base+0x90,0x3f800000bf800000ULL);a.put32(base+0x98,0);
}
void endBattle(BattleEndWork& work,BattleState& b,BattlePersistentState& game,unsigned count,
    const BattleEndServices& services) {
    if(work.completed) return;
    auto v=b.view();const auto done=[&](const char* name) {++work.stage;if(services.record) services.record(name);};
    if(work.stage==0) {v.put32(0x7de8,0);done("EndBattle.clearStartFlags");}
    if(work.stage==1) {
        if(!services.endBottomMessage) throw Unsupported("EndBattle requires bottom-message ownership");
        services.endBottomMessage();done("EndBattle.EndBottomMessage");
    }
    if(work.stage==2) {writeBackBattleParty(b,game,count);done("EndBattle.writeBackParty");}
    if(work.stage==3) {
        while(work.nextActor<13) {
            auto a=b.actor(work.nextActor);
            if(a.u8(0)) while(work.nextController<2) {
                if(!services.releaseAnimation) throw Unsupported("EndBattle requires embedded animation release");
                services.releaseAnimation(work.nextActor,work.nextController);
                releaseBattleActorAnimation(a,work.nextController++);
            }
            ++work.nextActor;work.nextController=0;
        }
        done("EndBattle.releaseActorAnimations");
    }
    if(work.stage==4) {
        if(!services.disposeImages) throw Unsupported("EndBattle requires texture/palette disposal12..511");
        services.disposeImages();done("EndBattle.disposeImages12..511");
    }
    if(work.stage==5) {
        v.put64(0x6de8,0);const auto flags=v.u32(0x7dd4);
        if((flags&8U) && (v.u32(0x7dec)&0x200U) && (flags&2U)) v.put32(0x8bb0,3);
        done("EndBattle.resetSceneAndReturnMode");
    }
    if(work.stage==6) {
        if(!(v.u32(0x7dd4)&4U) && !(v.u32(0x7de8)&0x100U)) {
            if(!services.reserveBgm) throw Unsupported("EndBattle requires ReserveBGM");
            services.reserveBgm(0,false);
        }
        done("EndBattle.reserveBGM");
    }
    if(work.stage==7) {
        if(!services.releaseMemoryList5) throw Unsupported("EndBattle requires allocation-category5 release");
        services.releaseMemoryList5();done("EndBattle.releaseMemoryList5");
    }
    if(work.stage==8) {
        if(!services.modeChange) throw Unsupported("EndBattle requires original mode request");
        services.modeChange(v.i32(0x8bb0));done("EndBattle.ModeChange");
    }
    if(work.stage!=9) throw Unsupported("EndBattle continuation outside original lifecycle");
    work.completed=true;
}
}
