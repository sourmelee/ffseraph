#include "battle_counter.h"

namespace seraph {
namespace {
template<class F,class... A> auto call(const F& service,const char* name,A... args) {
    if(!service) throw Unsupported(std::string("CheckCounter requires native ")+name);
    return service(args...);
}
unsigned actorSlot(std::uint64_t handle) {
    const auto slot=battleActorSlot(handle);
    if(!slot || *slot<0 || *slot>=int(BattleState::actorCount))
        throw Unsupported("CheckCounter last attacker is not a real actor owner");
    return unsigned(*slot);
}
const MemberStatusImage& member(const BattlePersistentState& game,ConstBattleImageView a) {
    const auto handle=a.u64(8);
    if(!handle || handle>std::uint64_t(INT32_MAX)+1U)
        throw Unsupported("CheckCounter requires the party actor's persistent member owner");
    const auto found=game.members.find(int(handle-1));
    if(found==game.members.end())
        throw Unsupported("CheckCounter persistent member handle is not bound");
    return found->second;
}
}

bool checkBattleCounter(BattleState& b,BattlePersistentState& game,const BattleCounterServices& services) {
    auto v=b.view();v.put32(0x7df0,v.u32(0x7df0)&0xfffffffeU);
    for(unsigned slot=0;slot<13;++slot) {
        auto a=b.actor(slot);
        if(a.u8(0) && (a.u32(0xbc)&0x1000000U)) {
            a.put32(0xa8,100);a.put32(0xbc,a.u32(0xbc)&0xfeffffffU);
        }
    }
    for(unsigned slot=0;slot<13;++slot) {
        auto a=b.actor(slot);
        if(a.u8(0) && (a.u32(0xbc)&0x800000U)) {
            a.put32(0xbc,a.u32(0xbc)&0xff7fffffU);
            if(!(v.u32(0x7df0)&1U)) {
                const auto status=a.u32(0xb4),state=a.u32(0xb8);
                const bool canReact=!(status&0x1cc0U) &&
                    !(!(state&0x10000U) && (status&0x200U)) && (state&0x10002U)!=2U;
                if(canReact && a.u64(0x4f0) && a.i32(0x14)!=b.actor(actorSlot(a.u64(0x4f0))).i32(0x14)) {
                    if(call(services.startScript,"StartBattleScript",0U,slot,1,a.i32(0x18))) {
                        a.put32(0xbc,a.u32(0xbc)|0x1000000U);
                        v.put32(0x7df0,v.u32(0x7df0)|0x201U);
                        if(call(services.executeScript,"BattleScriptExec")) return true;
                    } else if(a.i32(0x14)==0 && (a.u8(0x1a4)&1U)) {
                        const auto& m=member(game,a);const auto chance=m.view().i32(0x13c);
                        // The original rolls before re-reading its last attacker
                        // and excluding KO/Stone. Do not prefilter the RNG draw.
                        if(chance>0 && game.random.rand(100)<chance && a.u64(0x4f0)) {
                            const auto target=b.actor(actorSlot(a.u64(0x4f0)));
                            if(!(target.u8(0xb4)&0xc0U)) {
                                a.put64(0x448,a.u64(0x4f0));v.put32(0x7df0,v.u32(0x7df0)|0x201U);
                                a.put32(0x434,target.i32(0x14)==1?4:0);
                                a.put64(0x418,1);a.put32(0x420,1);a.put32(0xbc,a.u32(0xbc)|0x1000000U);
                                a.put32(0x468,0);a.put32(0xa8,50);
                                call(services.startAction,"SetStartAction",slot,10,false);
                                call(services.counterMessage,"GetSystemMessage/Counter message",0x13a);
                                v.put64(0x7d70,UINT64_MAX);return true;
                            }
                        }
                    }
                }
            }
        }
        // No presence guard: an absent slot is still visited and cleaned.
        a.put32(0x1a4,0);
    }
    // The original repeats this present-only cleanup after a completed scan.
    for(unsigned slot=0;slot<13;++slot) if(b.actor(slot).u8(0)) b.actor(slot).put32(0x1a4,0);
    v.put32(0x7df0,v.u32(0x7df0)&0xfffffdfeU);return false;
}
}
