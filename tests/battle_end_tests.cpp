#include "battle_end.h"
#include "battle_main.h"
#include "battle_message.h"
#include "battle_screen.h"
#include "battle_models.h"
#include "battle_scheduler_start.h"
#include <iostream>

using namespace seraph;
namespace {
void check(bool value,const char* why) {if(!value) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();} catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit missing-owner boundary");
}
void unchangedExcept(const Bytes& before,const Bytes& after,
    const std::vector<std::pair<unsigned,unsigned>>& ranges,const char* why) {
    check(before.data.size()==after.data.size(),why);
    for(unsigned i=0;i<before.data.size();++i) {
        bool allowed=false;for(const auto& r:ranges) if(i>=r.first && i<r.second) allowed=true;
        if(!allowed) check(before.u8(i)==after.u8(i),why);
    }
}
void scheduleAndFade() {
    BattleState b;auto v=b.view();v.put32(0x6dfc,6);v.put32(0x6dec,2);
    v.put32(0xa8,0x8000000fU);v.put32(0x7df4,0x80000000U);v.put32(0x7dec,0x200);
    const auto before=v.bytes();stepBattleScheduleEnd(b);
    check(v.u32(0xa8)==0x80000003U && v.u32(0x7df4)==0x80000020U && v.i32(0x6e00)==1,
        "Phase6 must preserve high flags and install the screen-B wait");
    check(v.i32(0xbc)==15 && v.i32(0xc0)==15 && v.u32(0xac)==255 && v.u32(0xb0)==255 &&
        !v.u32(0xb4) && v.u32(0xb8)==255 && v.i32(0x6dec)==2,"Original black fade stores/scene request");
    unchangedExcept(before,v.bytes(),{{0xa8,0xc4},{0x6e00,0x6e04},{0x7df4,0x7df8}},
        "Starting the ending fade touched unrelated BattleClass words");
    check(battleScreenColor(b,0xa8)==std::optional<std::uint32_t>(0),"Black fade starts transparent");
    battleScreenEffectExec(b,0xa8); // The same BattleMain frame already runs the screen tail.
    check(v.i32(0xbc)==14 && battleScreenColor(b,0xa8)==std::optional<std::uint32_t>(17),
        "First frame must execute screen tail and expose alpha17");
    for(unsigned i=0;i<14;++i) {
        check(pollBattleMainWait(b,{},{}),"The original wait released before the fade countdown");
        battleScreenEffectExec(b,0xa8);
    }
    check(v.i32(0xbc)==0 && pollBattleMainWait(b,{},{}) && v.i32(0x6dec)==2,
        "Countdown zero still holds until the next screen tail clears bit0");
    check(battleScreenColor(b,0xa8)==std::optional<std::uint32_t>(255),"Completed fade is opaque black");
    battleScreenEffectExec(b,0xa8);
    check(!pollBattleMainWait(b,{},{}) && v.u32(0x7df4)==0x80000000U,"Native wait must clear only screen-B wait");
    stepBattleScheduleEnd(b);check(v.i32(0x6dec)==4 && v.i32(0x6dfc)==6,"Ending step1 requests scene4");
    BattleState skip;auto s=skip.view();s.put32(0x6dfc,6);s.put32(0x7dec,0x800);s.put32(0xa8,0xdeadbeefU);
    s.put32(0xbc,37);s.put32(0x7df4,0x456);const auto skipped=s.bytes();stepBattleScheduleEnd(skip);
    unchangedExcept(skipped,s.bytes(),{{0x6e00,0x6e04}},"Bit11 bypass must not touch existing fade/wait work");
    check(s.i32(0x6e00)==1,"Bit11 still advances the end scheduler step");
    s.put32(0x6e00,2);const auto other=skip.words;stepBattleScheduleEnd(skip);check(skip.words==other,"Other end steps are inert");
    s.put32(0x6dfc,2);const auto wrong=skip.words;unsupported([&]{stepBattleScheduleEnd(skip);});
    check(skip.words==wrong,"Wrong-phase guard mutated the battle");
    BattleState rawColor;auto color=rawColor.view();color.put32(0xa8,2);color.put32(0xb4,0x100);
    check(battleScreenColor(rawColor,0xa8)==std::optional<std::uint32_t>(0x100),
        "Original GetColor packing must retain out-of-range alpha spill, including zero-duration work");
}
void scheduleDefeat() {
    BattleState b;auto v=b.view();
    v.put32(0x6dfc,4);v.put32(0x6dec,2);v.put32(0x7dec,0x200);
    v.put32(0x8bb0,3);v.put32(0x7dd4,0x0e);v.put32(0x7df4,0x80000000);
    v.put32(0x81c0,-1);
    for(unsigned i=0;i<13;++i)v.put32(0x8138+4*i,-1);
    BattleSchedulerStartWork work;BattleSchedulerStartServices services;
    int messages=0;
    const auto message=[&](int id){check(id==0xfd,"Original defeat message ID");++messages;return "Defeat";};
    const auto before=b.words;
    unsupported([&]{stepBattleScheduleDefeat(b,{});});
    check(b.words==before,"Missing defeat message must stop before mutating the battle");
    services.defeat=[&]{stepBattleScheduleDefeat(b,message);};
    stepBattleSchedulerStart(work,b,services);
    check(messages==1&&v.i32(0x6e00)==1&&battleTopMessageText(b)=="Defeat"&&
        v.i32(0x7d70)==-1&&v.i32(0x7d74)==-1&&v.u8(0x38)&&v.u32(0x3c)==0x01100020&&
        v.i32(0x40)==10&&v.u32(0x7df4)==0x80000001U,"Original defeat message and acknowledgement window");
    BattleMainInput confirm;confirm.confirm=true;
    BattleMainGateServices gate;int sounds=0;
    gate.reserveSE=[&](int id){check(id==1,"Original defeat acknowledgement sound");++sounds;};
    for(int i=0;i<10;++i)check(pollBattleMainWait(b,confirm,gate),"Defeat acknowledgement delay");
    check(!pollBattleMainWait(b,confirm,gate)&&sounds==1,"Defeat releases the original input wait");
    stepBattleSchedulerStart(work,b,services);
    check(v.i32(0x6e00)==2&&v.i32(0xbc)==30&&v.i32(0xc0)==30&&v.u32(0x7df4)==0x80000020U,
        "Defeat starts the original 30-frame fade");
    for(int i=0;i<=30;++i){
        check(pollBattleMainWait(b,{},gate),"Defeat must hold until screen B completes");
        battleScreenEffectExec(b,0xa8);
    }
    check(!pollBattleMainWait(b,{},gate),"Defeat fade released");
    stepBattleSchedulerStart(work,b,services);
    check(work.passes==3&&messages==1&&v.i32(0x6dec)==4&&v.i32(0x8bb0)==3&&v.u32(0x7dec)==0x200,
        "Defeat-allowed encounter keeps its field return mode");
    v.put32(0x7dd4,0);v.put32(0x6dec,2);
    stepBattleScheduleDefeat(b,{});
    check(v.i32(0x6dec)==4&&v.i32(0x8bb0)==1,"Ordinary defeat requests the title");
    v.put32(0x7dec,0xa00);v.put32(0x6e00,1);
    const auto faded=v.bytes();stepBattleScheduleDefeat(b,{});
    unchangedExcept(faded,v.bytes(),{{0x6e00,0x6e04}},"No-fade flag preserves existing screen work");
    check(v.i32(0x6e00)==2,"No-fade defeat still advances");
}
void scheduleEscape() {
    BattleState b;auto v=b.view();v.put32(0x6dfc,5);v.put32(0x6dec,2);
    v.put32(0x7dec,0x80000000U);v.put32(0x7df4,0x80000000U);
    v.put8(0x7c4c,1);v.put8(0x7c6c,1);v.put8(0x6e0d,1);
    v.put32(0x8130,-1);v.put32(0x81c0,-1);
    for(unsigned i=0;i<13;++i)v.put32(0x8138+4*i,-1);
    FieldEffects effects({},{});std::array<BattlePlayerModel,13> models;
    for(unsigned i=0;i<6;++i) {
        auto actor=b.actor(i);actor.put8(0,1);actor.put8(0x834,1);actor.put8(0x505,1);
        if(i<3) actor.put64(0x648,effects.objectPool.allocate()+1);
    }
    b.actor(3).put32(0xb4,0x40);b.actor(4).put32(0xb4,0x80);b.actor(2).put32(0xb8,0x400);
    models[0].placement.home={412,68.9f,0};models[0].placement.current={400,35,0};
    models[1].placement.home={400,71.1f,0};models[1].placement.current={691.9f,48,4};
    models[2].placement.home={400,75,0};models[2].placement.current={384,12,0};
    auto& snapped=effects.objects[b.actor(1).u64(0x648)-1];snapped.x=691.9f;snapped.y=48;
    BattleScheduleEscapeServices escape;
    std::vector<int> calls;
    escape.endMenu=[&] {
        check(!v.u8(0x7c4c) && v.u8(0x6e0d) && v.u32(0x7dec)==0x80000400U,
            "Escape clears target selection and marks the result before EndBattleMenu");
        calls.push_back(-1);
    };
    escape.reserveSE=[&](int id) {
        check(v.u32(0x7df4)==0x80000004U,"Escape waits for objects before reserving sound");
        calls.push_back(id);
    };
    const auto original=b.words;const auto laterOwner=b.actor(2).u64(0x648);
    b.actor(2).put64(0x648,0);const auto broken=b.words;
    unsupported([&]{stepBattleScheduleEscape(b,5,models,effects,escape);});
    check(b.words==broken && calls.empty() && !models[0].placement.moving && snapped.x==691.9f,
        "Missing later actor owner must stop before flags, movement or callbacks");
    b.actor(2).put64(0x648,laterOwner);check(b.words==original,"Restore phase5 setup");
    b.actor(1).put64(0x188,1);const auto withWaitEffect=b.words;
    unsupported([&]{stepBattleScheduleEscape(b,5,models,effects,escape);});
    check(b.words==withWaitEffect && calls.empty() && !models[0].placement.moving,
        "Missing wait-effect release must stop before any earlier actor runs");
    b.actor(1).put64(0x188,0);
    BattleSchedulerStartWork work;BattleSchedulerStartServices scheduler;
    scheduler.escape=[&]{stepBattleScheduleEscape(b,5,models,effects,escape);};
    scheduler.victory=[&]{throw std::runtime_error("Escape entered victory");};
    stepBattleSchedulerStart(work,b,scheduler);
    check(calls==std::vector<int>{-1,0xb} && work.passes==1 && v.i32(0x6e00)==1 &&
        v.i32(0x6dec)==2 && v.u8(0x7c6c),"Phase5 scheduler dispatches one run and preserves the top message");
    for(unsigned i=0;i<6;++i) {
        const auto a=b.actor(i);check(a.u8(0x834)==(i>=3) && a.u8(0x505)==(i>=3),
            "Only present and non-KO/non-Stone party slots hide their status display");
    }
    const auto& runner=models[0].placement;
    check(runner.moving && runner.duration==23 && runner.interpolation==-1 && runner.flip==1 &&
        runner.to==std::array<float,3>{680,68,0} && models[0].clock.sequence==13,
        "Escape run uses reference Y, signed facing, native frame count and animation13");
    check(snapped.x==680 && snapped.y==71 && models[1].placement.current==std::array<float,3>{680,71,0}
        && !models[1].placement.moving && !models[2].placement.moving && models[2].placement.current[0]==384,
        "Short movement snaps while state bit10 prevents the off-field actor from running");
    BattleMainGateServices gate;gate.objectsMoving=[&]{return runner.moving;};
    std::uint32_t executions=0;
    for(int i=0;i<=runner.duration;++i) {
        check(pollBattleMainWait(b,{},gate),"Phase5 must wait for object-manager movement");
        execBattleModel(models[0],true,executions);
    }
    check(!pollBattleMainWait(b,{},gate) && runner.current==runner.to,
        "Movement completion releases the original wait bit");
    stepBattleSchedulerStart(work,b,scheduler);
    check(v.i32(0x6e00)==2 && v.u32(0x7df4)==0x80000020U && v.i32(0xbc)==15 &&
        v.i32(0x6dec)==2 && v.u8(0x7c6c),"Step1 starts the original screen-B fade before requesting scene4");
    for(int i=0;i<=15;++i) {
        check(pollBattleMainWait(b,{},gate),"Phase5 must wait until screen B releases");
        battleScreenEffectExec(b,0xa8);
    }
    check(!pollBattleMainWait(b,{},gate) && v.u32(0x7df4)==0x80000000U,"Screen wait releases only its own bit");
    stepBattleSchedulerStart(work,b,scheduler);
    check(v.i32(0x6dec)==4 && v.i32(0x6dfc)==5 && !v.u8(0x7c6c) && work.passes==3,
        "Escape requests EndBattle with the escape result and closes the top message");
    BattleState muted;auto m=muted.view();m.put32(0x6dfc,5);m.put32(0x7dec,0x800);
    m.put8(0x7de8,0x40);m.put32(0xa8,0x10002);
    BattleScheduleEscapeServices silent;silent.endMenu=[] {};
    stepBattleScheduleEscape(muted,0,models,effects,silent);
    const auto beforeSkip=m.bytes();stepBattleScheduleEscape(muted,0,models,effects,{});
    check(m.i32(0x6e00)==2,"Already-faded escape still advances");
    unchangedExcept(beforeSkip,m.bytes(),{{0x6e00,0x6e04}},
        "Already-faded escape must not repeat the fade or require a sound owner");
    m.put32(0x6e00,3);const auto later=muted.words;
    stepBattleScheduleEscape(muted,0,models,effects,{});
    check(muted.words==later,"Unrecognized phase5 steps are inert");
}
void bind(BattleState& b,BattlePersistentState& game,unsigned slot,int member,int hp,int mp,
    int maxHp,int maxMp,std::uint32_t status) {
    auto& owner=game.members[member];owner.words.fill(0x53535353U);auto m=owner.view();
    m.put32(0x118,999);m.put32(0x11c,888);m.put32(0x1f0,100);m.put32(0x1f4,100);
    for(unsigned offset:{0x174U,0x178U,0x17cU,0x180U}) m.put32(offset,0);
    auto a=b.actor(slot);a.put8(0,1);a.put64(8,std::uint64_t(member)+1);a.put32(0x28,7);
    a.put32(0x2c,maxHp);a.put32(0x30,hp);a.put32(0x34,maxMp);a.put32(0x38,mp);a.put32(0xb4,status);
}
void persistentWriteback() {
    BattleState b;BattlePersistentState game;
    bind(b,game,0,42,50,10,100,50,0x4002);bind(b,game,2,7,-4,1,10,5,0x2000);
    bind(b,game,3,9,50,-9,100,100,0x42);
    auto m0=game.members.at(42).view();m0.put32(0x1f0,55);m0.put32(0x1f4,20);
    m0.put32(0x174,1);m0.put32(0x178,2);m0.put32(0x17c,3);m0.put32(0x180,2);
    auto m2=game.members.at(7).view();m2.put32(0x17c,4);m2.put32(0x180,5);
    auto m3=game.members.at(9).view();m3.put32(0x1f0,45);m3.put32(0x17c,99);m3.put32(0x180,99);
    game.members[123].words.fill(0x79797979U);b.actor(4).put64(8,99999);b.actor(5).put8(0,1);
    b.actor(5).put64(8,99998);b.view().put32(0x7dec,0x100);
    const auto original=b;const auto members=game.members;writeBackBattleParty(b,game,5);
    check(m0.i32(0x118)==55 && m0.i32(0x11c)==14 && m2.i32(0x118)==-3 && m2.i32(0x11c)==2,
        "Victory recovery must use eligible party rates, battle maxima, minimum1 and persistent upper clamp");
    check(m3.i32(0x118)==45 && m3.i32(0x11c)==-9,"Incapacitated party must not contribute/receive recovery or gain a lower clamp");
    check(b.actor(0).u32(0xb4)==0x4001 && m0.u32(0x120)==1 && b.actor(3).u32(0xb4)==0x41 &&
        m3.u32(0x120)==0x41 && m2.u32(0x120)==0x2000,"Venom conversion and persistent status mask");
    for(int member:{42,7,9}) {
        const auto m=game.members.at(member).view();check(!m.u8(0xb0),"Writeback clears only appearance override byte");
        unchangedExcept(members.at(member).view().bytes(),m.bytes(),{{0xb0,0xb1},{0x118,0x124}},
            "Writeback changed unrelated persistent member data");
    }
    check(game.members.at(123).words==members.at(123).words && game.random.used()==0,"Inactive member/RNG must survive");
    unchangedExcept(original.view().bytes(),b.view().bytes(),
        {{BattleState::actorBase+0xb4,BattleState::actorBase+0xb8},
         {BattleState::actorBase+3*BattleState::actorSize+0xb4,BattleState::actorBase+3*BattleState::actorSize+0xb8}},
        "Writeback must preserve actor combat stats, inactive actors and enemy words");
    auto scripted=original;BattlePersistentState scriptGame;scriptGame.members=members;scripted.view().put32(0x7dec,0x200);
    writeBackBattleParty(scripted,scriptGame,5);
    check(scriptGame.members.at(42).view().i32(0x118)==50 && scriptGame.members.at(42).view().i32(0x11c)==10,
        "Script ending bit9 is not victory recovery");
    auto bad=original;bad.actor(2).put64(8,999);BattlePersistentState badGame;badGame.members=members;const auto badBefore=bad.words;
    unsupported([&]{writeBackBattleParty(bad,badGame,5);});
    for(const auto& pair:members) check(badGame.members.at(pair.first).words==pair.second.words,"Missing later member partially committed earlier writeback");
    check(bad.words==badBefore,"Missing owner partially converted actor status");
    unsupported([&]{writeBackBattleParty(bad,badGame,6);});
}
void stagedLifecycle() {
    BattleState b;BattlePersistentState game;bind(b,game,0,42,10,21,100,30,2);b.actor(5).put8(0,1);
    auto v=b.view();v.put32(0x7de8,0x100);v.put32(0x7dd4,10);v.put32(0x7dec,0x200);
    v.put64(0x6de8,0x0000000400000004ULL);v.put32(0x8bb0,8);
    for(unsigned slot:{0U,5U}) {
        auto a=b.actor(slot);a.put64(0x648,slot+31);a.put32(0x404,0xcafebabe);
        for(unsigned controller=0;controller<2;++controller) {
            const auto base=0x650+controller*0xf0;
            for(unsigned off=0;off<0xf0;++off) a.put8(base+off,0x5a);
        }
    }
    const auto unreleased=b.actor(5).bytes();BattleEndWork work;BattleEndServices service;std::vector<std::string> calls;
    bool fail=true;service.record=[&](const char* name){calls.emplace_back(name);};
    service.endBottomMessage=[&]{check(!v.u32(0x7de8),"Start flags must clear before message release");calls.push_back("message");};
    service.releaseAnimation=[&](unsigned slot,unsigned controller) {
        check(game.members.at(42).view().i32(0x118)==(fail?10:777),"Writeback must precede animation release and not replay");
        if(slot==5 && controller==0 && fail) throw Unsupported("retained animation owner");
        calls.push_back("animation"+std::to_string(slot)+":"+std::to_string(controller));
    };
    service.disposeImages=[&]{check(v.i32(0x6de8)==4 && v.i32(0x6dec)==4,"Image release precedes scene word clear");calls.push_back("images");};
    service.reserveBgm=[&](int id,bool loop){check(id==0 && !loop && !v.u64(0x6de8) && v.i32(0x8bb0)==3,"Scene reset/return override precedes BGM reservation");calls.push_back("bgm");};
    service.releaseMemoryList5=[&]{calls.push_back("memory5");};
    service.modeChange=[&](int mode){check(mode==3 && calls.back()=="EndBattle.releaseMemoryList5","Mode request follows allocation release");calls.push_back("mode3");};
    unsupported([&]{endBattle(work,b,game,5,service);});
    check(work.stage==3 && work.nextActor==5 && work.nextController==0 && !work.completed,"Retain exact unfinished animation owner");
    check(b.actor(5).bytes().data==unreleased.data,"Failed animation callback must not clear embedded raw controller");
    game.members.at(42).view().put32(0x118,777);fail=false;endBattle(work,b,game,5,service);
    const std::vector<std::string> expected={"EndBattle.clearStartFlags","message","EndBattle.EndBottomMessage","EndBattle.writeBackParty",
        "animation0:0","animation0:1","animation5:0","animation5:1","EndBattle.releaseActorAnimations","images",
        "EndBattle.disposeImages12..511","EndBattle.resetSceneAndReturnMode","bgm","EndBattle.reserveBGM","memory5",
        "EndBattle.releaseMemoryList5","mode3","EndBattle.ModeChange"};
    check(calls==expected && work.completed && work.stage==9 && work.nextActor==13,"EndBattle source ownership order/resume");
    const auto released=b.words;endBattle(work,b,game,5,service);check(calls==expected && b.words==released,"Completed ending must not release twice");
    for(unsigned slot:{0U,5U}) {
        const auto a=b.actor(slot);check(a.u64(0x648)==slot+31 && a.u32(0x404)==0xcafebabe,"Animation release must preserve scene object and actor words");
        for(unsigned controller=0;controller<2;++controller) {
            const auto base=0x650+controller*0xf0;
            check(a.u32(base)==0x5a5a5a5a && a.u8(base+0x18)==0x5a && a.u8(base+0x19)==0x5a && a.u8(base+0x21)==0x5a,
                "Embedded release must retain rect, mode18 and adjacent untouched bytes");
            check(!a.u64(base+0x28) && !a.u64(base+0xe8) && !a.u64(base+0x48) && a.u32(base+0x1a)==0x101 &&
                a.u16(base+0x1e)==1 && a.u8(base+0x20)==1 && a.u64(base+0x68)==0x3f8000003f800000ULL,
                "Embedded release must clear payload owners and restore original animation defaults");
        }
    }
    BattleState preserve;BattlePersistentState empty;BattleEndWork skipped;BattleEndServices noBgm;
    preserve.view().put32(0x7dd4,4);preserve.view().put32(0x8bb0,7);
    noBgm.endBottomMessage=[]{};noBgm.disposeImages=[]{};noBgm.releaseMemoryList5=[]{};
    noBgm.modeChange=[](int mode){check(mode==7,"Unmatched return flags preserve requested mode");};
    endBattle(skipped,preserve,empty,0,noBgm);check(skipped.completed,"Bit2 skips BGM without requiring its service");
}
void resourcesAndModel() {
    FieldResources resources([](const std::string&,int,int){FieldImage image;image.pixels={2,1,{1,2,3,255,4,5,6,255}};return image;});
    resources.loadSystemNumberImage();resources.loadBattleBackgroundImage(3,2);resources.loadBattleCharacterImage(0,1,0);
    resources.loadBattleEnemyImage(5,0,48,0);resources.setCharacterImage(0,7,2);resources.setCharacterImage(6,7,2);
    resources.setChipImage(0,5,1);check(resources.loadResourceImage(9,3)==0 && resources.loadResourceImage(9,3)==0,"Shared resource setup");
    auto& palettes=resources.palette.controllers;
    for(int i=0;i<512;++i) {palettes.replaceTexture(i,true,i+1);palettes.setChange(i,0,{30,50,70,90},8,3,false);}
    const auto global=palettes.controller(11);const auto globalColor=palettes.texture(11).color;
    const auto range=resources.referenceRange();resources.disposeBattleImages();
    for(int i=0;i<512;++i) {
        check(palettes.texture(i).references==i+1,"Image disposal must preserve manager reference metadata");
        if(i<12) check(palettes.texture(i).valid && palettes.controller(i).flags==global.flags && palettes.controller(i).duration==global.duration,
            "EndBattle disposed or reset persistent texture0..11");
        else check(!palettes.texture(i).valid && !palettes.controller(i).flags && !palettes.controller(i).duration,
            "EndBattle must dispose and reset every texture/palette12..511");
    }
    check(resources.systemNumberImage().has_value() && resources.systemNumberImage()->pixels.rgba[0]==1 &&
        palettes.texture(11).color.multiply==globalColor.multiply,"Global image/palette data must survive");
    check(!resources.battleBackground() && resources.battleBackgroundKey()==std::array<int,2>{3,2} &&
        !resources.battleCharacters()[0] && !resources.battleEnemies()[0] && !resources.chips()[0],"Battle/shared asset payloads must release, keys survive");
    const auto& character=resources.characters()[0];const auto& resource=resources.resourceImages()[0];
    check(!character.asset && character.image==7 && character.palette==2 && character.owners==2 &&
        resources.palette.targets.actors[0].imageInfo==0 && resources.palette.targets.actors[6].imageInfo==0 &&
        resources.palette.targets.mapChips[0]==5 && !resource.asset && resource.image==9 && resource.palette==3 && resource.owners==2 &&
        resources.referenceRange()==range,"EndBattle must not perform field registry invalidation or InitReferenceWork");
    BattlePlayerModel model;model.data=std::make_shared<BattleAnimation>();model.textures={14,19};
    model.placement.home={3,4,5};model.placement.current={7,8,9};model.placement.moving=true;
    model.presentation.valid=true;model.presentation.position={10,11,12};model.presentation.color=0x12345678;
    model.baseColor=0x98765432;model.displayFlags=23;model.objectPriority=17;model.box={13,14};model.mode18=true;
    model.rotation=7;model.scale={2,3,4};model.statusOffsetY=9;model.visible=false;model.singleImage=false;model.sharedSizes=true;model.animationPriority=8;
    releaseBattleModelAnimation(model);
    check(!model.data && model.textures.empty() && model.visible && model.singleImage && !model.sharedSizes &&
        !model.rotation && model.scale==std::array<float,3>{1,1,1} && !model.statusOffsetY && !model.animationPriority,
        "Animation payload/defaults must release");
    check(model.placement.home==std::array<float,3>{3,4,5} && model.placement.current==std::array<float,3>{7,8,9} && model.placement.moving &&
        model.presentation.valid && model.presentation.position==std::array<float,3>{10,11,12} && model.presentation.color==0x12345678 &&
        model.baseColor==0x98765432 && model.displayFlags==23 && model.objectPriority==17 && model.box==std::array<float,2>{13,14} && model.mode18,
        "Embedded animation release must preserve the live scene object's placement, presentation and identity");
}
}
int main() {
    try {scheduleAndFade();scheduleDefeat();scheduleEscape();persistentWriteback();stagedLifecycle();resourcesAndModel();
        std::cout<<"6 grouped native battle-ending lifecycle contracts, 0 failures\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
