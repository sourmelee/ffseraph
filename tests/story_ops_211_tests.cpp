// 0.1.211 contracts: field ops 0x43 (timed oblique) and 0x09 (EquipItem decode), BSC opcodes
// 0xdc / 0xdd SHOW / HIDE and 0xfa / 0xfc EVENT_START_ON / _OFF, and their archived stops.
// Sources: libjniproxy.so_new.c (MoveScript case 0x43 / SetOblique c:126077 / MoveOblique c:125967;
// MoveScript case 9; BattleScriptExec cases 0xdc / 0xdd c:76768, 0xfa / 0xfc c:76943;
// BSC_SetEventStartParam c:103487) and FFOracle (formats/events.md "Oblique, map zoom",
// "Equipping"; ffd/battle/bsc_exec.py set_event_start_param, _show, _selector).
#include "field_view.h"
#include "battle_script_runtime.h"
#include "battle_script_visual.h"
#include "field_runtime.h"
#include "field_party_ops.h"
#include "battle_state.h"
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldEvent event(const std::vector<std::uint8_t>& packet) {
    FieldEvent e{};e.header[1]=1;e.header[7]=1;e.header[8]=4;e.commands={{100,packet},{200,{0x57}}};return e;
}
template<class F> std::string stopped(F&& f) {try{f();}catch(const Unsupported& e){return e.what();}return {};}
}
int main() {
    try {
        {   // FFOracle field_flow_vectors.json: MoveScript 0x39 / 0x3a.
            FieldBanks banks(0);
            FieldMachine withoutMap({event({0x3a,4,0})},1);
            check(stopped([&]{withoutMap.step(banks);})=="Map environment update requires loaded map metadata",
                "The encounter-rate command needs a loaded map");
            banks.map.emplace();
            banks.map->values.fill(91);
            for(const auto& [opcode,value,index]:std::array<std::array<int,3>,2>{{{0x39,228,5},{0x3a,4,0}}}) {
                const auto packet=event({std::uint8_t(opcode),std::uint8_t(value),0});
                const auto message="Unimplemented field opcode "+std::to_string(opcode)+" at event 1 block 0";
                auto expected=banks.map->values;
                FieldMachine retained({packet},1);
                check(fieldLegacyUnsupportedOpcode(message)==unsigned(opcode) &&
                    stopped([&]{retained.step(banks,false,false,false,false,false,false,false,false,opcode);})==message &&
                    banks.map->values==expected,"Archived map-environment stop is retained before any write");
                FieldMachine live({packet},1);
                expected[std::size_t(index)]=value;
                check(live.step(banks)==FieldOutcome::running && live.location().block==1 && !live.waiting() &&
                    banks.map->values==expected && banks.map->scriptEnvironment,
                    "Each map-environment opcode writes only its own reference and advances without waiting");
            }
        }
        {   // SetOblique clamps to field_constant 0x9a..0x9b; MoveOblique is the map-zoom tween on words 12..16.
            Bytes c{std::vector<std::uint8_t>(512)};c.data[0x9a]=10;c.data[0x9b]=80;
            std::array<std::uint32_t,22> w{};w[12]=20;std::vector<FieldTrigger> q;
            fieldSetOblique(w,95,3,c);
            check(w[12]==20 && w[13]==20 && w[14]==80 && w[15]==0 && w[16]==3 && fieldObliqueActive(w),"SetOblique clamps and arms the tween");
            const std::array<std::uint32_t,3> values{40,60,80};
            for(unsigned i=0;i<3;++i) {fieldMoveOblique(w,q);check(w[12]==values[i] && w[15]==i+1,"MoveOblique steps linearly");check(q.size()==(i==2?1U:0U),"oblique is queued on the last step only");}
            check(q[0].type==0x18 && !fieldObliqueActive(w),"The last step queues oblique (0x18)");
            fieldMoveOblique(w,q);check(q.size()==1 && w[12]==80,"A finished tween does not move");
            fieldSetOblique(w,5,0,c);check(w[12]==10 && !fieldObliqueActive(w),"A 0-frame oblique applies at once");
            fieldSetOblique(w,50,-2,c);check(!fieldObliqueActive(w),"A negative frame count never runs");
        }
        {   // Op 0x43 with a wait: wait kind 0x13 until oblique (0x18).
            Bytes c{std::vector<std::uint8_t>(512)};c.data[0x9a]=0;c.data[0x9b]=90;
            FieldBanks banks(0);FieldMachine vm({event({0x43,50,0,4,1})},1);
            check(vm.step(banks)==FieldOutcome::service && vm.service()->opcode==0x43,"Timed oblique raises its service");
            check(vm.service()->arguments==std::vector<std::int32_t>{50,4,1},"Oblique operands: target, frames, wait");
            std::array<std::uint32_t,22> w{};vm.applyObliqueService(w,c);
            check(vm.location().block==1 && vm.waiting() && w[16]==4,"Timed oblique waits");
            std::vector<FieldTrigger> t{{0x21,0},{0x20,0}};check(vm.tickWait(nullptr,&t,nullptr,nullptr,nullptr,{}),"Other triggers do not end the oblique wait");
            t.push_back({0x18,0});check(!vm.tickWait(nullptr,&t,nullptr,nullptr,nullptr,{}) && !vm.waiting(),"oblique ends the wait");
            FieldMachine quick({event({0x43,50,0,4,0})},1);check(quick.step(banks)==FieldOutcome::service,"Timed oblique without a wait");
            quick.applyObliqueService(w,c);check(!quick.waiting() && quick.location().block==1,"No wait byte, no wait");
        }
        {   // Op 0x09 EquipItem [force, slot, mask, member s16, item s16]; mask bits 0 / 1 read bank-2 words.
            FieldBanks banks(0);banks.setVariable(2,7,3);banks.setVariable(2,9,401);
            FieldMachine vm({event({0x09,1,2,0,0,3,0,0x2a})},1);
            check(vm.step(banks)==FieldOutcome::service && vm.service()->opcode==0x09,"EquipItem raises its service");
            check(vm.service()->arguments==std::vector<std::int32_t>{1,2,3,42},"EquipItem direct operands");
            check(stopped([&]{vm.completeService();})=="EquipItem requires the member, bag and equipment owners","An unserviced EquipItem stops");
            std::array<int,4> seen{};vm.applyEquipService([&](bool force,int slot,int member,int item){seen={int(force),slot,member,item};});
            check(seen==std::array<int,4>{1,2,3,42} && vm.location().block==1 && !vm.waiting(),"EquipItem continues without a wait");
            FieldMachine indirect({event({0x09,0,4,3,0,7,0,9})},1);check(indirect.step(banks)==FieldOutcome::service,"Indirect EquipItem");
            check(indirect.service()->arguments==std::vector<std::int32_t>{0,4,3,401},"EquipItem indirect member and item");
            FieldMachine archived({event({0x09,1,2,0,0,3,0,0x2a})},1);
            check(fieldLegacyUnsupportedOpcode("Unimplemented field opcode 9 at event 1 block 0 at event 1 block 0 offset 5")==9,"Archived EquipItem stop is recognised");
            check(stopped([&]{archived.step(banks,false,false,false,false,false,false,false,false,9);})=="Unimplemented field opcode 9 at event 1 block 0","Archived EquipItem stop is retained");
        }
        {   // SHOW / HIDE and EVENT_START_ON / _OFF decode; without their owners the archived stop text remains.
            for(const auto& [op,on]:std::vector<std::pair<std::uint8_t,bool>>{{0xdc,true},{0xdd,false},{0xfa,true},{0xfc,false}}) {
                const Bytes code{{op,1,0xff}};
                State bare;ScriptMachine none(code,0,0,code.data.size());
                check(stopped([&]{none.step(bare);})=="Opcode "+std::to_string(op)+" has not been reconstructed","Unowned SHOW / EVENT_START keeps its stop");
                State s;s.selectedSlot=4;int calls=0,selected=-1;unsigned selector=99;bool flag=!on;
                auto record=[&](int k,unsigned w,bool value){++calls;selected=k;selector=w;flag=value;};
                if(op==0xdc||op==0xdd)s.showActors=record;else s.eventStart=record;
                ScriptMachine vm(code,0,0,code.data.size());const auto step=vm.step(s);
                check(step.next==2 && step.outcome==Outcome::running && calls==1 && selected==4 && selector==1 && flag==on,"SHOW / EVENT_START decode");
            }
            const Bytes revive{{0xfb,1,0xff}};State s;s.showActors=[](int,unsigned,bool){};s.eventStart=[](int,unsigned,bool){};
            ScriptMachine vm(revive,0,0,revive.data.size());
            check(stopped([&]{vm.step(s);})=="Opcode 251 has not been reconstructed","EVENT_START_REVIVE stays guarded");
            const std::string stop="BattleScene retained Native BattleScriptExec retained pc=114875 opcode=250 owner=0 selected=0: Opcode 250 has not been reconstructed: formation 3 from Map 1";
            check(battleScriptEventStartLegacyBoundary(stop) && !battleScriptMoveLegacyBoundary(stop),"Archived EVENT_START stop");
            const std::string reviveStop="BattleScene retained Native BattleScriptExec retained pc=9738 opcode=251 owner=5 selected=5: Opcode 251 has not been reconstructed: formation 50 from Map 405";
            check(battleScriptEventReviveLegacyBoundary(reviveStop)&&!battleScriptEventStartLegacyBoundary(reviveStop)&&
                !battleScriptEventReviveLegacyBoundary(stop),"Archived revival stop leaves the earlier event-start opcodes enabled");
        }
        {   // Selectors: 0 selected, 1 party, 2 enemies, other all thirteen; absent actors are skipped.
            BattleState b;for(unsigned k:{0U,1U,5U,7U,12U})b.actor(k).put8(0,1);
            std::array<BattlePlayerModel,13> models;for(auto& m:models)m.visible=true;
            setBattleScriptActorsShown(b,7,1,false,models);
            check(!models[0].visible && !models[1].visible && models[2].visible && models[5].visible,"HIDE all_party hides present party actors only");
            setBattleScriptActorsShown(b,7,2,false,models);check(!models[5].visible && !models[7].visible && !models[12].visible && models[6].visible,"HIDE enemies");
            setBattleScriptActorsShown(b,7,9,true,models);check(models[0].visible && models[5].visible && models[12].visible,"SHOW everyone");
            setBattleScriptActorsShown(b,1,0,false,models);check(!models[1].visible && models[0].visible,"HIDE the selected actor");
            std::vector<unsigned> waits;b.actor(0).put32(0xc0,0x4);
            const BattleScriptEventStartServices services{[&](unsigned k){waits.push_back(k);}};
            setBattleScriptEventStart(b,7,1,true,false,services);
            check(b.actor(0).u32(0xc0)==0x1000004U && (b.actor(1).u32(0xc0)&0x1000000U) && waits==std::vector<unsigned>{0,1},"EVENT_START_ON sets act bit 24, then SetChrWaitAnim");
            check(!(b.actor(2).u32(0xc0)&0x1000000U),"Absent actors are not touched");
            waits.clear();setBattleScriptEventStart(b,7,1,false,false,services);
            check(b.actor(0).u32(0xc0)==0x4U && waits.size()==2,"EVENT_START_OFF clears act bit 24, then SetChrWaitAnim");
            check(stopped([&]{setBattleScriptEventStart(b,7,1,true,false,{});})=="BSC_SetEventStartParam requires SetChrWaitAnim","EVENT_START needs its wait-animation owner");
        }
        {   // EVENT_START_REVIVE owns only the story-scene status and visual transition.
            BattleState b;
            for(unsigned k:{0U,1U,2U,3U,5U}){
                auto a=b.actor(k);a.put8(0,1);a.put32(0x2c,k==0?7:8);a.put32(0x30,k==1?5:0);
                a.put32(0xb4,k==1?0x44:k==2?0xc4:k==3?4:0x84);
                a.put32(0xb8,0xe0000100);a.put32(0xc0,4);a.put32(0x38,11);
            }
            b.actor(5).put32(0x14,1);
            b.actor(4).put32(0xb4,0x80);
            std::vector<unsigned> calls;
            const BattleScriptEventStartServices services{
                [&](unsigned k){calls.push_back(30+k);},
                [&](unsigned k){calls.push_back(10+k);check(b.actor(k).u32(0xb4)==(k==2?0x44U:4U),"Model sees KO cleared before Stone");},
                [&](unsigned k){calls.push_back(20+k);check(b.actor(k).u32(0xb4)==4,"Palette sees both statuses cleared");}};
            State s;s.selectedSlot=5;
            s.eventStartRevive=[&](int k,unsigned selector){setBattleScriptEventStart(b,k,selector,true,true,services);};
            const Bytes code{{0xfb,1,0xff}};ScriptMachine vm(code,0,0,code.data.size());const auto step=vm.step(s);
            check(step.next==2&&step.outcome==Outcome::running&&calls==std::vector<unsigned>{10,20,30,21,31,12,22,32,33},"EVENT_START_REVIVE advances without yielding and calls the original owners in order");
            check(b.actor(0).u32(0xb8)==0xc0000100&&b.actor(2).u32(0xb8)==0xe0000100,"Revived critical HP uses the strict maximum-HP threshold");
            check(b.actor(0).u32(0x30)==1&&b.actor(1).u32(0x30)==5&&b.actor(2).u32(0x30)==1,"Only KO revival sets HP to one");
            check(b.actor(0).u32(0x38)==11&&b.actor(0).u32(0xc0)==0x1000004&&b.actor(4).u32(0xb4)==0x80,"MP, unrelated action state and absent actors are preserved");
            calls.clear();setBattleScriptEventStart(b,5,0,true,true,services);
            check(calls==std::vector<unsigned>{35}&&b.actor(5).u32(0xb4)==0x84&&b.actor(5).u32(0x30)==0,"Enemy revival only sets the event flag and wait animation");
        }
        {   // 0.1.219: event op 0x17 SetPartyLineup (c:139860): empty slots 0..7, 5 x SetPartyMember, PartyMemberAway.
            std::array<int,8> slots{2,5,-1,7,-1,-1,-1,-1};std::array<std::optional<MemberStatusImage>,24> members;std::vector<int> controls;
            for(int id:{1,2,3,5,7})members[unsigned(id)].emplace();
            members[3]->view().put32(0x120,0x80);members[3]->view().put32(0x118,0); // KO, 0 HP
            FieldPartyTable owner{[&]()->std::array<int,8>&{return slots;},[&](int id)->MemberStatusImage*{return id>=0&&id<24&&members[unsigned(id)]?&*members[unsigned(id)]:nullptr;},[&](int slot){controls.push_back(slot);}};
            fieldPartyLineup(owner,{1,0, 3,1, 1,0, -1,0, -1,0});
            check(slots==std::array<int,8>{1,3,-1,-1,-1,-1,-1,-1},"Lineup empties every slot, then a member listed twice takes only its first slot");
            check(members[1]->view().i32(0x134)==0&&members[3]->view().i32(0x134)==1,"Lineup stores each member's party value");
            check(!(members[3]->view().u32(0x120)&0xc0U)&&members[3]->view().i32(0x118)==1,"PartyMemberAway revives a KO member at 1 HP");
            check(fieldLegacyUnsupportedOpcode("Unimplemented field opcode 23 at event 2 block 105 at event 2 block 105 offset 16332")==0x17,"Archived op 0x17 stop is retained");
        }
        {   // FFOracle field_prog_vectors.json and Map 2011 event 11.
            Bytes constants{std::vector<std::uint8_t>(512)};
            FieldBanks banks(0);FieldSceneServices scene(constants);BattlePersistentState game;
            game.members.try_emplace(3);game.bagSide=1;
            auto grant=event({0x6d,0,7,3});
            grant.commands.insert(grant.commands.begin()+1,{101,{0x0e,0,0,49,3}});
            FieldEventLoop loop({grant});
            check(loop.tick(banks,{},scene).service.has_value(),"Knowledge grants require their persistent owner");
            scene.progression=&game;
            check(!loop.tick(banks,{},scene).service&&loop.rootCount()==0,"LearnJob and LearnMagic finish in the same field pass");
            check(game.learnedJobs==0x80&&game.sharedMagic[1][6]==2&&game.sharedMagic[0][6]==0,
                "Map 2011 grants job 7 and magic 49 only in the active bag");
            const auto run=[&](const std::vector<std::uint8_t>& packet){
                FieldEventLoop vm({event(packet)});check(!vm.tick(banks,{},scene).service,"Progression packet completes");
            };
            run({0x6d,0xdf,0x17,3});check(game.learnedJobs==0x80,"Learning job 23 does nothing");
            game.learnedJobs|=1U<<22;run({0x6d,0xae,22,0});check(game.learnedJobs==0x80,"Forgetting job 22 clears its retail mask bit");
            run({0x6d,0,7,2});run({0x0e,0,0,49,2});
            check(game.learnedJobs==0&&game.sharedMagic[1][6]==0,"Flag bit 0 selects learn versus forget");
            const auto before=game.members.at(3).words;
            run({0x0e,3,0,255,1});check(game.members.at(3).view().u8(0x7b)==128,"Personal magic 255 uses the final bit");
            run({0x0e,3,1,0,1});run({0x0e,3,0,255,0});
            check(game.members.at(3).words==before,"No derived member writes and magic 256 is ignored");
            run({0x0e,3,0xff,0xff,1});
            check(game.members.at(3).view().u8(0x5c)==128,"Signed magic -1 uses bit 7 in the first byte");
            run({0x0e,3,0xff,0xff,0});
            check(game.members.at(3).words==before,"Signed magic forget clears the same bit");
            check(fieldLegacyUnsupportedOpcode("Unimplemented field opcode 109 at event 11 block 5 at event 11 block 5 offset 17009")==0x6d,
                "Archived job-grant stop remains recognizable");
        }
        {   // AddJP frozen FFOracle ARM field_prog_vectors.json, cases 43, 53, 153, 158 and 166.
            Bytes constants{std::vector<std::uint8_t>(512)};
            FieldBanks banks(0);FieldSceneServices scene(constants);BattlePersistentState game;
            const auto run=[&](const std::vector<std::uint8_t>& packet){
                FieldEventLoop vm({event(packet)});
                check(!vm.tick(banks,{},scene).service&&vm.rootCount()==0,
                    "AddJP applies immediately with no pending service or wait");
            };
            FieldEventLoop withoutOwner({event({0x73,0,11,1})});
            check(withoutOwner.tick(banks,{},scene).service.has_value(),"AddJP requires the persistent member owner");
            scene.progression=&game;
            const auto member=[&](int id,int job,int jp){
                auto image=game.members[id].view();
                image.put8(0xbc,job);image.put32(0xc0,jp);image.put32(0x118,600+id);
            };
            const auto jp=[&](int id){return game.members.at(id).view().i32(0xc0);};
            member(11,173,5);run({0x73,0,11,1});
            check(jp(11)==6&&game.members.at(11).view().i32(0x118)==611,"AddJP only updates the member's JP");
            member(4,39,0);banks.setVariable(2,17,4);banks.setVariable(2,22,7);
            run({0x73,0x0c,17,22});check(jp(4)==7,"AddJP reads the selected member and amount from bank 2");
            banks.setVariable(2,22,-100);run({0x73,0x0c,17,22});
            check(jp(4)==0,"AddJP floors a negative result to zero");
            member(10,1,250);run({0x73,0,10,200});check(jp(10)==255,"AddJP caps JP at 255");
            member(5,1,0);run({0x73,0,5,255});check(jp(5)==255,"AddJP reads direct amount 255 as unsigned");
            member(1,0,255);member(3,221,250);member(4,1,0);member(8,23,90);member(23,1,237);
            run({0x73,1,12,5});
            check(jp(1)==255&&jp(3)==255&&jp(4)==5&&jp(8)==95&&jp(23)==242,
                "AddJP applies to eligible members across the full member table, including member 23");
            const auto archived="Unimplemented field opcode 115 at event 0 block 7";
            FieldEventLoop legacy({event({0x73,0,4,5})});
            scene.retainOpcodeBoundary=fieldLegacyUnsupportedOpcode(archived);
            check(scene.retainOpcodeBoundary==0x73&&stopped([&]{legacy.tick(banks,{},scene);}).find("Unimplemented field opcode 115")==0&&jp(4)==5,
                "AddJP preserves the archived pre-write opcode boundary");
        }
        {   // 0.1.249: SetFogColor (0x6e) and the chapter-end save scene (0x51, GetReferenceEtc(4,3)).
            Bytes constants{std::vector<std::uint8_t>(512)};
            FieldBanks banks(0);FieldSceneServices scene(constants);
            std::array<std::uint32_t,22> selection{};selection[0]=0xc0d0ffffU;
            FieldEventLoop withoutOwner({event({0x6e,0xff,0x58,0x81,0x79})});
            check(withoutOwner.tick(banks,{},scene).service.has_value()&&selection[0]==0xc0d0ffffU,"SetFogColor needs the selection work");
            scene.view.selectionWork=&selection;
            FieldEventLoop fog({event({0x6e,0xff,0x58,0x81,0x79})});
            check(!fog.tick(banks,{},scene).service&&fog.rootCount()==0&&selection[0]==0xff588179U,"SetFogColor stores Map 1203's word unchanged");
            const auto archivedFog="Unimplemented field opcode 110 at event 8 block 2 at event 8 block 2 offset 3124";
            scene.retainOpcodeBoundary=fieldLegacyUnsupportedOpcode(archivedFog);selection[0]=1;
            FieldEventLoop legacyFog({event({0x6e,0xff,0x58,0x81,0x79})});
            check(scene.retainOpcodeBoundary==0x6e&&stopped([&]{legacyFog.tick(banks,{},scene);}).find("Unimplemented field opcode 110")==0&&selection[0]==1,
                "Archived SetFogColor stop is retained before the write");
            scene.retainOpcodeBoundary=0;
            scene.eventMode=FieldEventMode{0x20000,0x20000};scene.saveSceneOwned=true;
            FieldEventLoop save({event({0x51})});
            const auto dispatched=save.tick(banks,{},scene);
            check(!dispatched.service&&scene.eventMode->next==0x30005,"Op 0x51 waits for the save scene, mode 0x30005");
            check(fieldLegacyUnsupportedOpcode("Unimplemented field opcode 81 at event 0 block 13 at event 0 block 13 offset 273")==0x51,
                "Archived save-scene stop is recognised");
            check(stopped([&]{fieldReference(banks,11,0,4,3);})==fieldHeldKeyReferenceBoundary,"Save result needs its owner");
            banks.saveSceneResultReference=[]{return 0;};
            check(fieldReference(banks,11,0,4,3)==0,"Save scene result reads the owner (0 after a save)");
        }
        {   // 0.1.249: map-flag selector bit 4 = DAT_00419524[4] = 0x800 (FC+0xdc31), World of Darkness event 8.
            FieldTileMap map;FieldViewServices view;view.map=&map;
            FieldService flags;flags.opcode=0x64;flags.arguments={0x50,0x800};
            map.optionDc33=true;map.scriptFlags=0x200U;
            check(view.apply(flags)&&(map.scriptFlags&0x800U)&&map.optionDc31&&!(map.scriptFlags&0x200U)&&!map.optionDc33,
                "Selectors 4 and 6 set 0x800 and clear 0x200");
            flags.arguments={0x10,0};check(view.apply(flags)&&!(map.scriptFlags&0x800U)&&!map.optionDc31,"Selector 4 clears 0x800");
            flags.arguments={0x02,0x10};check(stopped([&]{view.apply(flags);})==fieldMapFlagsLegacyBoundary,"Selector 1 stays explicit");
            view.retainLegacyOverheadBoundary=true;flags.arguments={0x10,0x800};
            check(stopped([&]{view.apply(flags);})==fieldMapFlagsLegacyBoundary&&!map.optionDc31,"An archived map-flag stop keeps selector 4");
        }
        std::cout<<"Story ops: oblique, equipment, battle visibility, lineup, and scripted job/magic knowledge and JP matched\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
