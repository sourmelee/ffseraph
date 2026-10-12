#include "battle_menu.h"

namespace seraph {
namespace {
template<class F,class... A> void call(const F& f,const char* name,A... args) {
    if(!f) throw Unsupported(std::string("Battle menu requires native ")+name);
    f(args...);
}
void note(const BattleMenuServices& s,const char* phase) {if(s.record) s.record(phase);}
unsigned actorSlot(std::uint64_t handle) {
    const auto slot=battleActorSlot(handle);
    if(!slot || *slot<0 || *slot>=13) throw Unsupported("Battle menu requires an actual actor owner");
    return unsigned(*slot);
}
bool able(ConstBattleImageView a,unsigned mask) {
    return !(a.u16(0xb4)&mask) && !(a.u8(0xb8)&2U) && a.i32(0x1b0)<1 && (a.u32(0xbc)&0x80000U);
}
void fill(BattleImageView v,unsigned first,unsigned last,unsigned value) {
    for(unsigned i=first;i<last;++i) v.put8(i,value);
}
void selectCommand(BattleState& b,const BattlePersistentState& game,const BattleMenuServices& s) {
    auto v=b.view();auto a=b.actor(actorSlot(v.u64(0x6e20)));const auto c=game.commands.at(v.i32(0x6e28)).view();
    const int pass=a.i32(0x478);if(pass<0 || pass>=4) throw Unsupported("StartSelectCommand pass range");
    a.put8(0x48c+pass,0);
    if(c.u16(0x24)&0x400U) {a.put32(0xc0,(a.u32(0xc0)&0x9fffffffU)|0x40000000U);startBattleMenu(b,actorSlot(v.u64(0x6e20)),s);}
    else if(c.u16(0x1e)&1U) throw Unsupported("StartSelectCommand requires StartBattleMenuSkill");
    else if(c.u8(0x1c)) call(s.startTarget,"StartSelectTarget",unsigned(c.u8(0x1c)));
    else call(s.endMenu,"EndBattleMenu",true);
}
}
bool battleAbilityUsable(const BattlePersistentState& game,ConstBattleImageView a,int id) {
    const auto found=game.commands.find(id);
    if(found==game.commands.end()) throw Unsupported("IsAbilityUse requires the original command record");
    const auto c=found->second.view();
    if(a.u32(0xb4)&std::uint32_t(std::int32_t(c.i16(0x18)))) return false;
    if((c.u16(0x24)&0x800U) && (a.u32(0xb8)&0x80000U) && a.i32(0x1fc)>=3) return false;
    if(const auto types=c.i16(0x1a)) {
        unsigned mask=0;
        for(unsigned off:{0x164U,0x168U}) if(const int id=a.i32(off);id>0) {
            const auto item=game.items.find(id);
            if(item!=game.items.end()) mask|=1U<<(item->second.view().u8(0x10)&31U);
        }
        if(!(mask&std::uint32_t(std::int32_t(types)))) return false;
    }
    return true;
}
void checkBattleMenuCommands(BattleState& b,const BattlePersistentState& game,unsigned slot,
    const std::function<void()>& updateRows) {
    auto v=b.view();const auto a=b.actor(slot);v.put32(0x6e80,0);fill(v,0x6f84,0x6fc4,0);
    for(unsigned n=0;;++n) {
        if(n>=64) throw Unsupported("CheckBattleMenuCommand list lacks its original sentinel");
        const int id=a.i32(0x2b4+4*n);if(id<0) break;
        if(id>=64) throw Unsupported("CheckBattleMenuCommand id exceeds original enable-byte owner");
        v.put32(0x6e84+4*n,id);
        if(a.u8(0x3b4+unsigned(id)) || (a.u32(0xb8)&0x20000U))
            v.put8(0x6f84+unsigned(id),battleAbilityUsable(game,a,id));
        v.put32(0x6e80,n+1);
    }
    v.put16(0x6f87,0x101);
    if(v.u8(0x6e0d) && v.u64(0x6e20) && v.i32(0x6e80)>0 && updateRows) updateRows();
}
void startBattleMenu(BattleState& b,unsigned slot,const BattleMenuServices& s) {
    auto v=b.view();auto a=b.actor(slot);
    v.put32(0x7e80,0);v.put64(0x6e10,0);v.put8(0x6e0d,1);
    v.put64(0x6e20,battleActorHandle(int(slot)));v.put32(0x6e30,4);v.put32(0x6e18,0);
    a.put32(0xbc,a.u32(0xbc)|0x80000U);fill(v,0x6fcc,0x79cc,255);fill(v,0x79cc,0x7c4c,0);
    // All twelve source doubleword stores cover precisely 474..4d3.
    fill(a,0x474,0x4d4,0);
    if(a.u32(0xb8)&0x200000U) {
        a.put32(0x638,0);a.put32(0x500,0);a.put32(0xb8,a.u32(0xb8)&~0x200000U);
        call(s.clearWaitEffect,"ClsWaitEffect",slot);
    }
    a.put32(0xb8,a.u32(0xb8)&~0x800000U);a.put32(0xc0,a.u32(0xc0)&~0x100U);
    a.put32(0xb8,a.u32(0xb8)&~0x10000000U);a.put32(0xc0,a.u32(0xc0)&~0x100000U);
    a.put32(0xb8,a.u32(0xb8)&~0x1000000U);
    if(!(a.u32(0xb8)&0x3120000U)) {a.put32(0x638,0);call(s.waitAnimation,"SetChrWaitAnim",slot);}
    call(s.reserveSE,"ReserveSE",9);call(s.initializeLists,"command list initialization");
    note(s,"BattleMain.StartBattleMenu");
}
void stepBattleCommandMenu(BattleState& b,BattlePersistentState& game,
    const std::vector<PassiveRecord>& defs,const BattleMenuServices& s) {
    auto v=b.view();if(v.u8(0x7d78) || !v.u8(0x6e0c) || v.i32(0x6dfc)!=2) return;
    if(!v.u8(0x6e0d)) {
        const int head=v.i32(0x7fe8),tail=v.i32(0x7fec);if(head==tail) return;
        if(head<0 || head>=13 || tail<0 || tail>=13) throw Unsupported("Battle menu queue index outside original owner");
        const auto handle=v.u64(0x7ff0+8*unsigned(head));
        const auto slot=handle?actorSlot(handle):0U;
        v.put64(0x7ff0+8*unsigned(head),0);v.put32(0x7fe8,(head+1)%13);note(s,"BattleMain.GetMenuQueue");
        if(handle && able(b.actor(slot),0x18c0)) startBattleMenu(b,slot,s);
        return;
    }
    v.put32(0x6e10,v.u32(0x6e10)+1U);call(s.reserveSoft,"ReserveSoft",0,int(v.i32(0x6e18)>1));
    if(v.i32(0x7c68)>0) v.put32(0x7c68,v.u32(0x7c68)-1U);
    const int old=v.i32(0x6e30);v.put32(0x6e30,v.u32(0x6e30)-1U);
    if(old>1) {note(s,"BattleMenuExec.delay");return;}
    if(!v.u64(0x6e20) || !able(b.actor(actorSlot(v.u64(0x6e20))),0x1ec0)) {
        call(s.reserveSE,"ReserveSE",1);call(s.endMenu,"EndBattleMenu",false);return;
    }
    const unsigned slot=actorSlot(v.u64(0x6e20));
    if(v.u8(0x6e35)) throw Unsupported("BattleMenuExec requires SetAutoModeCommand");
    if(v.u8(0x7c4c) || (v.i32(0x6e18)>1 && v.i32(0x6e18)<6)) {
        const int cmd=v.i32(0x6e28);if(cmd<0 || cmd>=64) throw Unsupported("BattleMenuExec selected command range");
        if(!v.u8(0x6f84+cmd)) {call(s.reserveSE,"ReserveSE",1);v.put8(0x7c4c,0);v.put32(0x6e18,1);v.put32(0x7dec,v.u32(0x7dec)&0xfff0ffffU);}
    }
    if(v.u8(0x7c4c)) {
        if(!s.selectTarget) throw Unsupported("BattleMenuExec requires SelectTargetExec");
        if(!s.selectTarget()) {
            if(!v.u8(0x7c4c) && (v.u32(0x6e18)&~1U)==2) throw Unsupported("Cancelled target requires StartBattleMenuSkill");
            return;
        }
        if(!v.u8(0x6e0d)) return;
        const auto flags=game.commands.at(v.i32(0x6e28)).view().u16(0x24);auto a=b.actor(slot);int previous=0;
        for(int i=0;i<((flags&32U)?2:1);++i) {
            previous=a.i32(0x478);if(previous<0 || previous>=4) throw Unsupported("Confirmed target exceeds actor pass work");
            const auto mode=v.u32(0x7c58);a.put32(0x490+4*previous,(mode|2U)==11?mode:v.u32(0x7c54));
            a.put64(0x4a0+8*previous,v.u64(0x7c60));a.put32(0x4c0+4*previous,v.u32(0x7c5c));a.put32(0x478,previous+1);
        }
        v.put8(0x7c4c,0);note(s,"BattleMenuExec.confirmTarget");
        if((flags&16U) && previous<1) selectCommand(b,game,s);else call(s.endMenu,"EndBattleMenu",true);
        return;
    }
    checkBattleMenuCommands(b,game,slot,s.updateRows);note(s,"BattleMenuExec.CheckBattleMenuCommand");
    if(v.i32(0x6e18)==0) {
        v.put32(0x6e30,2);v.put32(0x6e18,1);
        setBattlePlayerAbility(game,defs,b.actor(slot));note(s,"BattleMenuExec.SetBtlPlayerAbility");
        checkBattleMenuCommands(b,game,slot,s.updateRows);note(s,"BattleMenuExec.CheckBattleMenuCommand");
        call(s.prepareCommandList,"SetBtlPlayerCommand");
        v.put16(0x6e2c,0);
        if(game.configCommandMemory==1) {
            const int id=b.actor(slot).i32(0x10);
            const int last=game.members.at(id).view().i16(0x494);
            if(last>0) {
                int row=0;for(int i=0;i<v.i32(0x6e80);++i) if(v.i32(0x6e84+4*i)==last) {row=i;v.put8(0x6e2c,1);break;}
                call(s.firstCommandRow,"SetFirstSelectID",row);
            }
        }
        return;
    }
    if(v.i32(0x6e18)!=1) throw Unsupported("BattleMenuExec requires command sub-menu execution");
    if(!s.commandSelection) throw Unsupported("BattleMenuExec requires BattleMenuMain command selection");
    if(const auto row=s.commandSelection()) {
        if(*row<0 || *row>=v.i32(0x6e80)) throw Unsupported("BattleMenuMain selected row outside owned list");
        v.put32(0x6e30,2);const int id=v.i32(0x6e84+4*unsigned(*row));
        if(v.u8(0x6f84+unsigned(id))) {
            auto a=b.actor(slot);fill(a,0x474,0x4d4,0);v.put8(0x6e2d,0);v.put32(0x6e28,id);
            if(v.u8(0x6e2c) && id==game.members.at(a.i32(0x10)).view().i16(0x494)) v.put8(0x6e2d,1);
            note(s,"BattleMenuMain.selectCommand");selectCommand(b,game,s);
        }
    }
}
}
