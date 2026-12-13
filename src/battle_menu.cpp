#include "battle_menu.h"
#include "battle_scheduler_main.h"
#include "battle_spells.h"
#include <algorithm>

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
    else if(c.u16(0x1e)&1U) call(s.startSkill,"StartBattleMenuSkill",true,false);
    else if(c.u8(0x1c)) call(s.startTarget,"StartSelectTarget",unsigned(c.u8(0x1c)));
    else call(s.endMenu,"EndBattleMenu",true);
}
}
bool battleItemSelectable(const BattlePersistentState& game,int command,int item,bool strict) {
    const auto found=game.items.find(item);if(item<1 || found==game.items.end())return false;
    const auto c=game.commands.at(command).view(),it=found->second.view();
    const auto mode=c.u16(0x1e),use=it.u16(0x20);const auto type=it.u8(0x10);
    return ((mode&0x100U) && (use&4U) && !(strict && type>=1 && type<=23)) ||
        ((mode&0x400U) && (use&0x40U)) || ((mode&0x800U) && (use&0x80U)) || ((mode&0x1000U) && (use&0x100U));
}
std::vector<int> battleItemCommandList(const BattlePersistentState& game,int command,
    const std::array<std::int32_t,640>& slots,const std::function<int(int)>& count) {
    const auto c=game.commands.at(command).view();
    if(c.u32(0x20)!=1)throw Unsupported("Battle spell/category lists are not integrated");
    if(!count)throw Unsupported("Battle item list requires the live inventory");
    std::vector<int> out;
    for(int item:slots) {
        if(item<=0 || count(item)<1)continue;
        if(battleItemSelectable(game,command,item,true))out.push_back(item);
    }
    return out;
}
void checkBattleItemMenu(BattleState& b,const BattleMenuServices& s) {
    auto v=b.view();if(v.i32(0x6e18)!=3)throw Unsupported("Battle skill/equipment list enable rules are not integrated");
    const int n=v.i32(0x6fc8);if(n<0 || n>640)throw Unsupported("Battle item list exceeds its original owner");
    if(!s.itemCount)throw Unsupported("Battle item list requires the live inventory");
    for(int i=0;i<n;++i){const int id=v.i32(0x6fcc+4*i);v.put8(0x79cc+i,id>0 && s.itemCount(id)>0);}
    if(s.updateItemRows)s.updateItemRows();
}
void startBattleItemMenu(BattleState& b,const BattlePersistentState& game,const BattleMenuServices& s,bool build,bool keep) {
    auto v=b.view();const auto c=game.commands.at(v.i32(0x6e28)).view();
    if((build && !(c.u32(0x20)&1U)) || (!build && v.i32(0x6e18)!=3))throw Unsupported("Battle spell/category lists are not integrated");
    auto a=b.actor(actorSlot(v.u64(0x6e20)));const int depth=a.i32(0x478);
    if(depth<0 || depth>=4)throw Unsupported("Battle item menu pass exceeds its widget owner");
    const int cols=(c.u16(0x1e)&4U)?3:2;v.put32(0x6fc4,cols);
    if(build) {
        fill(v,0x6fc8,0x79cc,255);fill(v,0x79cc,0x7c4c,0);
        v.put32(0x6e14,std::int32_t(c.i16(0x1e)));
        if(!s.makeItemList)throw Unsupported("Battle item menu requires MakeListToCommand");
        const auto raw=s.makeItemList();if(raw.size()>640)throw Unsupported("Battle command scratch list exceeds its original owner");
        int n=0;
        for(unsigned i=0;i<raw.size();) {
            if(i+unsigned(cols)<raw.size() && i%cols==0 && !raw[i] && !raw[i+1] && !raw[i+2]){i+=cols;continue;}
            v.put32(0x6fcc+4*n++,raw[i++]);
        }
        const int size=std::max(cols,n);const int padded=((size%cols)+(size/cols))*cols;
        if(padded>640)throw Unsupported("Rounded battle item list exceeds its original owner");
        v.put32(0x6fc8,padded);
    }
    v.put32(0x6e18,3);
    if(build)call(s.prepareItemList,"item list widgets",(v.u32(0x6e14)&2U)!=0);
    checkBattleItemMenu(b,s);
    if(build && v.u8(0x6e2d) && !keep) {
        const auto m=game.members.at(a.i32(0x10)).view();
        if(m.u8(0x4a8+depth)) {
            if(!s.startEquipment)throw Unsupported("Remembered battle item requires equipment-change ownership");
            const int remembered=m.i16(0x4a0+2*depth);s.startEquipment(m.i16(0x4e)==remembered?0:int(m.i16(0x50)==remembered));
        } else call(s.firstItemRow,"remembered item cursor",int(m.i16(0x4a0+2*depth)));
    }
}
bool selectBattleItem(BattleState& b,const BattlePersistentState& game,const BattleMenuServices& s,int id,bool keep) {
    auto v=b.view();const int command=v.i32(0x6e28);
    if(!battleItemSelectable(game,command,id))return false;
    const auto c=game.commands.at(command).view(),it=game.items.at(id).view();
    auto a=b.actor(actorSlot(v.u64(0x6e20)));const int depth=a.i32(0x478);
    if(depth<0 || depth>=4)throw Unsupported("Selected item exceeds actor pass owner");
    int kind=2;unsigned target=it.u8(0x1f);
    if(c.u16(0x24)&0x100U){kind=3;target=game.magic.at(it.u16(0x22)).view().u8(0x44);}
    else if(c.u16(0x24)&0x200U){kind=4;target=game.magic.at(it.u16(0x24)).view().u8(0x44);}
    a.put32(0x4d0,kind);a.put32(0x47c+4*depth,id);
    if(c.u8(0x24)&8U)target=c.u8(0x1c);
    else if(!target){if(!keep){call(s.endMenu,"EndBattleMenu",true);return true;}target=5;}
    call(s.startTarget,"StartSelectTarget",target);return true;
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
bool switchBattleMenuActor(BattleState& b,const BattleMenuServices& s) {
    // BattleMenuExec key path (libjniproxy.so_new.c:66482, KeyTrigger 0x82; FFOracle
    // ffd/battle/menu.py battle_menu_exec/_pass_menu_on). The move buttons and swipe in
    // BattleMenuMain (:81822, :82049) run the same tail.
    auto v=b.view();if(!v.u8(0x6e34) || v.i32(0x6e18)<1) return false;
    int head=v.i32(0x7fe8);const int tail=v.i32(0x7fec);if(head==tail) return false;
    if(head<0 || head>=13 || tail<0 || tail>=13) throw Unsupported("Battle menu queue index outside original owner");
    const unsigned current=actorSlot(v.u64(0x6e20));
    call(s.reserveSE,"ReserveSE",1);call(s.endMenu,"EndBattleMenu",false);
    head=v.i32(0x7fe8);
    if(head!=v.i32(0x7fec)) {
        const auto h=v.u64(0x7ff0+8*unsigned(head));
        v.put64(0x7ff0+8*unsigned(head),0);v.put32(0x7fe8,(head+1)%13);
        if(h && able(b.actor(actorSlot(h)),0x18c0)) startBattleMenu(b,actorSlot(h),s);
    }
    auto a=b.actor(current);
    if(a.u32(0xb8)&0x2000000U) {a.put32(0x638,1);call(s.waitAnimation,"SetChrWaitAnim",current);}
    battleAddMenuQueue(b,current);note(s,"BattleMenuMain.switchActor");return true;
}
void setBattleAutoModeCommand(BattleState& b,BattlePersistentState& game,unsigned slot,const BattleMenuServices& s) {
    if(!b.autoOn())return;
    auto a=b.actor(slot);
    if(!a.u64(8))throw Unsupported("Auto-battle requires the persistent member owner");
    const auto m=game.members.at(int(a.u64(8)-1)).view();
    const int remembered=m.i16(0x494),passes=m.i32(0x49c);
    if(passes>4)throw Unsupported("Auto-battle command memory exceeds the original four passes");
    bool restore=false;
    if(remembered>=0){
        const int count=a.i32(0x2b0);
        for(int i=0;i<count;++i)if(a.i32(0x2b4+4*i)==remembered){
            restore=battleAbilityUsable(game,a,remembered);break;
        }
    }
    if(restore){
        const auto command=game.commands.at(remembered).view();
        if(command.u8(0x1e)&1U)for(int i=0;i<passes&&restore;++i){
            const int id=m.i16(0x4a0+2*i);
            if(command.u8(0x20)&1U){
                restore=(!game.items.count(id)||battleItemSelectable(game,remembered,id))&&
                    (m.u8(0x4a8+i)?(m.i16(0x4e)==id||m.i16(0x50)==id):(s.itemCount&&s.itemCount(id)>0));
            }else{
                const auto spell=game.magic.find(id);
                if(id<1||spell==game.magic.end()||
                    (!(a.u32(0xc0)&0x40000000U)&&!(m.u8(0x2b4+id/8)&(1U<<(id&7))))){
                    restore=false;continue;
                }
                const auto data=spell->second.view();const auto cost=data.u8(0x18);
                restore=battleMagicSealedOK(a,data)&&(cost==0||((cost==1||cost==2)&&battleMagicCost(game,a,data)<=a.i32(0x38)));
            }
        }
    }
    const auto targets=[&](int mode,unsigned flags){
        if(mode==9)return std::vector<int>{int(slot)};
        if(!s.autoTargets)throw Unsupported("Auto-battle requires its original target list");
        return s.autoTargets(mode,flags);
    };
    if(restore){
        for(int i=0;i<passes;++i){
            a.put32(0x47c+4*i,m.i16(0x4a0+2*i));a.put8(0x48c+i,m.u8(0x4a8+i));
            const int mode=m.i16(0x4ac+2*i);a.put32(0x490+4*i,mode);a.put32(0x4c0+4*i,m.i16(0x4bc+2*i));
            const auto ids=targets(mode,5);
            const int target=m.u16(0x4b4+2*i);
            if(target<13&&std::find(ids.begin(),ids.end(),target)!=ids.end())
                a.put64(0x4a0+8*i,battleActorHandle(target));
            // Retail restores a missing target into pass zero even on later passes.
            else a.put64(0x4a0,battleActorHandle(ids.empty()?-1:ids.front()));
        }
        a.put32(0x478,passes);a.put32(0x4d0,m.i32(0x498));
        call(s.commitAutoCommand,"SetCommand",slot,remembered);return;
    }
    int command=3,mode=9,target=int(slot);
    for(unsigned i=0;i<64;++i){
        const int id=a.i32(0x2b4+4*i);if(id<0)break;
        const auto data=game.commands.at(id).view();
        if(data.u8(0x26)!=1)continue;
        const bool all=data.u8(0x1c)&8U;
        mode=all?5:4;command=1;
        const auto ids=targets(mode,all?8:4);if(!ids.empty())target=ids.front();
        break;
    }
    a.put32(0x4d0,0);a.put32(0x478,1);a.put32(0x490,mode);a.put64(0x4a0,battleActorHandle(target));
    call(s.commitAutoCommand,"SetCommand",slot,command);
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
    if(v.u8(0x6e35)){
        call(s.endMenu,"EndBattleMenu",false);
        setBattlePlayerAbility(game,defs,b.actor(slot));
        setBattleAutoModeCommand(b,game,slot,s);note(s,"BattleMenuExec.SetAutoModeCommand");return;
    }
    if(s.actorSwitch && v.u8(0x6e34) && v.i32(0x6e18)>0 && s.actorSwitch() && switchBattleMenuActor(b,s)) return;
    if(v.u8(0x7c4c) || (v.i32(0x6e18)>1 && v.i32(0x6e18)<6)) {
        const int cmd=v.i32(0x6e28);if(cmd<0 || cmd>=64) throw Unsupported("BattleMenuExec selected command range");
        if(!v.u8(0x6f84+cmd)) {call(s.reserveSE,"ReserveSE",1);v.put8(0x7c4c,0);v.put32(0x6e18,1);v.put32(0x7dec,v.u32(0x7dec)&0xfff0ffffU);}
    }
    if(v.u8(0x7c4c)) {
        if(!s.selectTarget) throw Unsupported("BattleMenuExec requires SelectTargetExec");
        if(!s.selectTarget()) {
            if(!v.u8(0x7c4c) && (v.u32(0x6e18)&~1U)==2) call(s.startSkill,"StartBattleMenuSkill",false,false);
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
    if(v.i32(0x6e18)==4 || v.i32(0x6e18)==5) {
        if(!s.stepEquipment)throw Unsupported("BattleMenuExec requires command sub-menu execution");
        s.stepEquipment();return;
    }
    if(v.i32(0x6e18)==2 && s.checkSpells) {
        if(!s.itemCancel||!s.itemSelection)throw Unsupported("Spell menu requires its input owner");
        if(s.itemCancel()){call(s.reserveSE,"ReserveSE",1);v.put32(0x6e18,1);b.actor(slot).put32(0x4d0,0);checkBattleMenuCommands(b,game,slot,s.updateRows);v.put32(0x7dec,v.u32(0x7dec)&0xfff0ffffU);return;}
        s.checkSpells();
        if(const auto row=s.itemSelection()) {
            v.put32(0x6e30,2);
            if(*row<0||*row>=v.i32(0x6fc8))throw Unsupported("Spell selection exceeds its list");
            if(v.u8(0x79cc+*row)){
                auto a=b.actor(slot);const int pass=a.i32(0x478),id=v.i32(0x6fcc+4*(*row));if(pass<0||pass>=4)throw Unsupported("Spell pass range");
                a.put32(0x47c+4*pass,id);a.put32(0x4d0,1);const auto c=game.commands.at(v.i32(0x6e28)).view();
                call(s.startTarget,"StartSelectTarget",unsigned((c.u16(0x24)&8U)?c.u8(0x1c):game.magic.at(id).view().u8(0x44)));
            }
        }
        return;
    }
    if(v.i32(0x6e18)==3) {
        if(!s.itemCancel || !s.itemSelection)throw Unsupported("Battle item menu requires its input owner");
        if(s.itemCancel()) {
            call(s.reserveSE,"ReserveSE",1);v.put32(0x6e18,1);b.actor(slot).put32(0x4d0,0);
            checkBattleMenuCommands(b,game,slot,s.updateRows);v.put32(0x7dec,v.u32(0x7dec)&0xfff0ffffU);return;
        }
        checkBattleItemMenu(b,s);
        if(const auto row=s.itemSelection()) {
            const int cols=v.i32(0x6fc4),index=*row-((v.u32(0x6e14)&2U)?cols:0);
            if(index<0) {
                if(!s.startEquipment)throw Unsupported("Battle item Equip header requires equipment-change ownership");
                s.startEquipment(game.members.at(b.actor(slot).i32(0x10)).view().u8(0x33)!=0);return;
            }
            if(index>=v.i32(0x6fc8))throw Unsupported("Battle item selection exceeds its list");
            if(v.u8(0x79cc+index))selectBattleItem(b,game,s,v.i32(0x6fcc+4*index));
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
