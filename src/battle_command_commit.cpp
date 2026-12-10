#include "battle_command_commit.h"
#include "battle_action_exec.h"
#include "battle_actors.h"
#include "battle_scheduler_main.h"
#include <algorithm>
namespace seraph {
namespace {
std::int32_t wrap(std::int64_t n) {return std::int32_t(std::uint32_t(n));}
void call(const std::function<void(unsigned)>& f,const char* name,unsigned slot) {
    if(!f) throw Unsupported(std::string("SetCommand requires native ")+name);f(slot);
}
unsigned actor(std::uint64_t h) {
    const auto n=battleActorSlot(h);if(!n || *n<0 || *n>=13) throw Unsupported("EndBattleMenu actor ownership");return unsigned(*n);
}
}
void setBattleCommand(BattleState& b,BattlePersistentState& game,unsigned slot,int id,const BattleCommandCommitServices& s) {
    auto a=b.actor(slot);a.put32(0xbc,a.u32(0xbc)&~0x80000U);if(a.u8(0xb4)&0xc0U) return;
    a.put32(0x474,id);const auto c=game.commands.at(id).view();const int timer=battleMyTimer(b,a);int base=timer;
    const auto flags=c.u8(0x12);
    if(!(flags&1U)) {
        if(flags&2U) base=wrap(std::int64_t(b.view().i32(0x7de0))*16);
        else if(flags&4U) {
            const int count=a.i32(0x478);if(count>4) throw Unsupported("SetCommand spell pass count exceeds actor work");
            int total=0; base=0;
            for(int i=0;i<count;++i) {
                const auto it=game.magic.find(a.i32(0x47c+4*i));const int t=it==game.magic.end()?0:it->second.view().i16(0x1c);
                const int n=wrap(std::int64_t(timer)*t)/100;total=wrap(std::int64_t(total)+n);base=std::max(base,n);
            }
            if(count>1) base=std::max(base,(wrap(std::int64_t(total)*125)/100)/count);
        }
    }
    int charge=wrap(std::int64_t(base)*c.i16(0x10))/100;
    if(a.u8(0xb5)&6U) charge=std::max(charge,base/4);
    if(a.u8(0) && a.i32(0x14)==0) {
        if(!a.u64(8)) throw Unsupported("SetCommand requires the persistent member owner");
        const auto m=game.members.at(int(a.u64(8)-1)).view();
        const int rate=std::clamp(wrap(100LL-m.i32(0x14c)),0,100);
        charge=std::max(0,wrap(std::int64_t(rate)*charge)/100);
    }
    a.put32(0x414,charge);a.put32(0x410,0);a.put32(0x13c,c.i16(0x14));a.put32(0xbc,a.u32(0xbc)|0x100000U);
    a.put32(0xb8,a.u32(0xb8)&~0x3000000U);
    if(a.i32(0x474)!=3) a.put32(0xb8,a.u32(0xb8)&~0x100000U);
    if(!(a.u8(0xc0)&4U)) call(s.clearWaitEffect,"ClsWaitEffect",slot);
    if(a.u32(0xb8)&0x200000U) {
        a.put32(0x638,0);a.put32(0x500,0);a.put32(0xb8,a.u32(0xb8)&~0x200000U);call(s.clearWaitEffect,"ClsWaitEffect",slot);
    }
    a.put32(0xb8,a.u32(0xb8)&~0x10800000U);a.put32(0xc0,a.u32(0xc0)&~0x100100U);
    if(c.u8(0x16)) {a.put32(0x638,c.u8(0x16)-1);call(s.waitAnimation,"SetChrWaitAnim",slot);}
    if(!(a.u32(0xb4)&0x18c0U) && !(a.u32(0xb8)&2U) && a.i32(0x1b0)<1 && !(a.u32(0xbc)&0x200000U) && a.i32(0x414)<1) {
        a.put32(0xbc,a.u32(0xbc)&~0x100000U);battleAddCommandQueue(b,slot);a.put32(0xbc,a.u32(0xbc)|0x200000U);
    }
}
bool transferBattleScriptCommand(BattleState& b,BattlePersistentState& game,int selected,unsigned command,const BattleCommandCommitServices& s) {
    if(std::uint32_t(selected)>=13)return false;
    if(!game.commands.count(command))throw Unsupported("BSC command transfer needs its retail command record");
    auto a=b.actor(unsigned(selected));
    auto v=b.view();
    if(a.u8(0x504)) {
        bool pending=false;
        for(unsigned i=0;i<13;++i)pending|=v.i32(0x8138+4*i)==a.i32(4);
        if(!pending||a.i32(0x608)<0||a.i32(0x608)>=25)
            throw Unsupported("BSC command transfer needs the selected actor's action stack");
    }
    v.put8(0x7c6c,0);
    while(a.u8(0x504))resetBattleAction(b,unsigned(selected));
    setBattleCommand(b,game,unsigned(selected),int(command),s);
    a.put32(0xbc,(a.u32(0xbc)&0xffcfffffU)|0x100000U);
    return true;
}
void endBattleMenu(BattleState& b,BattlePersistentState& game,bool confirmed,const BattleCommandCommitServices& s) {
    auto v=b.view();if(!v.u8(0x6e0d) || v.i32(0x6dfc)!=2) return;
    // Cancellation also closes a menu whose actor pointer has become null.
    // Only a confirmed command dereferences that owner in the source.
    const unsigned slot=confirmed?actor(v.u64(0x6e20)):0U;auto a=b.actor(slot);
    // Replay an archived old failure before reconstructing its successful prefix.
    if(s.retainMemorandomBoundary && confirmed && game.configCommandMemory==1 && (a.u32(0xc0)&0x40000000U))
        throw Unsupported("EndBattleMenu Memorandom memory source/model discrepancy");
    v.put8(0x7c4c,0);v.put8(0x6e0d,0);v.put32(0x6e14,0);
    if(confirmed) {
        setBattleCommand(b,game,slot,v.i32(0x6e28),s);
        if(game.configCommandMemory==1) {
            if(!a.u64(8)) throw Unsupported("EndBattleMenu persistent member owner");
            auto m=game.members.at(int(a.u64(8)-1)).view();m.put16(0x494,0xffff);m.put64(0x498,0);
            for(unsigned p:{0x4a0U,0x4acU,0x4b4U}) m.put64(p,UINT64_MAX);
            if(!(a.u32(0xc0)&0x40000000U)) {
            m.put32(0x49c,a.u32(0x478));m.put16(0x494,v.u32(0x6e28));m.put32(0x498,a.u32(0x4d0));
            const int passes=a.i32(0x478);if(passes>4) throw Unsupported("EndBattleMenu memory pass count");
            for(int i=0;i<passes;++i) {
                m.put16(0x4a0+2*i,a.u32(0x47c+4*i));m.put8(0x4a8+i,a.u8(0x48c+i));
                m.put16(0x4ac+2*i,a.u32(0x490+4*i));m.put16(0x4bc+2*i,a.u32(0x4c0+4*i));
                if(a.u64(0x4a0+8*i)) m.put16(0x4b4+2*i,b.actor(actor(a.u64(0x4a0+8*i))).u32(4));
            }
            }
        }
    }
    v.put64(0x6e20,0);v.put32(0x6e28,UINT32_MAX);v.put32(0x7dec,v.u32(0x7dec)&0xfff0ffffU);
    for(unsigned i=0;i<6;++i) call(s.releaseMenuList,"JobsMenuListControl::Release",i);
}
}
