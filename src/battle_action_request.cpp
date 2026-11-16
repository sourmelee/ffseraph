#include "battle_action_request.h"
namespace seraph {
namespace {
unsigned frame(const BattleState& b) {
    const auto top=b.view().i32(0x81c0);
    if(top<0 || top>=32) throw Unsupported("BSC request requires its live frame owner");
    return 0x81cc+unsigned(top)*0x2c;
}
void clearResolved(BattleImageView v) {
    // Original unaligned stores clear count, padding and all thirteen pointers.
    v.put32(0x7e9c,0);for(unsigned p=0x7ea0;p<=0x7f00;p+=8) v.put64(p,0);
}
bool equipped(const BattlePersistentState& game,ConstBattleImageView a) {
    if(!a.u8(0) || a.i32(0x14)!=0) return false;
    const auto it=game.members.find(a.i32(0x10));
    if(it==game.members.end()) throw Unsupported("CheckEquipFlag requires actual persistent member");
    for(unsigned k=0;k<5;++k) {
        const auto id=it->second.view().i16(0x4e +2*k);if(id<1) continue;
        const auto item=game.items.find(id);
        if(item==game.items.end()) throw Unsupported("CheckEquipFlag requires actual equipped item");
        if(item->second.view().u16(0x26)&0x4000U) return true;
    }
    return false;
}
}
bool setBattleRandomTarget(BattleState& b,BattlePersistentState& game,unsigned partySlots,int side,unsigned mask,std::optional<unsigned> exclude){
    if(partySlots>5)throw Unsupported("SetRandomTarget party partition exceeds five slots");
    auto v=b.view();clearResolved(v);int weight=0;std::optional<unsigned> winner;
    for(unsigned k=side?5:0;k<(side?13:partySlots);++k){const auto a=b.actor(k);
        if(!a.u8(0)||(a.u32(0xb8)&0x20400U)||(!(mask&2U)&&(a.u32(0xb4)&0x40U))||
            (!(mask&4U)&&(a.u32(0xb4)&0x80U))||(a.i32(0x14)==1&&(a.u32(0xb4)&0x80U))||
            (a.i32(0x14)==0&&(a.u32(0xb8)&0x800U)))continue;
        if(mask&8U){if(exclude){if(*exclude>=13)throw Unsupported("SetRandomTarget exclusion requires its actor owner");if(b.actor(*exclude).i32(4)==a.i32(4))continue;}
            else if(v.u64(0x7e90)){const auto selected=battleActorSlot(v.u64(0x7e90));if(!selected||*selected<0||*selected>=13)throw Unsupported("SetRandomTarget exclusion requires its actor owner");if(b.actor(unsigned(*selected)).i32(4)==a.i32(4))continue;}}
        bool duplicate=false;for(unsigned j=0;j<v.u32(0x7e9c);++j){const auto k2=battleActorSlot(v.u64(0x7ea0+8*j));if(!k2||*k2<0||*k2>=13)throw Unsupported("SetRandomTarget list requires its actor owner");if(b.actor(unsigned(*k2)).i32(4)==a.i32(4)){duplicate=true;break;}}
        if(duplicate)continue;const auto n=v.u32(0x7e9c);v.put64(0x7ea0+8*n,battleActorHandle(int(k)));v.put32(0x7e9c,n+1);
        if((a.u32(0xb8)&0x2000000U)&&!(a.u32(0xb4)&0x1ec0U)&&!(a.u32(0xb8)&0xc02U)){winner=k;break;}
        weight+=a.i32(0xa0)==0?3:2;
    }
    const auto count=v.u32(0x7e9c);
    if(!winner&&count){for(unsigned j=0;j<count;++j){const auto k=unsigned(*battleActorSlot(v.u64(0x7ea0+8*j)));if(equipped(game,b.actor(k))&&game.random.rand(100)<50){winner=k;break;}}
        if(!winner){int roll=game.random.rand(weight);for(unsigned j=0;j<count;++j){const auto k=unsigned(*battleActorSlot(v.u64(0x7ea0+8*j)));roll-=b.actor(k).i32(0xa0)==0?3:2;if(roll<1){winner=k;break;}}}}
    if(winner){clearResolved(v);v.put64(0x7ea0,battleActorHandle(int(*winner)));v.put32(0x7e9c,1);return true;}return false;
}
void setBattleFallenTargetBuffer(BattleState& b,unsigned partySlots,bool enemies,unsigned mask) {
    if(partySlots>5)throw Unsupported("SetAtkTargetBuf party partition exceeds five slots");
    auto v=b.view();
    for(unsigned p=0x7f80;p<=0x7fe0;p+=8)v.put64(p,0);
    clearResolved(v);v.put32(0x7f04,0);v.put32(0x7f08,0);
    for(unsigned p=0x7f10;p<=0x7f68;p+=8)v.put64(p,0);
    v.put64(0x7f6c,0);v.put64(0x7f74,0);v.put32(0x7e98,mask);
    unsigned count=0;
    for(unsigned slot=enemies?5:0;slot<(enemies?13:partySlots);++slot) {
        const auto a=b.actor(slot);
        if(!a.u8(0)||!(a.u32(0xb4)&0x80U)||(a.u32(0xb8)&0x20400U)||
           (!(mask&2U)&&(a.u32(0xb4)&0x40U))||(a.i32(0x14)==0&&(a.u32(0xb8)&0x800U)))continue;
        bool duplicate=false;
        for(unsigned i=0;i<count;++i){
            const auto other=unsigned(*battleActorSlot(v.u64(0x7f10+8*i)));
            if(a.i32(4)==b.actor(other).i32(4)){duplicate=true;break;}
        }
        if(duplicate)continue;
        v.put64(0x7f10+8*count++,battleActorHandle(int(slot)));
    }
    v.put32(0x7f08,count);
}
void setBattleActionTargetBuffer(BattleState& b,BattlePersistentState& game,unsigned partySlots,unsigned mode,std::uint64_t chosen,
    const std::function<std::optional<unsigned>()>& enemyFallback,bool retainEnemyFallback,bool retainTargetModes) {
    auto v=b.view();
    if((mode!=0&&mode!=1&&mode!=2&&mode!=4&&mode!=5&&mode!=6&&mode!=9)||(retainTargetModes&&mode!=2&&mode!=4&&mode!=9))throw Unsupported("Native SetAtkTargetBuf mode "+std::to_string(mode)+" is not integrated");
    if(mode==0){
        const auto slot=battleActorSlot(chosen);
        if(chosen&&(!slot||*slot<0||*slot>=13))throw Unsupported("Chosen party target requires its actor owner");
        if(slot&&b.actor(unsigned(*slot)).i32(0x14)==0){
            setBattleActionTargetBuffer(b,game,partySlots,9,chosen);
            if(v.u32(0x7f08))return;
        }
        setBattleActionTargetBuffer(b,game,partySlots,2);return;
    }
    if(mode==1||mode==5){
        if(partySlots>5)throw Unsupported("SetAtkTargetBuf party partition exceeds five slots");
        for(unsigned p=0x7f80;p<=0x7fe0;p+=8)v.put64(p,0);
        clearResolved(v);v.put32(0x7f04,0);v.put32(0x7f08,0);
        for(unsigned p=0x7f10;p<=0x7f68;p+=8)v.put64(p,0);
        v.put64(0x7f6c,0);v.put64(0x7f74,0);v.put32(0x7e98,0);
        for(unsigned k=mode==1?0:5;k<(mode==1?partySlots:13);++k){const auto a=b.actor(k);
            if(!a.u8(0)||(a.u32(0xb8)&0x20400U)||(a.u32(0xb4)&0xc0U)||(a.i32(0x14)==0&&(a.u32(0xb8)&0x800U)))continue;
            const auto n=v.u32(0x7f08);v.put64(0x7f10+8*n,battleActorHandle(int(k)));v.put32(0x7f08,n+1);
        }return;
    }
    if(mode!=2&&mode!=6) {
        const auto slot=battleActorSlot(chosen);
        if((chosen && (!slot || *slot<0 || *slot>=13)) || (!slot && mode!=9 && (mode!=4 || !enemyFallback || retainEnemyFallback))) throw Unsupported("SetAtkTargetBuf requires a chosen actor or its original fallback");
        const auto a=slot?b.actor(unsigned(*slot)):b.actor(0);
        if(mode==4 && (!enemyFallback || retainEnemyFallback) && a.i32(0x14)!=1) throw Unsupported("SetAtkTargetBuf requires original enemy fallback selection");
        for(unsigned p=0x7f80;p<=0x7fe0;p+=8) v.put64(p,0);
        clearResolved(v);v.put32(0x7f04,0);v.put32(0x7f08,0);
        for(unsigned p=0x7f10;p<=0x7f68;p+=8) v.put64(p,0);
        v.put64(0x7f6c,0);v.put64(0x7f74,0);v.put32(0x7e98,0);
        const bool eligible=slot && (mode!=4 || a.i32(0x14)==1) && a.u8(0) && !(a.u32(0xb8)&0x20400U) && !(a.u32(0xb4)&0xc0U) &&
            (a.i32(0x14)!=0 || !(a.u32(0xb8)&0x800U));
        if(!eligible && mode==4){
            if(retainEnemyFallback||!enemyFallback)throw Unsupported("SetAtkTargetBuf requires original enemy fallback selection");
            const auto replacement=enemyFallback();
            if(replacement){if(*replacement<5||*replacement>=13)throw Unsupported("Enemy fallback selected an invalid original slot");v.put32(0x7f08,1);v.put64(0x7f10,battleActorHandle(int(*replacement)));}
            return;
        }
        if(eligible) {v.put32(0x7f08,1);v.put64(0x7f10,chosen);}
        return;
    }
    if(partySlots>5) throw Unsupported("SetRandomTarget party partition exceeds five slots");
    // SetAtkTargetBuf prologue includes Cover count through the wide 7f74 store.
    for(unsigned p=0x7f80;p<=0x7fe0;p+=8) v.put64(p,0);
    clearResolved(v);v.put32(0x7f04,0);v.put32(0x7f08,0);
    for(unsigned p=0x7f10;p<=0x7f68;p+=8) v.put64(p,0);
    v.put64(0x7f6c,0);v.put64(0x7f74,0);
    int weight=0;std::optional<unsigned> winner;
    for(unsigned slot=mode==6?5:0;slot<(mode==6?13:partySlots);++slot) {
        const auto a=b.actor(slot);
        if(!a.u8(0) || (a.u32(0xb8)&0x20400U) || (a.u8(0xb4)&0xc0U) ||
            (a.i32(0x14)==0 && (a.u32(0xb8)&0x800U))) continue;
        if(a.i32(4)!=int(slot)) throw Unsupported("SetTarget requires original actor slot identity");
        const auto n=v.u32(0x7e9c);v.put64(0x7ea0+8*n,battleActorHandle(int(slot)));v.put32(0x7e9c,n+1);
        // Taunt's immediate winner bypasses equipment and RNG, including earlier candidates.
        if((a.u32(0xb8)&0x2000000U) && !(a.u32(0xb4)&0x1ec0U) && !(a.u32(0xb8)&0xc02U)) {winner=slot;break;}
        weight+=a.i32(0xa0)==0?3:2;
    }
    const auto count=v.u32(0x7e9c);
    if(!winner && count) {
        for(unsigned k=0;k<count;++k) {
            const auto slot=unsigned(*battleActorSlot(v.u64(0x7ea0+8*k)));
            if(equipped(game,b.actor(slot)) && game.random.rand(100)<50) {winner=slot;break;}
        }
        if(!winner) {
            int roll=game.random.rand(weight); // preserved even for one eligible actor
            for(unsigned k=0;k<count;++k) {
                const auto slot=unsigned(*battleActorSlot(v.u64(0x7ea0+8*k)));
                roll-=b.actor(slot).i32(0xa0)==0?3:2;
                if(roll<1) {winner=slot;break;} // original <= cumulative boundary
            }
        }
    }
    clearResolved(v);
    if(winner) {v.put32(0x7e9c,1);v.put64(0x7ea0,battleActorHandle(int(*winner)));}
    // SetAtkTargetBuf copy then clear, BSC_SetTarget copies back to resolved list.
    v.put32(0x7e98,0);v.put32(0x7f08,winner?1:0);
    if(winner) v.put64(0x7f10,v.u64(0x7ea0));
    clearResolved(v);
}
void setBattleScriptRandomPartyTarget(BattleState& b,BattlePersistentState& game,unsigned partySlots,unsigned mode) {
    const auto at=frame(b);auto v=b.view();const auto selected=v.i32(at+0x10);
    if(selected<0 || selected>12) return;
    if(mode!=2) throw Unsupported("Native BSC_SetTarget mode "+std::to_string(mode)+" is not integrated");
    setBattleActionTargetBuffer(b,game,partySlots,mode);
    const auto count=v.u32(0x7f08);v.put32(0x7e9c,count);
    for(unsigned i=0;i<count;++i) v.put64(0x7ea0+8*i,v.u64(0x7f10+8*i));
    const auto winner=count?battleActorSlot(v.u64(0x7f10)):std::nullopt;
    v.put32(at+0x24,mode);v.put32(at+0x28,winner?*winner:UINT32_MAX);
}
bool requestBattleScriptEnemyCommand(BattleState& b,const BattlePersistentState& game,int type,int id,
    const std::function<void()>& checkEnemyPosition,bool retainLegacyMagicBoundary,
    const std::function<void(unsigned)>& selectTargets,bool retainDefaultTarget) {
    auto v=b.view();const auto at=frame(b);const int selected=v.i32(at+0x10);
    if(type==3 || selected<0 || selected>12) return false;
    auto a=b.actor(unsigned(selected));
    if(a.i32(0x14)!=0 && (a.u8(0xb4)&0x80U)) return false;
    // Missing callees stop before this instruction mutates its physical owners.
    if(retainLegacyMagicBoundary && type!=0) throw Unsupported("Native BSC_SetAction requires an implemented enemy command branch");
    if(type<0 || type>2 || a.i32(0x14)==0) throw Unsupported("Native BSC_SetAction requires an implemented enemy command branch");
    const bool defaultTarget=v.i32(at+0x24)==-1;
    if(defaultTarget && (retainDefaultTarget || !selectTargets)) throw Unsupported("Native BSC_SetAction default target selection is not integrated");
    const auto command=game.commands.find(id);
    if(type==0 && command==game.commands.end()) throw Unsupported("BSC_SetAction requires actual command data");
    if(!checkEnemyPosition) throw Unsupported("BSC_SetAction requires native CheckEnemyPosition");
    const auto pass=a.i32(0x41c);if(pass<0 || pass>1) throw Unsupported("BSC_SetAction target pass outside its two owners");
    if(a.u64(0x188)) throw Unsupported("SetChrStatusNoDisp requires owned status-effect release");
    std::uint64_t handle=0;
    if(defaultTarget) {
        // BSC_SetAction (libjniproxy.so_new.c:101346): no TARGET in the frame, so the
        // record's target byte picks a BSC_SetTarget mode (item +0x1f, magic +0x44,
        // command +0x1c): 2 -> own side's whole group, 8 -> the other side's group,
        // otherwise one of the other side. The actor's pass target/mode stay as they
        // were; +0x618 takes the existing pass target.
        int kind=-1;
        if(type==2) {const auto it=game.items.find(id);if(it==game.items.end()) throw Unsupported("BSC_SetAction default target requires the original item record");kind=it->second.view().u8(0x1f);}
        else if(type==1) {const auto it=game.magic.find(id);if(it==game.magic.end()) throw Unsupported("BSC_SetAction default target requires the original magic record");kind=it->second.view().u8(0x44);}
        else kind=command->second.view().u8(0x1c);
        const bool monster=a.i32(0x14)!=0;
        selectTargets(kind==2?(monster?5U:1U):kind==8?(monster?1U:5U):(monster?0U:4U));
        handle=a.u64(0x448+8*unsigned(pass));
    } else {
        const int target=v.i32(at+0x28);if(target>=13) throw Unsupported("BSC_SetAction target slot outside actor owner");
        handle=target<0?0:battleActorHandle(target);
        a.put32(0x434+4*unsigned(pass),v.u32(at+0x24));a.put64(0x448+8*unsigned(pass),handle);
    }
    a.put64(0x618,handle);
    a.put32(0xb8,a.u32(0xb8)&0xffff1fffU);a.put32(0xc0,a.u32(0xc0)&0xfffb071fU);
    const auto mods=v.u32(0x81c8);
    for(unsigned k=0;k<3;++k) if(mods&(1U<<k)) a.put32(0xb8,a.u32(0xb8)|(0x2000U<<k));
    constexpr std::array<unsigned,9> bits={0x20,0x40,0x80,0x800,0x1000,0x2000,0x4000,0x8000,0x40000};
    for(unsigned k=0;k<bits.size();++k) if(mods&(1U<<(k+3))) a.put32(0xc0,a.u32(0xc0)|bits[k]);
    if(mods&0x1000U) a.put32(0xc0,a.u32(0xc0)&~0x800U);
    if(type==0) {
        a.put32(0x418,std::uint32_t(id));a.put32(0x468,0);v.put32(0x81c4,command->second.view().u8(0x26));
        const auto flags=command->second.view().u16(0x24);
        if(flags&0x1000U) a.put32(0xc0,a.u32(0xc0)|0x800U);
        if(flags&0x2000U) a.put32(0xc0,a.u32(0xc0)|0x1000U);
    } else {
        // With an explicit TARGET, the original stores the raw spell/item id
        // without consulting either table or the member-only castable bitmap.
        // ChrActionMagic owns the later seal/cost/item-use checks.
        a.put32(0x46c,std::uint32_t(id));a.put32(0x468,std::uint32_t(type));v.put32(0x81c4,2);
    }
    // SetStartAction(actor,0x12,false): original existing-entry / first-free scan.
    v.put32(0x7df4,v.u32(0x7df4)|8U);int index=-1;
    for(unsigned k=0;k<13;++k) if(v.i32(0x8138+4*k)==a.i32(4)) {index=int(k);break;}
    if(index<0) for(unsigned k=0;k<13;++k) if(v.i32(0x8138+4*k)==-1) {index=int(k);v.put32(0x8134,v.u32(0x8134)+1U);break;}
    if(index>=0) {
        v.put32(0x8138+4*unsigned(index),a.u32(4));a.put32(0x608,0);
        for(unsigned p=0x508;p<0x528;p+=8) a.put64(p,0);
        a.put32(0x508,0x12);v.put32(0x8130,v.u32(0x8130)+1U);a.put8(0x504,1);a.put32(0x50c,v.u32(0x8130));
        a.put8(0x834,0);a.put8(0x505,0);
    }
    checkEnemyPosition();return true;
}
}
