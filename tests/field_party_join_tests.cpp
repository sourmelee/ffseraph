#include "field_party_join_replay.h"
#include "field_actors.h"
#include <iostream>
using namespace seraph;
using party_join_test::require;
using party_join_test::member;
using party_join_test::event;
using party_join_test::word;
namespace {
struct Party {
    std::array<std::array<int,8>,3> tables{};unsigned side=0;
    std::array<std::optional<MemberStatusImage>,24> members;std::vector<int> controls;
    Party() {for(auto& table:tables) table.fill(-1);}
    FieldPartyTable owner() {return {[this]() -> std::array<int,8>& {return tables[side];},[this](int id)->MemberStatusImage*{return id>=0 && id<int(members.size()) && members[unsigned(id)]?&*members[unsigned(id)]:nullptr;},[this](int slot){controls.push_back(slot);}};}
};
void addFallbackForceAndValue() {
    Party p;p.tables[0]={2,-1,3,-1,-1,-1,-1,-1};p.members[2]=member(30,0,8);p.members[3]=member(12,0,9);p.members[4]=member(18,0,42);p.members[5]=member(27,0,73);
    auto owner=p.owner();fieldPartyMember(owner,2,{4,1,99,2});
    require(p.tables[0]==std::array<int,8>{2,4,3,-1,-1,-1,-1,-1} && p.members[4]->view().i32(0x134)==42,"Occupied requested slot must fall back and retain own member value");
    const auto displaced=p.members[3]->words;fieldPartyMember(owner,7,{5,1,-17,2});
    require(p.tables[0]==std::array<int,8>{2,4,5,-1,-1,-1,-1,-1} && p.members[5]->view().i32(0x134)==-17 && p.members[3]->words==displaced,"Forced replacement lost value or changed displaced record");
    require(p.controls.empty(),"Adding after current control unexpectedly changed player");
}
void duplicateAndAwayRepair() {
    Party p;p.tables[0]={2,5,6,-1,-1,-1,-1,-1};p.members[2]=member(0,0x80002081,12);p.members[5]=member(0,0x10000002,14);p.members[6]=member(9,0x41,17);p.members[7]=member(0,0xc0,8);
    const auto excluded=p.members[7]->words;auto owner=p.owner();fieldPartyMember(owner,7,{2,1,99,2});
    require(p.tables[0]==std::array<int,8>{2,5,6,-1,-1,-1,-1,-1} && p.members[2]->view().i32(0x134)==12 && p.controls.empty(),"Duplicate character was moved or rewritten");
    require(p.members[2]->view().i32(0x118)==1 && p.members[2]->view().u32(0x120)==0x80002001 && p.members[5]->view().i32(0x118)==1 && p.members[5]->view().u32(0x120)==0x10000002 && p.members[6]->view().u32(0x120)==1,"Duplicate path did not repair all party slots while preserving unrelated status bits");
    require(p.members[7]->words==excluded,"Away repair touched an absent member");
    p.members[5]->view().put32(0x118,0);fieldPartyMember(owner,1,{22,0,3,0});
    require(p.members[5]->view().i32(0x118)==0,"Away repaired zero HP without any KO/Stone member");
}
void removalControlOrder() {
    Party p;p.tables[0]={3,8,9,-1,-1,-1,-1,-1};p.members[3]=member(0,0x80,4);p.members[8]=member(0,0xc1,6);p.members[9]=member(0,0,7);const auto removed=p.members[3]->words;
    auto owner=p.owner();bool controlBeforeRepair=false;owner.setControlMember=[&](int slot){p.controls.push_back(slot);controlBeforeRepair=p.tables[0][0]==-1 && slot==1 && p.members[8]->view().i32(0x118)==0 && p.members[8]->view().u32(0x120)==0xc1;};
    fieldPartyMember(owner,1,{3,0,8,7});
    require(controlBeforeRepair && p.controls==std::vector<int>{1},"Removal control callback must follow table mutation and precede Away repair");
    require(p.members[3]->words==removed && p.members[8]->view().i32(0x118)==1 && p.members[8]->view().u32(0x120)==1 && p.members[9]->view().i32(0x118)==1,"Removal repair affected removed member or missed remaining party");
    p.tables[0]={-1,-1,9,-1,-1,-1,-1,-1};owner=p.owner();fieldPartyMember(owner,1,{9,0,0,0});
    require(p.tables[0]==std::array<int,8>{-1,-1,-1,-1,-1,-1,-1,-1} && p.controls==std::vector<int>{1},"Removing final member from slot2 must use empty-party control position0 without a callback");
    p.tables[0][0]=9;fieldPartyMember(owner,1,{9,0,0,0});require(p.controls==std::vector<int>{1,0},"Removing final slot0 must call control position0");
}
void fullPartyAndNullRecords() {
    Party p;p.tables[0]={0,1,2,3,4,5,6,7};p.members[2]=member(0,0x80,8);p.members[9]=member(5,0,11);const auto incoming=p.members[9]->words;auto owner=p.owner();
    fieldPartyMember(owner,1,{9,1,88,0});require(p.tables[0]==std::array<int,8>{0,1,2,3,4,5,6,7} && p.members[9]->words==incoming && p.members[2]->view().i32(0x118)==1,"Full-party failed addition changed membership or skipped Away");
    p.tables[0].fill(-1);fieldPartyMember(owner,0,{18,1,23,0});
    require(p.tables[0][0]==18 && !p.members[18] && p.controls==std::vector<int>{0} && owner.diagnostics==0,"Null persistent record must retain party ID without fabricating member state");
    fieldPartyMember(owner,0,{32,0,7,0});require(owner.diagnostics==1 && p.tables[0][0]==18,"Invalid retained-value member must report original diagnostic");
}
void ownershipAndAcknowledgement() {
    FieldBanks banks(0);FieldMachine vm({event({0x18,1,0,3,1,7,0})},10);Party p;p.members[3]=member(12,0,4);auto owner=p.owner();
    require(vm.step(banks)==FieldOutcome::service,"Party-member service missing");bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}
    require(refused && vm.location().block==0 && vm.service(),"Generic party-member acknowledgement skipped mutation");
    const auto tables=p.tables;const auto image=p.members[3]->words;
    for(unsigned missing=0;missing<3;++missing) {
        auto incomplete=owner;if(missing==0) incomplete.slots={};if(missing==1) incomplete.member={};if(missing==2) incomplete.setControlMember={};refused=false;
        try{vm.applyPartyMemberService(incomplete);}catch(const Unsupported&){refused=true;}
        require(refused && p.tables==tables && p.members[3]->words==image && p.controls.empty() && vm.service() && vm.location().block==0,"Missing party owner partially mutated state or advanced PC");
    }
    vm.applyPartyMemberService(owner);require(p.tables[0][0]==3 && p.members[3]->view().i32(0x134)==7 && vm.location().block==1 && !vm.service() && !vm.waiting(),"Owned party-member continuation missing");
}
void throwingIncomingOwner() {
    FieldBanks banks(0);FieldMachine vm({event({0x18,1,0,3,1,7,0})},10);Party p;auto owner=p.owner();
    owner.member=[](int)->MemberStatusImage* {throw Unsupported("Persistent member owner unavailable");};
    require(vm.step(banks)==FieldOutcome::service,"Throwing-owner party request missing");
    const auto before=p.tables;bool refused=false;
    try{vm.applyPartyMemberService(owner);}catch(const Unsupported&){refused=true;}
    require(refused && p.tables==before && p.controls.empty() && vm.service() && vm.location().block==0,
        "Missing incoming persistent owner inserted the ID before its unsupported boundary");
    // Supplying the real owner must still perform the insertion and value write;
    // a premature slot store would make this retry take the duplicate no-op path.
    p.members[3]=member(12,0,4);owner=p.owner();vm.applyPartyMemberService(owner);
    require(p.tables[0][0]==3 && p.members[3]->view().i32(0x134)==7 && p.controls==std::vector<int>{0} && !vm.service(),
        "Incoming owner retry lost its original value/control mutation");
}
void operandMaskAndScratch() {
    FieldBanks banks(0);banks.setVariable(2,255,5);banks.setVariable(2,254,word(0x80000000U));banks.setVariable(2,253,-123);banks.setVariable(2,252,2);
    FieldMachine vm({event({0x18,3,15,255,254,253,252})},10);party_join_test::seedScratch(vm);Party p;p.members[5]=member(7,0,80);auto owner=p.owner();
    require(vm.step(banks)==FieldOutcome::service && vm.service()->arguments==std::vector<std::int32_t>{3,5,word(0x80000000U),-123,2},"Unsigned packet bytes or signed bank2 values decoded incorrectly");
    vm.applyPartyMemberService(owner);
    require(vm.scriptWork()==std::array<std::int32_t,10>{5,word(0x80000000U),-123,2,0,0,0,0,0,0} && p.tables[0][2]==5 && p.members[5]->view().i32(0x134)==-123 && p.controls==std::vector<int>{2},"Resolved scratch clearing or signed/nonzero add semantics differ");
    FieldMachine retain({event({0x18,0,0,6,1,99,7})},10);p.members[6]=member(3,0,42);retain.step(banks);retain.applyPartyMemberService(owner);
    require(retain.scriptWork()==std::array<std::int32_t,10>{6,1,99,7,0,0,0,0,0,0} && p.tables[0][0]==6 && p.members[6]->view().i32(0x134)==42,"Scratch was overwritten by value retention or selected empty slot");
}
void truncatedAndUnsupportedPackets() {
    FieldBanks banks(0);const std::vector<std::uint8_t> packet{0x18,1,0,3,1,7,0};
    for(unsigned size=1;size<packet.size();++size) {
        auto shortPacket=packet;shortPacket.resize(size);FieldMachine vm({event(shortPacket)},10);party_join_test::seedScratch(vm);const auto before=vm.scriptWork();bool refused=false;
        try{vm.step(banks);}catch(const std::exception&){refused=true;}
        require(refused && vm.location().block==0 && !vm.service() && vm.scriptWork()==before,"Truncated party-member packet changed PC or scratch");
    }
    {   // 0x14 is owned since 0.1.308 and 0x17 SetPartyLineup since 0.1.219: both reach their services.
        FieldMachine vm({event({0x14,1,3})},10);vm.step(banks);
        require(vm.service() && vm.service()->opcode==0x14 && vm.service()->arguments==std::vector<std::int32_t>{3} && vm.location().block==0,"SetPartyFormation did not request its service");
        FieldMachine truncated({event({0x14,2,3})},10);bool refused=false;try{truncated.step(banks);}catch(const std::exception&){refused=true;}
        require(refused && truncated.location().block==0 && !truncated.service(),"Truncated entry list was acknowledged");
        FieldMachine lineup({event({0x17,0,0,1,0,2,0,3,0,4,0})},10);lineup.step(banks);
        require(lineup.service() && lineup.service()->opcode==0x17 && lineup.location().block==0,"Owned SetPartyLineup did not request its service");
    }
}
void dispatcherAndInactiveSide() {
    Bytes constants{std::vector<std::uint8_t>(512)};FieldSceneServices services(constants);FieldBanks banks(0);FieldEventLoop loop({event({0x18,1,0,6,1,7,0})});
    const auto pending=loop.tick(banks,{},services);require(pending.service && pending.service->opcode==0x18 && pending.service->location.block==0 && loop.rootCount()==1,"Dispatcher skipped unowned party-member request");
    Party p;p.side=2;p.tables[0][4]=8;p.tables[1][3]=9;p.members[6]=member(0,0x80,4);const auto before=p.tables;services.partyTable=p.owner();
    const auto done=loop.tick(banks,{},services);require(!done.service && loop.rootCount()==0 && p.tables[2][0]==6 && p.members[6]->view().i32(0x118)==1 && p.members[6]->view().i32(0x134)==7,"Dispatcher did not join and repair through active-side ownership");
    require(p.tables[0]==before[0] && p.tables[1]==before[1] && p.controls==std::vector<int>{0},"Dispatcher touched inactive sides or lost control hook");
    require(loop.trace().size()==2 && loop.trace()[0].block==0 && loop.trace()[1].block==1,"Party-member dispatcher inserted a yield");
}
void postServiceAppearance() {
    using A=FieldActor;
    for(const bool observed:{false,true}) {
        Bytes constants{std::vector<std::uint8_t>(512)};FieldBanks banks(0);unsigned draws=0;
        FieldResources resources([](const std::string&,int,int)->FieldImage {return {{1,1,{255,255,255,255}},{},{},{}};});
        FieldActorServices actorServices;
        actorServices.command=[](A& a,int command){require(command==0xb,"Unexpected appearance command");a[A::duration]=0;};
        actorServices.random=[&](int n){require(n==0,"Unexpected appearance random bound");++draws;return 0;};
        FieldActors actors(constants,resources,actorServices);auto& actor=actors.at(0);actor[A::id]=2;actor[A::state]=5;actor[A::flags]=0;
        FieldEvent npc{};npc.header[1]=2;npc.header[9]=1;npc.header[12]=50;npc.header[13]=1;
        auto root=event({0x18,1,0,6,1,7,0});root.commands={{100,{0x18,1,0,6,1,7,0}},{107,{0x21,2,0}},{110,{0x57}}};
        // Observer bits are retained across map loads. The injected control hook
        // opens a flag condition solely to make this refresh observable without
        // claiming implementation of the still-pending member condition family.
        FieldEventLoop loop({root,npc},&actors,nullptr,observed?16:0);FieldSceneServices scene(constants);Party p;p.members[6]=member(9,0,3);
        scene.partyTable=p.owner();scene.partyTable->setControlMember=[&](int slot){p.controls.push_back(slot);banks.setFlag(0,50,true);};
        const auto done=loop.tick(banks,{},scene);
        require(!done.service && loop.rootCount()==0 && p.tables[0][0]==6 && p.controls==std::vector<int>{0},"Observed party service did not complete");
        require(draws==(observed?1U:0U) && actor[A::state]==(observed?2:5) && bool(actor[A::flags]&0x4000)==observed,
            "Party appearance refresh ignored its observer bit or ran before the mutation");
        require(!(actor[A::flags]&0x400),
            "Party appearance refresh ran after the following explicit hide instruction");
        require(resources.palette.targets.actors[0].active==observed,
            "Palette eligibility must follow the enabled bit after party appearance refresh");
    }
    FieldBanks banks(0);FieldMachine vm({event({0x18,1,0,6,1,7,0})},10);Party p;p.members[6]=member(0,0xc0,3);auto owner=p.owner();
    require(vm.step(banks)==FieldOutcome::service,"Pre-PC appearance request missing");bool refused=false,observedAfterRepair=false;
    try {
        vm.applyPartyMemberService(owner,[&] {
            observedAfterRepair=p.tables[0][0]==6 && p.members[6]->view().i32(0x118)==1 && p.members[6]->view().u32(0x120)==0;
            require(vm.location().block==0 && vm.service(),"Appearance refresh ran after PC advance");
            throw Unsupported("Field member appearance remains unsupported");
        });
    } catch(const Unsupported&) {refused=true;}
    require(refused && observedAfterRepair && vm.location().block==0 && vm.service() && p.controls==std::vector<int>{0},
        "Unsupported appearance lost the precise post-mutation/pre-PC boundary");
}
}
int main(int argc,char** argv) {
    unsigned groups=0,failures=0,records=0,entries=0;
    const std::pair<const char*,void(*)()> tests[]{{"add/fallback/force/value",addFallbackForceAndValue},{"duplicate/Away repair",duplicateAndAwayRepair},{"remove/control ordering",removalControlOrder},{"full party/null members",fullPartyAndNullRecords},{"ownership/no acknowledgement",ownershipAndAcknowledgement},{"throwing incoming owner",throwingIncomingOwner},{"operand mask/scratch",operandMaskAndScratch},{"truncated/pending packets",truncatedAndUnsupportedPackets},{"dispatcher/inactive sides",dispatcherAndInactiveSide},{"post-service appearance",postServiceAppearance}};
    for(const auto& test:tests) try{test.second();++groups;}catch(const std::exception& e){++failures;std::cout<<"FAIL "<<test.first<<": "<<e.what()<<'\n';}
    try{require(argc==2,"Expected frozen field-party transport");const auto document=oracle::load(argv[1]);records=party_join_test::replay(document.at("document"));entries=party_join_test::replayEntry(document.at("document"));}
    catch(const std::exception& e){++failures;std::cout<<"FAIL complete portable replay: "<<e.what()<<'\n';}
    std::cout<<groups<<" party-member grouped tests, "<<records<<" complete frozen opcode-0x18 records, "<<entries<<" opcode-0x14 records, "<<failures<<" failures (56 opcode-0x17 records remain pending)\n";return failures?1:0;
}
