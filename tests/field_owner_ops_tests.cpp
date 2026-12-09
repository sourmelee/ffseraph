// Event ops 0x0d, 0x14, 0x16, 0x28, 0x40, 0x54, 0x55, 0x6f and 0xaa: decode, owner services,
// the scheduler's mode / wait requests and the entry-list save chunk.
// Evidence: libjniproxy.so_new.c MoveScript cases (139628 0x0d, 139829 0x14, 139841 0x16,
// 140362 0x28, 140610 0x40, 140681 0x54, 140685 0x55, 141059 0x6f, 141395 0xaa),
// SetCharaPosition (114469), UpdatePaletteChange (123666), LearnAbility (157841),
// LearnAbilityGlobal (160825), ForgetAbility (160923), AddEntryPartyMember (120483);
// FFOracle ffd/field/{vm_ops,progression_ops,party_ops,party_data_ops,dialog_ops,scheduler_ops}.py.
#include "field_runtime.h"
#include "field_actors.h"
#include "field_items.h"
#include "field_palette.h"
#include "native_save.h"
#include "field_modes.h"
#include "field_world_map.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <set>

using namespace seraph;
namespace {
using A=FieldActor;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>void rejects(F f,const char* why){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}check(rejected,why);}
FieldEvent event(std::vector<std::vector<std::uint8_t>> commands) {
    FieldEvent e{};e.header[1]=10;e.header[7]=1;e.header[8]=4;
    std::size_t offset=100;for(auto& c:commands){e.commands.push_back({offset,c});offset+=c.size();}
    return e;
}
Bytes constants(){return Bytes{std::vector<std::uint8_t>(512)};}

void randomJump() {
    for(int k=0;k<3;++k) {
        FieldBanks banks(0);std::vector<int> bounds;
        banks.randomReference=[&](std::int32_t n){bounds.push_back(n);return k;};
        FieldMachine vm({event({{0x40,3,0,1,0,2,0,3},{0x57},{0x57},{0x57}})},10);
        check(vm.step(banks)==FieldOutcome::running,"RandomJump yields or requests a service");
        check(vm.location().block==std::size_t(k+1)&&bounds==std::vector<int>{3},"RandomJump takes entry GameClass::Rand(n)");
    }
    {   // n = 0: Rand(0) is 0 and entry 0 lies past the two-byte header.
        FieldBanks banks(0);banks.randomReference=[](std::int32_t n){return n?99:0;};
        FieldMachine vm({event({{0x40,0,0,2},{0x57},{0x57}})},10);vm.step(banks);
        check(vm.location().block==2,"RandomJump n = 0 reads entry 0");
    }
    {   // The block count itself is the implicit end; past it is rejected without moving.
        FieldBanks banks(0);banks.randomReference=[](std::int32_t){return 0;};
        FieldMachine end({event({{0x40,1,0,2},{0x57}})},10);end.step(banks);
        check(end.location().block==2,"RandomJump to the command count ends the script");
        FieldMachine past({event({{0x40,1,0,3},{0x57}})},10);
        rejects([&]{past.step(banks);},"RandomJump past the commands");
        check(past.location().block==0,"Rejected RandomJump moved");
    }
    FieldBanks none(0);FieldMachine vm({event({{0x40,2,0,1,0,1},{0x57}})},10);
    rejects([&]{vm.step(none);},"RandomJump without the RNG owner");
    check(vm.location().block==0&&!vm.service(),"RandomJump without RNG advanced");
}

