#include "battle_appearance.h"
#include "battle_enemy.h"
#include <algorithm>
#include <cmath>

namespace seraph {
namespace {
EffectObjectView& object(BattleImageView a,FieldEffects& effects) {
    const auto handle=a.u64(0x648);
    if(!handle || handle>effects.objects.size()
       || std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(handle-1))==effects.objectPool.used.end())
        throw Unsupported("AppearBtlCharacter requires the original scene-owned object");
    return effects.objects[std::size_t(handle-1)];
}
int integer(float f) {
    if(!std::isfinite(f) || double(f)<INT32_MIN || double(f)>INT32_MAX)
        throw Unsupported("AppearBtlCharacter position exceeds original signed conversion");
    return int(f);
}
void select(BattlePlayerModel& m,int sequence) {
    m.clock.sequence=sequence;m.clock.phase=0;
    m.calls.push_back("MtxAnmCtrl.SetAnimeID("+std::to_string(sequence)+")");
}
void display(BattleImageView a,BattlePlayerModel& m,PaletteControllers& palettes,bool* legacyCurseStop) {
    if(!a.u8(0)) return;
    if(!a.u8(0x62a)) setBattleStatusPalette(m,a,palettes,legacyCurseStop);
    if(a.i32(0x14)!=0 && !a.u8(0x628)) return;
    const auto s=a.u32(0xb4),state=a.u32(0xb8);int status=-1;
    if(!(s&128) && !(state&1)) {
        if(s&0x1000) status=4;else if(s&0x800) status=2;else if(s&0x200) status=10;
        else if(s&8) status=1;else if(s&0x4000) status=6;else if(s&4) status=0;
        else if(s&2) status=9;else if(s&1) status=8;else if(state&0x20000000) status=7;
        else if(s&0x100) status=5;else if(s&0x400) status=3;
    }
    if(status>=0 && !a.u8(0x62b)) {a.put32(0x838,status);a.put8(0x834,1);}
    else if(status<0) a.put8(0x834,0);
    a.put8(0x505,1);m.calls.push_back("SetChrStatusDisp");
}
}
void popBattleAppearanceStack(BattleState& b,BattleImageView a) {
    const auto depth=a.i32(0x608);const auto offset=std::int64_t(0x508)+std::int64_t(depth)*32;
    if(offset<0 || offset+32>std::int64_t(a.size()))
        throw Unsupported("AppearBtlCharacter action-stack depth outside original actor image");
    for(unsigned i=0;i<32;++i) a.put8(std::size_t(offset)+i,0);
    a.put32(0x608,std::uint32_t(depth)-1);
    if(depth<1) {
        a.put8(0x504,0);
        if(a.u8(0x506)) {a.put8(0x506,0);b.view().put32(0x6ce8,b.view().u32(0x6ce8)-1);}
    }
}
void hideBattleStatusDisplay(BattleImageView a) {
    if(a.u64(0x188)) throw Unsupported("SetChrStatusNoDisp requires the owned wait-effect release");
    a.put8(0x834,0);a.put8(0x505,0);
}
void setBattleWaitAnimation(BattleState& b,BattleImageView a,BattlePlayerModel& m,PaletteControllers& palettes,bool* legacyCurseStop,
    const std::function<void(bool)>& waitEffect) {
    const auto s=a.u32(0xb4),state=a.u32(0xb8);int sequence=(state&0x20000)?((s&0x30)?0:10):a.i32(0x638);
    if(a.u8(0x629)) return;
    if(!a.u64(0x648)) throw Unsupported("SetChrWaitAnim requires the original object owner");
    const bool reverse=a.i8(0xbd)<0 || (a.i32(0x14)==1 && (s&0x400));
    m.placement.flip=(m.placement.flip&~1U)|unsigned(reverse);m.placement.reverse=reverse;a.put8(0x83c,reverse);
    bool effect=true,specialWait=false;
    if(!a.u8(0x504)) {
        a.put8(0x62b,0);
        if(s&128) {effect=false;sequence=9;}
        else if((s&0x594f) || (state&0x20000001)) sequence=3;
        else if((state&0x13900000) || (a.u8(0xc1)&1)) {effect=false;sequence=1;}
        if(a.i32(0x14)==0 && !(state&0x20002) && !(s&0x1ec0) && !reverse && (b.view().u8(0x7dec)&1)) {
            effect=false;specialWait=true;sequence=13;a.put8(0x62b,1);m.placement.flip|=1;
        }
    }
    const bool invisible=!specialWait && (state&2);
    if(invisible && a.u64(0x188)) {
        if(!waitEffect)throw Unsupported("SetChrWaitAnim requires the owned invisible wait-effect release");
        waitEffect(false);
    }
    if(invisible) effect=false;
    m.placement.invisible=invisible;
    select(m,sequence); // SetAnimeID never changes rate/Exec or validates the sequence.
    if(a.u8(0xc3)&1) {
        if(a.u64(0x188)&&waitEffect)waitEffect(false);
        hideBattleStatusDisplay(a);return;
    }
    if(a.u8(0x504)) return;
    display(a,m,palettes,legacyCurseStop);
    if(effect && !a.u64(0x188) && a.i32(0x190)>0) {
        if(!waitEffect)throw Unsupported("SetChrWaitAnim requires actor-bound EffectPlay");
        waitEffect(true);
    }
}
void placeBattleParty(BattleState& b,BattleImageView a,int edition,BattlePlayerModel& m,FieldEffects& effects) {
    auto& o=object(a,effects);const auto side=a.i32(0x14),slot=a.i32(4);
    if(side!=1 && (edition==0 || edition==1)) {
        const auto base=edition==1?(a.i32(0xa0)?460U:440U):(a.i32(0xa0)?412U:400U);
        a.put32(0x63c,base+std::uint32_t(slot)*unsigned(edition==1?8:12));
    }
    const auto px=a.i32(0x63c),py=a.i32(0x640);auto& p=m.placement;
    p.home={float(px),float(py),0};const auto sf=b.view().u32(0x7de8),s=a.u32(0xb4);
    if(!(s&0xc0) && !(sf&128) && !(sf&7)) {
        p.current={float(std::int32_t(std::uint32_t(px)+272)),float(py),0};
        if(side==0) {
            if(s&0x400) {a.put32(0xbc,a.u32(0xbc)|0x8000);p.home[0]=float(std::int32_t(std::uint32_t(slot)*12+376));}
            else a.put32(0xbc,a.u32(0xbc)&~0x8000U);
        }
        const auto x=integer(p.home[0]),y=integer(p.home[1]);
        const int delta=integer(p.current[0]-float(x));
        if((delta || integer(p.current[1])!=y) && !(a.u8(0xb9)&4)) {
            p.from=p.current;p.to={float(x),float(y),0};p.moving=true;p.elapsed=0;p.duration=12;p.interpolation=0;
            if(side==0 || a.u8(0x628)) p.flip=std::uint32_t(delta)>>31;
            m.calls.push_back("MtxObjCtrl.SetMove(12,0)");select(m,13);
        }
    } else {
        p.current=p.home;if(!(s&0xc0) && !(sf&128) && (sf&6)) p.flip=1;
    }
    o.x=p.current[0];o.y=p.current[1];
}
void placeBattleEnemy(BattleState& b,BattleImageView a,BattlePlayerModel& m,FieldEffects& effects) {
    auto& o=object(a,effects);auto& p=m.placement;p.home={float(a.i32(0x63c)),float(a.i32(0x640)),0};p.current=p.home;
    if(!(a.u32(0xb4)&0xc0) && !(a.u8(0xba)&1) && !a.u8(0x628) && (b.view().u32(0x7de8)&1)) p.flip=1;
    o.x=p.current[0];o.y=p.current[1];
}
void appearBattleCharacters(BattleAppearanceWork& work,BattleState& b,unsigned slots,int edition,
    std::array<BattlePlayerModel,13>& models,FieldEffects& effects,PaletteControllers& palettes,
    const BattleAppearanceTimedStatus& timedStatus) {
    if(work.completed) return;
    if(slots>5) throw Unsupported("AppearBtlCharacter party exceeds original five slots");
    while(work.party<slots) {
        auto a=b.actor(work.party);auto& m=models[work.party];
        if(!a.u8(0)) {++work.party;continue;}
        if(work.partyPhase==0) {
            if(b.view().u32(0x7de8)&4) a.put32(0xa0,~a.u32(0xa0)&1);
            popBattleAppearanceStack(b,a);a.put32(0x638,0);work.partyPhase=1;
        }
        if(work.partyPhase==1) {
            if(!a.u8(0x629)) object(a,effects);
            setBattleWaitAnimation(b,a,m,palettes);work.partyPhase=2;
        }
        if(work.partyPhase==2) {hideBattleStatusDisplay(a);m.calls.push_back("SetChrStatusNoDisp");work.partyPhase=3;}
        if(work.partyPhase==3) {placeBattleParty(b,a,edition,m,effects);work.partyPhase=0;++work.party;}
    }
    while(work.enemy<13) {
        auto a=b.actor(work.enemy);
        if(a.u8(0)) {
            // Validate object ownership before popping, so an unbound native
            // owner cannot cause repeated stack mutation on a retained retry.
            object(a,effects);popBattleAppearanceStack(b,a);placeBattleEnemy(b,a,models[work.enemy],effects);
        }
        ++work.enemy;
    }
    while(work.status<13) {
        auto a=b.actor(work.status);
        if(a.u8(0)) {
            for(;work.statusBit<18;++work.statusBit) if((a.u32(0x9c)>>work.statusBit)&1) {
                if(!work.statusBit)setBattleMagicFloatStatus(a);
                else if(!timedStatus || !timedStatus(work.status,work.statusBit,10))
                    throw Unsupported(std::string(battleAppearanceStatusLegacyPrefix)+std::to_string(work.statusBit)+",10) for actor "+std::to_string(work.status));
            }
            setBattleStatusPalette(models[work.status],a,palettes);
        }
        work.statusBit=0;++work.status;
    }
    auto v=b.view();v.put32(0x7df8,std::max(v.i32(0x7df8),5));v.put32(0x7df4,v.u32(0x7df4)|6);work.completed=true;
}
}
