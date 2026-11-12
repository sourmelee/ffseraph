#include "battle_action_request.h"
#include "battle_tables.h"
#include "battle_script_runtime.h"
#include <iostream>
using namespace seraph;
namespace {
void require(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
template<class F> void boundary(F f) {try {f();}catch(const Unsupported&) {return;}throw std::runtime_error("Missing explicit boundary");}
BattleState state() {
    BattleState b;auto v=b.view();v.put32(0x81c0,0);v.put32(0x81dc,5);v.put32(0x81f0,UINT32_MAX);v.put32(0x81f4,UINT32_MAX);
    for(unsigned k=0;k<13;++k) {b.actor(k).put32(4,k);v.put32(0x8138+4*k,UINT32_MAX);}
    for(unsigned k:{0U,5U}) {auto a=b.actor(k);a.put8(0,1);a.put32(0x14,k?1:0);a.put32(0x10,k?48:0);a.put32(0x30,k?43:71);a.put32(0x2c,k?43:71);}
    return b;
}
BattlePersistentState persistent() {BattlePersistentState p;p.members.emplace(0,MemberStatusImage{});p.random.inject({3,99});return p;}
void target() {
    auto b=state();auto p=persistent();b.view().put32(0x7f78,99);b.view().put64(0x7fe0,6);
    setBattleScriptRandomPartyTarget(b,p,5,2);
    require(p.random.used()==1 && b.view().u32(0x7e9c)==1 && b.view().u64(0x7ea0)==1 && b.view().u32(0x7f08)==1 &&
        b.view().u64(0x7f10)==1 && b.view().u32(0x81f0)==2 && b.view().i32(0x81f4)==0,"Single Sol target must draw once and bind both lists/frame");
    require(!b.view().u32(0x7f78) && !b.view().u64(0x7fe0),"Prior cover/alternate owner survived target rebuild");
    for(unsigned status:{0x40U,0x80U}) {b=state();p=persistent();b.actor(0).put32(0xb4,status);setBattleScriptRandomPartyTarget(b,p,5,2);
        require(!p.random.used() && !b.view().u32(0x7e9c) && b.view().i32(0x81f4)==-1,"Empty target list consumed RNG or fabricated target");}
    b=state();p=persistent();b.actor(0).put32(0xb8,0x2000000);setBattleScriptRandomPartyTarget(b,p,5,2);
    require(!p.random.used() && b.view().u64(0x7ea0)==1,"Taunt must select before RNG");
    b=state();p=persistent();p.items.emplace(1,BattleItemImage{});p.items.at(1).view().put16(0x26,0x4000);p.members.at(0).view().put16(0x4e,1);
    setBattleScriptRandomPartyTarget(b,p,5,2);require(p.random.used()==1,"Equipment preference must consume its separate draw and skip weighted draw on success");
    b=state();p=persistent();const auto before=b.words;boundary([&]{setBattleScriptRandomPartyTarget(b,p,5,4);});require(before==b.words,"Unsupported target mode mutated owners");
}
void actionRebuild() {
    auto b=state();auto p=persistent();setBattleScriptRandomPartyTarget(b,p,5,2);
    const auto savedMode=b.view().u32(0x81f0),savedTarget=b.view().u32(0x81f4);
    setBattleActionTargetBuffer(b,p,5,2);
    require(p.random.used()==2 && b.view().u32(0x7f08)==1 && b.view().u64(0x7f10)==1 && !b.view().u32(0x7e9c),
        "Actual swing must rebuild random target and clear resolved list with its own draw");
    require(b.view().u32(0x81f0)==savedMode && b.view().u32(0x81f4)==savedTarget,
        "Action target rebuild mutated suspended script operands");
    setBattleActionTargetBuffer(b,p,5,4,6);
    require(p.random.used()==2 && b.view().u64(0x7f10)==6 && !b.view().u32(0x7e9c),
        "Explicit selected monster must preserve RNG and remain in attack list only");
}
void weights() {
    auto b=state();auto p=persistent();p.members.emplace(1,MemberStatusImage{});b.actor(1).put8(0,1);b.actor(1).put32(0x10,1);b.actor(1).put32(0xa0,1);
    for(unsigned roll:{2U,3U,4U}) {auto x=b;p.random.inject({roll});setBattleScriptRandomPartyTarget(x,p,5,2);
        require(x.view().i32(0x81f4)==(roll<=3?0:1),"Original <= weighted boundary/front3/back2 differs");}
    b.actor(0).put32(0xb8,0x800);p.random.inject({0});setBattleScriptRandomPartyTarget(b,p,5,2);require(b.view().i32(0x81f4)==1,"Off-field party must be excluded");
}
void command(const std::filesystem::path& root) {
    const auto boot=Bytes::load(root/"boot_data.dat");auto p=persistent();loadBattleTables(p,boot);
    const auto masks=commandCategoryMasks(boot);require(p.commands.size()==masks.size(),"Actual command table count mismatch");
    for(unsigned id=0;id<masks.size();++id) require(p.commands.at(int(id)).view().u32(0x20)==masks[id],"Existing category decoder disagrees with full command owner");
    require(p.commands.at(1).view().u8(0x26)==1,"Retail Attack's original play action differs");
    Bytes body;body.data.resize(25);for(unsigned k=0;k<25;++k) body.data[k]=std::uint8_t(k+1);
    const auto image=decodeBattleCommand(body);const auto c=image.view();require(c.u16(0x10)==0x102 && c.u32(0x20)==0x0e0f1011 && c.u16(0x24)==0x1213 && c.u8(0x26)==20 && c.u16(0x28)==0x1516 && c.u8(0x2c)==25,"Command endian/body offsets differ");
    auto bad=boot;bad.data.resize(30);const auto old=p.commands;bool refused=false;try {loadBattleTables(p,bad);}catch(const std::runtime_error&) {refused=true;}
    require(refused && p.commands.size()==old.size() && p.commands.at(1).words==old.at(1).words,"Invalid table partially replaced persistent commands");
    std::cout<<"RETAIL_COMMANDS count="<<p.commands.size()<<" Attack1 play="<<unsigned(p.commands.at(1).view().u8(0x26))<<" flags="<<p.commands.at(1).view().u16(0x24)<<" source LoadCommandAbility; no expected vectors changed\n";
}
void request() {
    auto b=state();auto p=persistent();p.commands.emplace(1,BattleCommandImage{});p.commands.at(1).view().put8(0x26,1);p.commands.at(1).view().put16(0x24,0x3000);
    setBattleScriptRandomPartyTarget(b,p,5,2);b.view().put32(0x8130,1);b.actor(5).put32(0x608,5);b.actor(5).put8(0x505,1);b.actor(5).put8(0x834,9);b.view().put32(0x81c8,0x1049);
    unsigned calls=0;require(requestBattleScriptEnemyCommand(b,p,0,1,[&]{++calls;require(b.actor(5).i32(0x508)==0x12,"Position call preceded action start");}),"Actual enemy command did not yield");
    const auto a=b.actor(5);require(calls==1 && a.u64(0x618)==1 && a.u64(0x448)==1 && a.i32(0x434)==2 && a.i32(0x418)==1 && a.i32(0x468)==0 &&
        b.view().u32(0x81c4)==1 && b.view().u32(0x8134)==1 && b.view().i32(0x8138)==5 && b.view().u32(0x8130)==2 && a.u32(0x50c)==2 &&
        a.i32(0x608)==0 && a.u8(0x504)==1 && !a.u8(0x505) && !a.u8(0x834) && b.view().u32(0x7df4)==8,"Original request/sequence/status ownership differs");
    require((a.u32(0xb8)&0x2000U) && (a.u32(0xc0)&0x1820U)==0x1820U,"Attack modifier and command flag ordering differs");
    requestBattleScriptEnemyCommand(b,p,0,1,[]{});require(b.view().u32(0x8134)==1 && b.view().u32(0x8130)==3,"Existing pending entry was duplicated");
    b=state();b.view().put32(0x81f0,2);for(unsigned k=0;k<13;++k) b.view().put32(0x8138+4*k,99);
    requestBattleScriptEnemyCommand(b,p,0,1,[]{});require(b.view().u32(0x7df4)==8 && !b.actor(5).u8(0x504),"Full pending list must set wait but not start action");
}
void unsupportedOwners() {
    auto b=state();auto p=persistent();b.view().put32(0x81f0,2);const auto before=b.words;
    boundary([&]{requestBattleScriptEnemyCommand(b,p,0,1,[]{});});require(b.words==before,"Missing command fabricated gameplay");
    p.commands.emplace(1,BattleCommandImage{});b.actor(5).put64(0x188,1);const auto effect=b.words;
    boundary([&]{requestBattleScriptEnemyCommand(b,p,0,1,[]{});});require(b.words==effect,"Unowned status effect was abandoned");
    b.actor(5).put32(0xb4,0x80);require(!requestBattleScriptEnemyCommand(b,p,0,1,[]{}),"KO enemy must reject request");
}
void defaultTarget() {
    // BSC_SetAction (libjniproxy.so_new.c:101346) with no TARGET: target byte -> BSC_SetTarget
    // mode, pass target/mode untouched, +0x618 from the existing pass target.
    for(auto [kind,mode]:std::vector<std::pair<unsigned,unsigned>>{{0,0},{2,5},{8,1},{3,0}}) {
        auto b=state();auto p=persistent();p.commands.emplace(1,BattleCommandImage{});auto c=p.commands.at(1).view();c.put8(0x26,1);c.put8(0x1c,kind);
        auto a=b.actor(5);a.put64(0x448,battleActorHandle(0));a.put32(0x434,7);std::vector<unsigned> modes;
        require(requestBattleScriptEnemyCommand(b,p,0,1,[]{},false,[&](unsigned m){modes.push_back(m);}),"Default-target request did not yield");
        require(modes==std::vector<unsigned>{mode},"Target byte -> BSC_SetTarget mode differs");
        require(a.u64(0x618)==battleActorHandle(0) && a.i32(0x434)==7 && a.u64(0x448)==battleActorHandle(0) && a.i32(0x418)==1,"Default target must keep the pass owners");
    }
    auto b=state();auto p=persistent();p.commands.emplace(1,BattleCommandImage{});auto before=b.words;
    boundary([&]{requestBattleScriptEnemyCommand(b,p,0,1,[]{});});require(b.words==before,"Default target without BSC_SetTarget mutated");
    boundary([&]{requestBattleScriptEnemyCommand(b,p,0,1,[]{},false,[](unsigned){},true);});require(b.words==before,"Archived default target stop not kept");
    p.magic.emplace(9,BattleMagicImage{});p.magic.at(9).view().put8(0x44,2);std::vector<unsigned> modes;
    require(requestBattleScriptEnemyCommand(b,p,1,9,[]{},false,[&](unsigned m){modes.push_back(m);}) && modes==std::vector<unsigned>{5} && b.actor(5).i32(0x46c)==9,"Magic default target");
    b=state();boundary([&]{requestBattleScriptEnemyCommand(b,p,2,4,[]{},false,[](unsigned){});});
}
void retailScript(const std::filesystem::path& root) {
    auto b=state();auto p=persistent();loadBattleTables(p,Bytes::load(root/"boot_data.dat"));b.view().put32(0x81c0,UINT32_MAX);
    BattleScriptBuffer script;script.references=1;script.bytes=Bytes::load(root/"bsc.dat");BattleScriptRuntimeWork work;
    require(startNativeBattleScript(b,script,0,5,4,48),"Actual enemy turn start failed");
    require(execNativeBattleScript(work,b,script,p,5,{},[]{}),"Original ACTION must yield");
    require(work.instructions==3 && work.trace.size()==3 && work.trace[0].pc==6795 && work.trace[1].pc==6821 && work.trace[2].pc==6823 &&
        work.cursor==6827 && !work.active && !work.completedFrames && b.view().u32(0x81e0)==6827 && b.view().u32(0x81e4)==0x64 && p.random.used()==1,
        "Real IF/TARGET/ACTION protocol skipped, popped, consumed extra RNG or lost saved PC");
    std::cout<<"RETAIL_REQUEST bank0/script48 PC6795 IF false; TARGET02 at6821 ->Sol0 draw1; ACTION64000001 at6823 ->pending5/action18; yield savedPC6827; no damage\n";
}
}
int main(int argc,char** argv) {try {require(argc==2,"Retail root required");target();weights();actionRebuild();command(argv[1]);request();unsupportedOwners();defaultTarget();retailScript(argv[1]);
    std::cout<<"Battle target/action request:8 grouped source-derived contracts passed; separate from ARM vector totals\n";return 0;
}catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