struct Progression {
    BattlePersistentState game;
    std::vector<std::pair<int,bool>> refreshed;
    Bytes c=constants();FieldSceneServices services{c};
    Progression() {
        for(int id=0;id<3;++id){MemberStatusImage m;m.view().put8(0x30,std::uint8_t(id));game.members[id]=m;}
        services.progression=&game;
        services.refreshLearnedAbility=[this](MemberStatusImage& m,bool slots){refreshed.emplace_back(m.view().u8(0x30),slots);};
    }
    void run(std::vector<std::uint8_t> packet) {
        FieldBanks banks(0);FieldMachine vm({event({packet,{0x57}})},10);
        check(vm.step(banks)==FieldOutcome::service,"Op request missing");
        check(services.apply(*vm.service()),"Owned op refused");vm.completeService();
        check(vm.location().block==1,"Owned op did not advance");
    }
};
void learnAbility() {
    Progression p;
    p.run({0x0d,2,9,1});
    check(p.game.members[2].view().u8(0x9d)==2&&p.refreshed==std::vector<std::pair<int,bool>>{{2,true}},"LearnAbility: member +0x9c bit, slots, then status");
    p.refreshed.clear();p.run({0x0d,2,9,0});
    check(p.game.members[2].view().u8(0x9d)==0&&p.refreshed==std::vector<std::pair<int,bool>>{{2,true}},"ForgetAbility clears the member bit");
    p.refreshed.clear();p.game.bagSide=1;p.run({0x0d,2,17,3});
    check(p.game.sharedAbilities[1][2]==2&&p.game.sharedAbilities[0][2]==0&&p.game.members[2].view().u8(0x9e)==0,"LearnAbilityGlobal uses the bag in use");
    check(p.refreshed==std::vector<std::pair<int,bool>>{{0,false},{1,false},{2,false}},"LearnAbilityGlobal refreshes every member without slots");
    p.refreshed.clear();p.run({0x0d,2,17,2});
    check(p.game.sharedAbilities[1][2]==0&&p.refreshed.size()==3,"ForgetAbilityGlobal");
    p.refreshed.clear();const auto before=p.game.members[2].words;p.run({0x0d,2,128,1});
    check(p.game.members[2].words==before&&p.refreshed.empty(),"Abilities from 128 do nothing");
    p.run({0x0d,200,128,1}); // Even with an absent member: the id check comes first.
    FieldBanks banks(0);FieldMachine vm({event({{0x0d,7,3,1},{0x57}})},10);vm.step(banks);
    rejects([&]{p.services.apply(*vm.service());},"Absent member record accepted");
    Bytes c=constants();FieldSceneServices bare(c);bare.progression=&p.game;
    check(!bare.apply(*vm.service()),"Ability op applied without its refresh owner");
    FieldMachine shortPacket({event({{0x0d,1,2},{0x57}})},10);rejects([&]{shortPacket.step(banks);},"Truncated LearnAbility");
}
void entryList() {
    Progression p;p.game.entryMembers=0xffffff;
    p.run({0x14,4,3,0,23,30});
    check(p.game.entryMembers==((1U<<3)|1U|(1U<<23)),"Entry list: cleared, then one bit per id 0..23");
    p.run({0x14,0});check(p.game.entryMembers==0,"Empty entry list clears");
    FieldBanks banks(0);FieldMachine vm({event({{0x14,3,1},{0x57}})},10);
    rejects([&]{vm.step(banks);},"Entry list shorter than its count");
}
void paletteUpdate() {
    FieldPaletteScene scene;scene.targets.mapChips={0,0};
    for(int id:{108,109}){scene.controllers.loadImage(id,true,1);scene.controllers.setChange(id,0,{255,0,0,255},10,1,true);}
    scene.controllers.loadImage(110,true,1);scene.controllers.setChange(110,0,{255,0,0,255},10,1,true);
    scene.controllers.pause(109);
    fieldPaletteUpdate(scene.controllers,scene.targets,0,1);
    check(!scene.controllers.changing(108)&&(scene.controllers.controller(108).flags&4),"Running change paused");
    check(scene.controllers.changing(109),"Paused change restarted");
    check(scene.controllers.changing(110),"Unselected slot changed");
    fieldPaletteUpdate(scene.controllers,scene.targets,0,1);
    check(scene.controllers.changing(108)&&!scene.controllers.changing(109),"Second update toggles back");
    fieldPaletteUpdate(scene.controllers,scene.targets,0,2);
    check(scene.controllers.changing(108),"Actor selection touched map chips");
    rejects([&]{fieldPaletteUpdate(scene.controllers,scene.targets,1,77);},"Absent actor event selected");
    // Through the dispatcher: no wait, the chain continues.
    Bytes c=constants();FieldSceneServices services(c);services.palette=scene;FieldBanks banks(0);
    FieldEventLoop loop({event({{0x28,0,1},{0x57}})});
    const auto result=loop.tick(banks,{},services);
    check(!result.service&&loop.rootCount()==0&&!services.palette->controllers.changing(108),"Dispatcher palette update");
}
void mergeParty() {
    BattlePersistentState game;FieldItemInventory bag;FieldMoney money;
    auto item=[&](int id,int type){BattleItemImage r;r.view().put8(0x10,std::uint8_t(type));game.items[id]=r;};
    item(1,1);item(2,0x19);item(3,2);
    bag.counts[0][1]=90;bag.counts[1][1]=20;bag.counts[2][3]=5;bag.counts[1][2]=4;bag.counts[0][2]=1;
    bag.slots[1][0]=1;bag.slots[2][0]=3;bag.activeBag=2;money.side=2;game.bagSide=2;
    money.wallets={50,60,70};
    game.sharedMagic[1][0]=1;game.sharedMagic[2][31]=0x80;game.sharedAbilities[2][15]=4;game.sharedAbilities[0][0]=8;
    fieldMargePartyData(bag,money,game);
    check(money.wallets==std::array<std::int32_t,3>{180,0,0}&&money.side==0&&bag.activeBag==0&&game.bagSide==0,"Wallets merge and bag 0 in use");
    check(bag.counts[0][1]==99&&bag.counts[0][3]==5&&bag.counts[1][1]==0&&bag.counts[2][3]==0,"Items merge, clamped to 99");
    check(bag.counts[1][2]==0&&bag.counts[0][2]==0,"Type 0x19 is not merged; SortItem zeroes its own count");
    check(bag.slots[0][0]!=0&&bag.slots[0][1]!=0&&bag.slots[0][2]==0&&bag.slots[1][0]==0&&bag.slots[2][0]==0,"All three bags re-sorted");
    check(std::set<int>{bag.slots[0][0],bag.slots[0][1]}==std::set<int>{1,3},"Bag 0 lists the merged items");
    check(game.sharedMagic[0][0]==1&&game.sharedMagic[0][31]==0x80&&game.sharedMagic[1][0]==0&&game.sharedMagic[2][31]==0,"Magic tables merge into bag 0");
    check(game.sharedAbilities[0][15]==4&&game.sharedAbilities[0][0]==8&&game.sharedAbilities[2][15]==0,"Ability tables merge into bag 0");
    money.wallets={99999990,20,0};fieldMargePartyData(bag,money,game);check(money.wallets[0]==99999999,"Gil cap");
    money.wallets={0x7fffffff,1,0};fieldMargePartyData(bag,money,game);check(money.wallets[0]<0,"32-bit sum wraps as the original");
    bag.counts[1][9]=1;rejects([&]{fieldMargePartyData(bag,money,game);},"Merged item without a record");
    // Dispatcher: the owner runs once and the chain continues.
    Bytes c=constants();FieldSceneServices services(c);FieldBanks banks(0);int merges=0;
    FieldEventLoop loop({event({{0x6f},{0x57}})});
    check(loop.tick(banks,{},services).service.has_value(),"MargePartyData without its owner must stay pending");
    services.mergePartyData=[&]{++merges;};
    const auto result=loop.tick(banks,{},services);check(!result.service&&merges==1&&loop.rootCount()==0,"Dispatcher MargePartyData");
}
void menus() {
    for(auto [op,mode]:{std::pair{0x16,0x30001},std::pair{0xaa,0x30007}}) {
        Bytes c=constants();FieldSceneServices services(c);services.eventMode=FieldEventMode{0x20000,0x20000};FieldBanks banks(0);
        FieldEventLoop loop({event({{std::uint8_t(op),1},{0x57}})});
        const auto result=loop.tick(banks,{},services);
        check(result.outcome==FieldOutcome::waiting&&!result.service&&services.eventMode->next==mode&&services.eventMode->nextParameter==0,"Menu op mode request");
        check(loop.rootCount()==1,"Menu op must wait for the menu pause");
        FieldBanks b2(0);FieldMachine vm({event({{std::uint8_t(op)},{0x57}})},10);vm.step(b2);
        check(vm.service()&&vm.service()->arguments.empty(),"Menu op operands");
        rejects([&]{vm.completeService();},"Menu op acknowledged without its owners");
    }
}
void fieldEnd() {
    Bytes c=constants();FieldSceneServices services(c);services.eventMode=FieldEventMode{0x20000,0x20000};FieldBanks banks(0);
    FieldEventLoop loop({event({{0x54},{0x57}})});
    const auto result=loop.tick(banks,{},services);
    check(result.outcome==FieldOutcome::transition&&services.eventMode->next==0x100000,"WaitBattle requests field end without a wait");
    check(loop.rootCount()==0,"MoveEvent's scene-change check drops the record");
}
void movePlayer() {
    FieldBanks banks(0);banks.setVariable(2,7,1234);banks.setVariable(2,3,40);
    FieldMachine vm({event({{0x55,0x09,0,7,0,1,0,12,0,3,0,2},{0x57}})},10);
    check(vm.step(banks)==FieldOutcome::service,"MovePlayer request");
    check(vm.service()->arguments==std::vector<std::int32_t>{1234,1,12,40,2},"MovePlayer operands through bank 2");
    check(vm.scriptWork()==std::array<std::int32_t,10>{1234,1,12,40,2,0,0,0,0,0},"ReadScriptVariableParamsOfShort work");
    std::vector<int> moved;FieldEventMode mode{0x20000,0x20000};
    vm.applyMovePlayerService([&](int m,int l,int x,int y,int d){moved={m,l,x,y,d};},mode);
    check(moved==std::vector<int>{1234,1,12,40,2}&&mode.next==0x30006&&vm.waiting()&&vm.location().block==1,"MovePlayer: owner, wait and save mode");
    FieldMachine shortPacket({event({{0x55,0,0,1},{0x57}})},10);rejects([&]{shortPacket.step(banks);},"Truncated MovePlayer");

    const auto c=constants();
    FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("Unexpected image work");});
    FieldActors actors(c,resources,{});
    auto& p=actors.at(0);p[A::look]=3;p[A::z]=96;p[A::flags]=0;
    actors.setCharaPosition(0,2,30,40,5);
    check(p[A::layer]==2&&p[A::x]==30&&p[A::y]==40&&p[A::pixelX]==30*32+16&&p[A::pixelY]==40*32+16&&p[A::z]==0,"SetCharaPosition position");
    check(p[A::origin]==int(30|(40<<8)|(2<<20))&&p[A::moveDirection]==5&&p[A::facing]==1&&p[A::look]==1&&p[A::previousLook]==3,"SetCharaPosition packed origin and direction");
    actors.setCharaPosition(0,0,2000,-1,0); // No clamp to the loaded map: the map id may name another map.
    check(p[A::x]==2000&&p[A::pixelY]==-16&&p[A::y]==0,"SetCharaPosition is unclamped, rounding toward zero");
    p[A::flags]=0x100;p[A::look]=2;actors.setCharaPosition(0,0,1,1,3);
    check(p[A::look]==2&&p[A::facing]==3,"Fixed look keeps +0x60");
    const auto before=p.words;rejects([&]{actors.setCharaPosition(0,0,1,1,8);},"Direction outside the table");
    check(p.words==before,"Rejected SetCharaPosition mutated the actor");
}
void scriptTimer() {
    FieldBanks banks(0);banks.setVariable(2,3,2);
    // Mode 0 on a stopped, shown timer: start pending (bit 3), counting down from 2 min 30 s.
    FieldMachine vm({event({{0x06,0,1,0,0x01,0,3,0,30},{0x57}})},10);vm.step(banks);
    check(banks.timer.flags==(8|2)&&banks.timer.ticks==2*900+30*15&&banks.timer.sub==0,"Timer mode 0 (minutes through bank 2)");
    check(vm.scriptWork()[0]==2&&vm.scriptWork()[1]==30,"Timer work area");
    for(int i=0;i<14;++i)fieldMoveTimer(banks.timer,100000);
    check(banks.timer.flags==(8|2)&&banks.timer.ticks==2250&&banks.timer.sub==14,"Pending start holds 15 frames");
    fieldMoveTimer(banks.timer,100000);check(banks.timer.flags==(2|1)&&banks.timer.sub==15,"Start after 15 frames");
    fieldMoveTimer(banks.timer,100000);check(banks.timer.ticks==2249,"Counting down");
    banks.timer={2|1|4,99,0};fieldMoveTimer(banks.timer,100);check(banks.timer.ticks==100&&!(banks.timer.flags&1),"Maximum stops the timer");
    banks.timer={1,5,0};fieldMoveTimer(banks.timer,100);check(banks.timer.ticks==5,"Hidden timer does not move");
    banks.timer={2|1,1,0};fieldMoveTimer(banks.timer,100);check(banks.timer.ticks==0&&banks.timer.flags==2,"Zero stops the timer");
    // Mode 2 resumes, mode 1 stops; shown 0 starts a pending timer at once and hides it.
    banks.timer={8|2,10,3};FieldMachine hide({event({{0x06,1,0,0,0,0,0,0,0},{0x57}})},10);hide.step(banks);
    check(banks.timer.flags==1&&banks.timer.ticks==10,"Hiding a pending timer starts it");
    check(fieldTimerAppears(100,90,0)&&!fieldTimerAppears(105,90,0)&&fieldTimerAppears(105,90,2)&&fieldTimerAppears(5,90,3)&&!fieldTimerAppears(5,90,9),"Appear window");
    banks.timer.ticks=900*3+15*7+4;
    check(fieldReference(banks,11,0,0,0)==banks.timer.ticks&&fieldReference(banks,11,0,0,1)==3&&fieldReference(banks,11,0,0,2)==7&&fieldReference(banks,11,0,0,9)==0,"Timer reference");
    rejects([&]{fieldReference(banks,11,0,0,3);},"Play time without its owner");
    FieldEvent shown=event({{0x57}});shown.header[34]=1;shown.header[35]=0;shown.header[36]=0;shown.header[37]=0x0b;shown.header[38]=0x00;shown.header[39]=4;
    banks.timer.ticks=0xb00;check(fieldEventAppears(shown,banks),"Timer appearance at the threshold");
    banks.timer.ticks=0xaff;check(!fieldEventAppears(shown,banks),"Timer appearance below the threshold");
}
void quietOps() {
    FieldBanks banks(0);
    FieldMachine text({event({{0x52,3,'a','b','c'},{0x57}})},10);
    check(text.step(banks)==FieldOutcome::running&&text.location().block==1,"ReadString has no effect");
    FieldMachine shortText({event({{0x52,4,'a'},{0x57}})},10);rejects([&]{shortText.step(banks);},"Truncated ReadString");
    // 0x29: targets are selected, the original palette routine is empty.
    Bytes c=constants();FieldSceneServices services(c);services.palette.emplace();
    services.palette->targets.mapChips={0,-1};services.palette->controllers.loadImage(108,true,1);
    services.palette->controllers.setChange(108,0,{255,0,0,255},10,1,true);
    FieldEventLoop loop({event({{0x29,0,1},{0x57}})});loop.tick(banks,{},services);
    check(loop.rootCount()==0&&services.palette->controllers.changing(108),"StopPaletteChange leaves the change running");
    FieldEventLoop absent({event({{0x29,1,77},{0x57}})});rejects([&]{absent.tick(banks,{},services);},"StopPaletteChange on an absent actor");
    // 0x53: SetConnect(type 1, scenario -1) and the connect pause.
    Bytes c2=constants();FieldSceneServices connect(c2);connect.connect.emplace();connect.eventMode=FieldEventMode{0x20000,0x20000};
    FieldEventLoop certify({event({{0x53},{0x57}})});certify.tick(banks,{},connect);
    check(connect.connect->current==0&&connect.connect->next==1&&connect.connect->scenario==-1&&connect.connect->type==1&&connect.eventMode->next==0x50000,"SetConnectCertify");
    // 0xab and 0x1a reach their owners.
    BattlePersistentState game;MemberStatusImage m;game.members[3]=m;Bytes c3=constants();FieldSceneServices owner(c3);owner.progression=&game;
    banks.setVariable(2,5,3);FieldMachine field({event({{0xab,1,0,5,0xff,0xfe},{0x57}})},10);field.step(banks);
    check(owner.apply(*field.service())&&game.members[3].view().i32(0x58)==-2,"Member +0x58 sign-extended");field.completeService();
    std::vector<int> seen;owner.memberAppearance=[&](int a,int b,int d){seen={a,b,d};};
    FieldEventLoop appearance({event({{0x1a,4,0,3,0,9,0,7},{0x57}})});banks.setVariable(2,7,0x1ff);appearance.tick(banks,{},owner);
    check(seen==std::vector<int>{3,9,0x1ff}&&appearance.rootCount()==0,"SetCharaAppearance operands");
}
void fieldEndMode() {
    FieldEventMode mode{0x20000,0x100000};FieldModeWork work;FieldBanks banks(0);const auto c=constants();int mini=0;const int nextMini=0;
    std::vector<FieldTrigger> queue;std::vector<std::pair<std::string,std::vector<int>>> calls;
    FieldModeServices s;s.call=[&](const std::string& name,const std::vector<int>& args){calls.emplace_back(name,args);return 0;};
    s.end=[&]{fieldModeEnd(mode,work,s.call);};
    fieldModeFrame(mode,work,banks,c,mini,nextMini,queue,s);
    check(mode.current==0x100000&&mode.next==0x101000,"end_to_title goes to end_end");
    fieldModeFrame(mode,work,banks,c,mini,nextMini,queue,s);
    check(mode.current==0x101000&&calls.back()==std::pair<std::string,std::vector<int>>{"GameClass::SetWipe",{1,0,0}},"end_end wipes to TitleScene");
    FieldEventMode other{0x20000,0x100003};FieldModeWork w2;calls.clear();s.end=[&]{fieldModeEnd(other,w2,s.call);};
    fieldModeFrame(other,w2,banks,c,mini,nextMini,queue,s);fieldModeFrame(other,w2,banks,c,mini,nextMini,queue,s);
    check(calls.back().second==std::vector<int>{2,0,0},"0x100003 wipes to main function 2");
}
NativeSaveState minimalSave() {
    NativeSaveState s;s.map=1;s.engine="test";
    for(auto& g:s.groups)g.fill(-1);
    return s;
}
void entrySaveChunk() {
    auto s=minimalSave();
    const auto plain=encodeNativeSave(s);
    const auto has=[](const std::vector<std::uint8_t>& b){return std::search(b.begin(),b.end(),std::begin("ENTR"),std::begin("ENTR")+4)!=b.end();};
    check(!has(plain),"Empty entry list writes a chunk");
    s.entryMembers=(1U<<23)|9U;const auto bytes=encodeNativeSave(s);check(has(bytes),"Entry list chunk missing");
    check(decodeNativeSave(bytes).entryMembers==s.entryMembers&&decodeNativeSave(plain).entryMembers==0,"Entry list round trip");
    check(nativePersistentFingerprint(s)!=nativePersistentFingerprint(minimalSave()),"Entry list outside the persistent fingerprint");
}
}

