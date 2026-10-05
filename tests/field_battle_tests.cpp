#include "field_battle_replay.h"
#include "field_effect_player.h"
#include <iostream>
using namespace seraph;
using handover_test::require;
using handover_test::word;
namespace {
int pauseProjections(const oracle::Node& doc) {
    int count=0;
    for(const auto& v:doc.at("vectors").array) if(v.at("family").string()=="pause") {
        const auto& s=v.at("state");const auto& expected=v.at("expect");
        FieldEventMode mode{word(s.at("mode").number()),word(s.at("next_mode").number()),0,word(s.at("next_param").number())};
        FieldEncounterEffect e{word(s.at("efc_type").number()),word(s.at("efc_frame").number()),word(s.at("efc_frames").number())};
        FieldBattleGame g{word(s.at("game_mode").number()),word(s.at("req_mode").number()),word(s.at("return_mode").number()),word(s.at("return_map").number()),std::uint8_t(s.at("req_flag").number()),std::uint8_t(s.at("busy").number())};
        FieldMapChange change;bool owned=s.at("efc").type=='t';std::vector<FieldTrigger> queue;
        for(const auto& t:s.at("triggers").array) queue.push_back({word(t.number()),0});
        int plays=0,execs=0,releases=0,sounds=0,initializes=0,modes=0;FieldBattlePauseServices services;
        services.play=[&](int bank,int id)->std::optional<int>{require(bank==6 && id==(e.kind==3?45:44),"Pause effect arguments");++plays;const auto& p=s.at("play");return p.type=='n'?std::nullopt:std::optional<int>(word(p.number()));};
        services.execute=[&]{++execs;};services.release=[&]{++releases;};services.initializeEvents=[&]{++initializes;};
        services.sound=[&](int id){require(id==8,"Pause sound id");++sounds;};services.modeChange=[&](int id){require(id==3,"Pause return mode");++modes;};
        fieldBattlePause(mode,e,g,word(s.at("map_id").number()),owned,change,queue,services);
        require(mode.next==word(expected.at("next_mode").number()) && mode.nextParameter==word(expected.at("next_param").number()),"Pause next mode/parameter");
        require(e.elapsed==word(expected.at("efc_frame").number()) && e.duration==word(expected.at("efc_frames").number()) && owned==(expected.at("efc").type!='n'),"Pause duration/controller pointer");
        require(g.requested==word(expected.at("req_mode").number()) && g.requestFlag==expected.at("req_flag").number() && g.returnMode==word(expected.at("return_mode").number()) && g.returnMap==word(expected.at("return_map").number()) && g.encounterBusy==expected.at("busy").number(),"Pause game ownership");
        require(queue.size()==expected.at("triggers").array.size(),"Pause trigger queue size");for(unsigned i=0;i<queue.size();++i) require(queue[i].type==word(expected.at("triggers").at(i).number()) && queue[i].parameter==0,"Pause trigger order");
        const auto& mc=expected.at("map_change");require(change.load.has_value()==(mc.type!='n'),"Pause map request pointer");if(change.load) for(unsigned i=0;i<6;++i) require((*change.load)[i]==word(mc.at(i).number()),"Pause reload request words");
        const auto hookCount=[&](const char* name){return std::count_if(expected.at("hooks").array.begin(),expected.at("hooks").array.end(),[&](const auto& h){return h.at(0).string()==name;});};
        require(plays==hookCount("BattleClass::EffectPlay") && execs==hookCount("MtxEfcCtrl::Exec") && releases==hookCount("GetEfcManager") && sounds==hookCount("SoundCtrlClass::ReserveSE2") && initializes==hookCount("MtxEfcEventCtrl::Initialize") && modes==hookCount("GameClass::ModeChange"),"Pause helper gates");
        ++count;
    }
    require(count==60,"Pause projection count");return count; // Full intrusive-link/x19 snapshots remain pending.
}
void ownership(const std::filesystem::path& root) {
    FieldEffectPlayer effects(root,1);const auto free=effects.runtime->controllerPool.free.size(),animations=effects.runtime->animationPool.free.size();
    const int id=effects.playEncounter(6,45);require(id>=0,"Retail encounter effect allocation");auto& c=effects.runtime->controllers.at(std::size_t(id));
    require(c.duration==32 && c.keys.size()==7 && c.autoRelease==0 && c.active==1 && c.externallyDriven,"Actual encounter effect45 controller");
    for(int i=0;i<32;++i) {effects.runtime->advance([](int,int){throw std::runtime_error("Encounter produced a field script trigger");});require(c.elapsed==float(i),"Controlled effect double-ticked by field tail");effects.runtime->executeControlled(id);}
    require(c.elapsed==32 && c.data && effects.runtime->active.size()==1,"Encounter controller releases only at pause completion");
    const auto textures=effects.runtime->textureReferences.size();require(textures==2,"Two actual ANM3/4 bindings retain texture references");
    effects.runtime->releaseControlled(id);require(effects.runtime->active.empty() && effects.runtime->controllerPool.free.size()==free && effects.runtime->animationPool.free.size()==animations && effects.runtime->textureReferences.size()==textures && !c.data,"Encounter controller/animation release preserves texture manager references");
}
void protocol(const std::filesystem::path& root) {
    const auto c=Bytes::load(root/"field_constant.dat"),form=Bytes::load(root/"form.bin");FieldBanks b(0);BattleEncounter battle;FieldEvent e{};e.header[1]=1;
    e.commands.push_back({406,{0x50,0,0,150,0,0,0,0,0,0,0,0,2,0,0,31,0,0,18,0,0,2}});e.commands.push_back({428,{0x57}});
    FormationSource source{[]{},[]{},[&]()->const Bytes&{return form;}};FieldMachine vm({e},1);FieldEventMode m{0x20000,0x20000};
    require(vm.step(b)==FieldOutcome::service,"Battle service packet");bool refused=false;try {vm.completeService();}catch(const Unsupported&){refused=true;}require(refused,"Generic battle acknowledgement must refuse");
    vm.applyBattleService(battle,b,c,0,1,source,m,9);require(vm.location().block==1 && vm.battleWaiting() && m.next==0x40000 && m.nextParameter==9,"Battle wait kind7/extra/root/PC protocol");
    std::vector<FieldTrigger> q{{8,999}};require(!vm.tickWait(nullptr,&q) && q.size()==1,"Battle wait matches type8 without consuming/parameter filtering");
    battle.setAutoOn(1);battle.party=std::vector<BattleEncounter::PartyRow>{{7,123}};
    std::array<int,10> work;work.fill(-1);const std::array<int,7> p{150,0,0,2,31,18,2};fieldScriptEncounter(battle,p,b,c,0,1,source,work);
    require(battle.autoOn()==0 && battle.party && battle.party->at(0).member==7 && battle.party->at(0).parameter==123,"Auto-off and absent formation party table preserve existing party owner");
}
}
int main(int argc,char** argv) {try {
    require(argc==3,"Expected handover fixture and retail directory");const auto doc=oracle::load(argv[1]);
    const int complete=handover_test::replay(doc.at("document")),projected=pauseProjections(doc.at("document"));ownership(argv[2]);protocol(argv[2]);
    std::cout<<complete<<" complete native handover records; "<<projected<<" pause scalar/helper projections; 2 grouped ownership/protocol cases, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