// Op 0xaa: SetWorldMapParam records, CreateWorldMapPlaceList order and ExecWorldMap's view
// arithmetic (libjniproxy.so_new.c:176009, 195306, 182475).
void worldMap() {
    const auto event=[](int kind,int message,int order,int area,int x,int y){
        FieldEvent e{0,{},{}};e.header[0x2f]=std::uint8_t(kind);e.header[0x30]=std::uint8_t(message>>8);e.header[0x31]=std::uint8_t(message);
        e.header[0x32]=std::uint8_t(order>>8);e.header[0x33]=std::uint8_t(order);e.header[7]=std::uint8_t(area);
        e.header[2]=std::uint8_t(x);e.header[3]=std::uint8_t(y);e.header[4]=2;e.header[5]=3;e.header[1]=std::uint8_t(x);return e;
    };
    // Events: town (order 5), hidden, dungeon, untagged, town (order 1, character), town (order 5).
    std::vector<FieldEvent> local{event(2,0x120,5,1,10,20),event(2,0x121,0,1,1,1),event(3,0x122,2,1,30,40),
        event(0,0,0,1,0,0),event(2,0x123,1,0,0,0),event(2,0x124,5,1,50,60)};
    local[4].header[1]=77;
    const auto appears=[](const FieldEvent& e){return e.header[0x31]!=0x21;};
    const auto chara=[](const FieldEvent& e)->std::optional<std::array<int,2>>{if(e.id()==77)return std::array<int,2>{0x305,0x406};return std::nullopt;};
    ImagePixels image{512,512,std::vector<std::uint8_t>(512*512*4)};
    auto m=fieldWorldMap(local,appears,chara,{64,64},image);
    check(m.places.size()==4,"World map keeps appearing tagged events only");
    check(m.places[0].kind==2&&m.places[0].message==0x120&&m.places[0].x==10&&m.places[0].y==20&&m.places[0].width==2&&m.places[0].height==3,"Area place record");
    check(m.places[2].x==5&&m.places[2].y==6&&m.places[2].width==1&&m.places[2].height==1,"Character place: GetAfterPosition cell, 1x1");
    check(m.tab==0&&m.list==std::vector<int>{2,0,3}&&m.selection==-1,"Town list sorted by order<<8|record");
    m.createList(1);check(m.list==std::vector<int>{1},"Dungeon list");
    m.createList(0);
    const auto p=m.point(10,20);
    check(p[0]==std::fma(0.75f,std::fma(476.0f/64.0f,10.0f,18.0f),0.0f)&&p[1]==std::fma(0.75f,std::fma(476.0f/64.0f,20.0f,18.0f),0.0f),"Place point: 384/texture scale, 18-pixel border");
    std::vector<int> sounds;const auto se=[&](int id){sounds.push_back(id);};
    // At zoom 1 every target clamps to 0.
    check(!m.step(0x80000U,se)&&m.selection==0&&m.target==std::array<float,2>{0.f,0.f},"Down highlights and centres (clamped)");
    // Zoom in twice about the centre: 1 -> 2, view keeps the centre point.
    m.step(0x200U,se);m.step(0x200U,se);
    check(m.zoom==std::array<float,2>{2.f,2.f}&&m.view==std::array<float,2>{-192.f,-192.f},"Zoom about the view centre");
    m.step(0x20000U,se);check(m.selection==0,"Up stops at the first item");
    m.step(0x80000U,se);check(m.selection==1&&m.highlighted()==0,"Second item is record 0");
    const float sx=384.0f/512.0f*2.0f,expected=std::min(0.0f,std::max((192.0f-std::fma(std::fma(476.0f/64.0f,10.0f,18.0f),sx,-192.0f))+-192.0f,-384.0f));
    check(m.target[0]==expected,"List event 2 target");
    // MoveValue steps: clamp(|d|*0.25, 8, 32) * zoom.
    const float before=m.view[0];m.step(0,se);
    const float d=std::fabs(m.target[0]-before),step=std::max(8.0f,std::min(d*0.25f,32.0f))*2.0f;
    check(m.view[0]==(step<=d?(m.target[0]>before?before+step:before-step):m.target[0]),"Easing step");
    for(int i=0;i<64;++i)m.step(0,se);
    check(m.view==m.target,"Easing settles on the target");
    check(fieldMoveValue(0.f,5.f,8.f)==5.f&&fieldMoveValue(0.f,-20.f,8.f)==-8.f&&fieldMoveValue(3.f,3.f,8.f)==3.f,"MoveValue");
    m.step(0x40000U,se);check(m.tab==1&&m.list==std::vector<int>{1}&&m.selection==0,"Dungeon tab keeps a clamped highlight");
    check(sounds.empty()&&m.step(0x400000U,se)&&sounds==std::vector<int>{1},"Cancel closes with SE 1");
    rejects([&]{fieldWorldMap(local,appears,[](const FieldEvent&)->std::optional<std::array<int,2>>{return std::nullopt;},{64,64},image);},"Place without its character");
    rejects([&]{fieldWorldMap(local,appears,chara,{0,64},image);},"World map without map size");
}
// FFOracle tools/worldmap_oracle.py: ExecWorldMap run on the original ARM code (vectors from
// tests/fixtures/worldmap_vectors.json of FFOracle 0.43.18): centring and easing, float for float.
void worldMapArmVectors() {
    struct Vector {bool center;int tab,item,count;std::array<int,2> map;std::array<std::uint32_t,2> view,zoom,target,outView,outTarget;std::vector<std::array<int,3>> places;};
    const std::vector<Vector> vectors{
        {true,1,3,8,{128,200},{0xc3cdcc67U,0xc46078ffU},{0x40300000U,0x3f800000U},{0xc46007d7U,0xc43d0c6aU},{0xc3cdcc67U,0xc46078ffU},{0xc41af260U,0x00000000U},{{3,48,47},{3,47,24},{3,23,137},{2,101,115},{2,3,135},{2,48,61},{2,118,83},{2,59,163}}},
        {true,0,3,11,{200,100},{0xc2e48aaaU,0xc437894dU},{0x40000000U,0x3fc00000U},{0xc44a9fffU,0xc3d67092U},{0xc2e48aaaU,0xc437894dU},{0xc39755c4U,0xc3400000U},{{2,38,66},{3,148,88},{2,134,71},{2,131,71},{3,97,78},{3,36,69},{3,127,25},{2,1,77},{2,11,66},{2,23,88},{2,117,52}}},
        {true,1,0,2,{32,128},{0xc45efa33U,0xc316e3d1U},{0x3fc00000U,0x3fc00000U},{0xc337eda3U,0xc3bf39afU},{0xc45efa33U,0xc316e3d1U},{0x00000000U,0xc3400000U},{{3,1,92},{2,7,107}}},
        {true,0,10,11,{200,32},{0xc2d4e5b7U,0xc3974f1bU},{0x3f800000U,0x3fc00000U},{0xc2eca704U,0xc35bb801U},{0xc2d4e5b7U,0xc3974f1bU},{0x00000000U,0xc3400000U},{{2,21,8},{3,106,21},{2,92,17},{2,186,8},{2,67,10},{3,37,7},{3,93,15},{3,42,11},{2,8,25},{2,193,24},{2,51,26}}},
        {true,1,1,2,{200,64},{0x419ee6e3U,0xc403bd50U},{0x40300000U,0x40300000U},{0xc22533e1U,0xc1e025edU},{0x419ee6e3U,0xc403bd50U},{0xc37c8d20U,0xc3369a00U},{{3,75,31},{3,83,22}}},
        {true,1,0,9,{255,64},{0xc44899c4U,0xc2667f3eU},{0x40600000U,0x40300000U},{0xc42ec5d0U,0xc44cae03U},{0xc44899c4U,0xc2667f3eU},{0xc3415998U,0xc40d8640U},{{3,69,47},{2,132,29},{2,57,35},{2,251,9},{2,232,5},{3,64,54},{2,72,24},{2,187,3},{2,159,59}}},
        {true,1,2,3,{100,100},{0xc3648195U,0xc43333bfU},{0x3f000000U,0x40300000U},{0xc3b0861fU,0xc42116b0U},{0xc3648195U,0xc43333bfU},{0x00000000U,0xc41b2d48U},{{2,8,8},{3,57,65},{3,20,79}}},
        {true,0,1,9,{128,32},{0xc42919d9U,0xc3c9747aU},{0x3f000000U,0x3f800000U},{0xc3c49869U,0xc2d45c81U},{0xc42919d9U,0xc3c9747aU},{0x00000000U,0x00000000U},{{3,23,13},{3,108,23},{2,24,5},{2,64,21},{3,39,18},{3,125,3},{2,35,21},{2,54,0},{3,85,4}}},
        {true,1,0,5,{100,32},{0xc3f4b469U,0xc3f08c92U},{0x3f000000U,0x3fc00000U},{0xc4147d46U,0xc44ed5c0U},{0xc3f4b469U,0xc3f08c92U},{0x00000000U,0xc3400000U},{{3,31,22},{2,32,18},{3,16,16},{2,3,18},{2,49,10}}},
        {true,0,0,7,{128,32},{0xc3767ef0U,0xc4379edeU},{0x40000000U,0x3fc00000U},{0xc3c71b01U,0xc434c8fdU},{0xc3767ef0U,0xc4379edeU},{0xc2688000U,0x00000000U},{{2,40,9},{2,126,14},{3,34,9},{3,49,15},{2,116,23},{2,37,4},{3,12,7}}},
        {false,1,4,10,{32,32},{0x41f0ceb2U,0xc2179691U},{0x3fc00000U,0x40300000U},{0xc303b906U,0xc3c6b19aU},{0xc18f314eU,0xc2cccdf0U},{0xc303b906U,0xc3c6b19aU},{{2,6,18},{2,0,13},{2,24,25},{2,12,17},{2,21,0},{2,15,6},{2,31,11},{2,12,8},{3,25,26},{2,19,1}}},
        {false,0,0,2,{32,32},{0xc442f7e1U,0xc30ab8c7U},{0x40300000U,0x3f000000U},{0xc44c6535U,0xc4380164U},{0xc4280000U,0x00000000U},{0xc4280000U,0x00000000U},{{2,15,0},{3,29,8}}},
        {false,0,0,8,{255,128},{0xc2f9228dU,0xc394ef2aU},{0x40600000U,0x3fc00000U},{0xc424e755U,0xc3eadf5fU},{0xc36c9146U,0xc3400000U},{0xc424e755U,0xc3400000U},{{2,12,26},{2,246,65},{3,107,125},{2,250,17},{2,143,18},{2,191,4},{3,114,63},{2,72,94}}},
        {false,1,1,2,{200,32},{0xc3e969e9U,0xc38b9b12U},{0x40300000U,0x3f000000U},{0xc29deb05U,0xc1a07e27U},{0xc3bd69e9U,0x00000000U},{0xc29deb05U,0x00000000U},{{2,29,16},{3,188,29}}},
        {false,1,3,5,{32,100},{0xc449859cU,0xc266e684U},{0x3fc00000U,0x40300000U},{0xc45c94bdU,0xc438eb00U},{0xc3400000U,0xc311b9a1U},{0xc3400000U,0xc4280000U},{{2,12,66},{3,28,63},{3,16,25},{3,12,27},{2,20,26}}},
        {false,1,6,7,{64,128},{0x414cd572U,0xc429e2efU},{0x3fc00000U,0x3fc00000U},{0xc3f0ae8dU,0xc2023ae3U},{0xc20ccaa4U,0xc3400000U},{0xc3400000U,0xc2023ae3U},{{3,40,115},{2,4,71},{2,35,90},{2,17,103},{2,34,60},{2,6,29},{2,47,19}}},
        {false,1,0,9,{200,255},{0xc3f7a2c8U,0xc3db59f3U},{0x3f800000U,0x3f800000U},{0xc1cc8dfbU,0xc4360e79U},{0x00000000U,0x00000000U},{0x00000000U,0x00000000U},{{2,179,231},{2,184,99},{3,50,160},{3,145,167},{3,83,166},{2,164,236},{2,62,230},{2,137,250},{3,4,89}}},
        {false,1,0,1,{200,100},{0xc3b662cdU,0xc31491aaU},{0x40300000U,0x40000000U},{0xc3e6a701U,0xc15e03aaU},{0xc3d791b1U,0xc2a92354U},{0xc3e6a701U,0xc15e03aaU},{{2,51,23}}},
        {false,1,5,6,{255,100},{0xc3781f5eU,0xc3f33829U},{0x3f800000U,0x3f800000U},{0xc3bb0f2cU,0xc3ea4dbbU},{0x00000000U,0x00000000U},{0x00000000U,0x00000000U},{{2,103,72},{2,131,63},{2,30,97},{2,157,13},{2,113,51},{2,50,82}}},
        {false,0,0,11,{200,200},{0xc2b14056U,0x4235e503U},{0x3f000000U,0x3fc00000U},{0xc301ed98U,0xc457fd48U},{0x00000000U,0x00000000U},{0x00000000U,0xc3400000U},{{2,40,98},{2,126,138},{2,126,107},{3,79,93},{3,167,69},{3,183,191},{2,197,62},{2,40,104},{3,80,191},{2,185,81},{2,184,122}}},
    };
    const auto real=[](std::uint32_t bits){float f;std::memcpy(&f,&bits,4);return f;};
    const auto pair=[&](std::array<std::uint32_t,2> b){return std::array<float,2>{real(b[0]),real(b[1])};};
    for(const auto& v:vectors) {
        FieldWorldMap m;m.mapSize=v.map;m.image=ImagePixels{512,512,{}};m.tab=v.tab;
        for(const auto& p:v.places){FieldWorldMapPlace place;place.kind=p[0];place.x=p[1];place.y=p[2];m.places.push_back(place);}
        m.view=pair(v.view);m.zoom=pair(v.zoom);m.target=pair(v.target);
        if(v.center)m.center(v.item);else m.ease();
        check(m.view==pair(v.outView)&&m.target==pair(v.outTarget),"World Map arithmetic differs from the original ARM ExecWorldMap");
    }
}
int main() {
    try {
        randomJump();learnAbility();entryList();paletteUpdate();mergeParty();menus();fieldEnd();movePlayer();entrySaveChunk();
        scriptTimer();quietOps();fieldEndMode();worldMap();worldMapArmVectors();
        std::cout<<"Field owner ops 0x06 0x0d 0x14 0x16 0x1a 0x28 0x29 0x40 0x52 0x53 0x54 0x55 0x6f 0xaa 0xab: OK\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<"\n";return 1;
    }
}
