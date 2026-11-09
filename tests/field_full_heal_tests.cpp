#include "field_full_heal_replay.h"
#include <iostream>
using namespace seraph;
using full_heal_test::require;
using full_heal_test::member;
using full_heal_test::event;
namespace {
struct Party {
    std::array<int,8> ids{{4,7,-1,-1,-1,-1,-1,-1}};
    std::array<std::optional<MemberStatusImage>,8> members;
    std::vector<unsigned> requested;
    FieldPartyMembers owner() {return {[this]{return ids;},[this](unsigned slot)->MemberStatusImage*{requested.push_back(slot);return members.at(slot)?&*members[slot]:nullptr;}};}
};
void maskCapsAndPreservation() {
    Party party;party.members[0]=member(0,20000,17,2000,0xffffffffU);party.members[1]=member(99,0,99,0,0x200000c1U);party.members[2]=member(0,-7,12,-9,0x80);
    auto wanted0=*party.members[0],wanted1=*party.members[1],wanted2=*party.members[2];
    wanted0.view().put32(0x118,9999);wanted0.view().put32(0x11c,999);wanted0.view().put32(0x120,0xffffdf02U);
    wanted1.view().put32(0x118,0);wanted1.view().put32(0x11c,0);wanted1.view().put32(0x120,0x20000000U);
    wanted2.view().put32(0x118,-7);wanted2.view().put32(0x11c,-9);wanted2.view().put32(0x120,0);
    const auto ids=party.ids;fieldFullHeal(party.owner(),-1);
    require(party.members[0]->words==wanted0.words && party.members[1]->words==wanted1.words && party.members[2]->words==wanted2.words,"FullHeal mask/caps/signed maxima or unrelated member words");
    require(party.ids==ids && party.requested==std::vector<unsigned>{0,1,2,3,4,5,6,7},"FullHeal all-slot order or ID preservation");
}
void selection() {
    Party party;party.ids={9,-1,9,7,-1,-1,-1,-1};party.members[0]=member(3,51,2,31,0x20ff);party.members[2]=member(7,71,3,41,0x80);
    const auto duplicate=party.members[2]->words;fieldFullHeal(party.owner(),9);
    require(party.requested==std::vector<unsigned>{0} && party.members[0]->view().i32(0x118)==51 && party.members[2]->words==duplicate,"FullHeal character selector must use first matching slot");
    party.members[0].reset();party.requested.clear();fieldFullHeal(party.owner(),9);
    require(party.requested==std::vector<unsigned>{0} && party.members[2]->words==duplicate,"FullHeal null first duplicate must not search for another member");
    party.requested.clear();fieldFullHeal(party.owner(),100);
    require(party.requested.empty() && party.members[2]->words==duplicate,"Absent character selector mutated a member");
}
void independentSlots() {
    Party party;party.ids.fill(-1);party.members[3]=member(0,120,0,40,0xc0);fieldFullHeal(party.owner(),-1);
    require(party.members[3]->view().i32(0x118)==120 && party.members[3]->view().i32(0x11c)==40 && party.members[3]->view().u32(0x120)==0,"All-slot heal incorrectly filtered members by party ID");
    require(!party.members[0] && !party.members[7],"FullHeal fabricated empty member records");
}
void signedSelectors() {
    for(const auto byte:{0x00,0x7f,0x80,0xfe,0xff}) {
        FieldBanks banks(0);FieldMachine vm({event({0x13,std::uint8_t(byte)})},10);Party party;
        const auto decoded=byte<128?byte:byte-256;party.ids.fill(2);party.ids[5]=decoded;
        party.members[5]=member(0,125,0,33,0x80);
        require(vm.step(banks)==FieldOutcome::service && vm.service()->arguments==std::vector<std::int32_t>{decoded},"FullHeal character byte was not sign-extended");
        vm.applyFullHealService(party.owner());require(party.members[5]->view().i32(0x118)==125 && vm.location().block==1,"Signed selector did not reach persistent member");
    }
}
void ownershipAndAcknowledgement() {
    FieldBanks banks(0);FieldMachine vm({event({0x13,0xff})},10);require(vm.step(banks)==FieldOutcome::service,"FullHeal request");
    bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}
    require(refused && vm.service() && vm.location().block==0,"FullHeal generic acknowledgement skipped ownership");
    Party party;party.members[0]=member(0,40,0,20,0x80);const auto before=party.members[0]->words;
    for(unsigned missing=0;missing<2;++missing) {
        auto owner=party.owner();if(missing==0) owner.ids={};else owner.member={};refused=false;
        try{vm.applyFullHealService(owner);}catch(const Unsupported&){refused=true;}
        require(refused && vm.service() && vm.location().block==0 && party.members[0]->words==before,"Missing FullHeal owner partially mutated state or advanced PC");
    }
    vm.applyFullHealService(party.owner());require(vm.location().block==1 && !vm.service() && !vm.waiting(),"Owned FullHeal continuation missing");
}
void truncatedPacket() {
    FieldBanks banks(0);FieldMachine vm({event({0x13})},10);bool refused=false;
    try{vm.step(banks);}catch(const std::exception&){refused=true;}
    require(refused && vm.location().block==0 && !vm.service(),"Truncated FullHeal packet advanced PC");
}
void dispatcher() {
    Bytes constants{std::vector<std::uint8_t>(512)};FieldSceneServices services(constants);FieldBanks banks(0);FieldEventLoop loop({event({0x13,7})});
    auto pending=loop.tick(banks,{},services);require(pending.service && pending.service->opcode==0x13 && pending.service->location.block==0 && loop.rootCount()==1,"Dispatcher skipped unowned FullHeal");
    Party party;party.members[1]=member(2,45,1,23,0x80);services.partyMembers=party.owner();const auto result=loop.tick(banks,{},services);
    require(!result.service && loop.rootCount()==0 && party.members[1]->view().i32(0x118)==45 && party.members[1]->view().i32(0x11c)==23,"Dispatcher did not heal through persistent ownership and finish the same chain");
    require(loop.trace().size()==2 && loop.trace()[0].block==0 && loop.trace()[1].block==1,"Dispatcher inserted a yield after FullHeal");
}
void borrowedAliases() {
    auto shared=member(1,67,2,34,0xc1);std::array<int,8> ids{{4,4,-1,-1,-1,-1,-1,-1}};unsigned reads=0;
    FieldPartyMembers party{[&]{return ids;},[&](unsigned slot)->MemberStatusImage*{if(slot<2){++reads;return &shared;}return nullptr;}};
    fieldFullHeal(party,-1);require(reads==2 && shared.view().i32(0x118)==67 && shared.view().i32(0x11c)==34 && shared.view().u32(0x120)==0,"Aliased slots lost borrowed member ownership");
    const auto once=shared.words;fieldFullHeal(party,-1);require(shared.words==once,"FullHeal repeat was not idempotent");
}
void conditionSelectorAndSignedMask() {
    Party party;party.ids={255,7,7,-1,-1,-1,-1,-1};
    party.members[0]=member(8,40,3,9,0x40);
    party.members[1]=member(0,41,4,10,0xffffa081U);
    party.members[2]=member(9,42,5,11,0x80);
    const auto duplicate=party.members[2]->words;
    FieldBanks banks(0);banks.setVariable(2,255,7);
    FieldMachine clear({event({0x12,10,255,0x80,0x80})},10);
    require(clear.step(banks)==FieldOutcome::service&&clear.service()->arguments==std::vector<std::int32_t>{10,7,-32640},
        "Condition indirect selector or sign extension");
    clear.applyMemberConditionService(party.owner());
    require(party.members[1]->view().i32(0x118)==1&&party.members[1]->view().u32(0x120)==0x2001U&&
        party.members[2]->words==duplicate&&party.requested==std::vector<unsigned>{1},"Condition repair or first-match selection");
    FieldMachine set({event({0x12,12,255,0,0x80})},10);
    require(set.step(banks)==FieldOutcome::service,"Condition direct selector request");
    set.applyMemberConditionService(party.owner());
    require(party.members[0]->view().i32(0x118)==0&&party.members[0]->view().u32(0x120)==0xc0U,
        "Condition byte must select unsigned ID and KO must zero HP");
}
void conditionDispatcherAndRetry() {
    FieldBanks banks(0);
    const auto script=event({0x12,9,0,0x20,0xff});
    FieldMachine vm({script},10);
    require(vm.step(banks)==FieldOutcome::service,"Condition request");
    bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}
    require(refused&&vm.location().block==0&&vm.service(),"Generic acknowledgement skipped condition ownership");
    Party party;party.members[0]=member(0,40,3,9,0x80);
    const auto before=party.members[0]->words;
    auto owner=party.owner();
    const auto lookup=owner.member;
    owner.member=[&](unsigned slot)->MemberStatusImage* {
        if(slot==7)throw Unsupported("Missing persistent member");
        return lookup(slot);
    };
    refused=false;try{vm.applyMemberConditionService(owner);}catch(const Unsupported&){refused=true;}
    require(refused&&vm.location().block==0&&vm.service()&&party.members[0]->words==before,"Failed member lookup partially repaired the party");
    Bytes constants{std::vector<std::uint8_t>(512)};FieldSceneServices services(constants);
    FieldEventLoop loop({script});
    const auto pending=loop.tick(banks,{},services);
    require(pending.service&&pending.service->opcode==0x12&&loop.rootCount()==1,"Dispatcher skipped unowned member condition");
    services.partyMembers=party.owner();
    const auto done=loop.tick(banks,{},services);
    require(!done.service&&loop.rootCount()==0&&party.members[0]->view().i32(0x118)==1&&party.members[0]->view().u32(0x120)==0,
        "Dispatcher did not apply condition repair and finish the same chain");
}
}
int main(int argc,char** argv) {
    unsigned groups=0,failures=0;std::array<unsigned,2> projections{};
    const std::pair<const char*,void(*)()> tests[]{{"status/caps/preservation",maskCapsAndPreservation},{"first match/null selection",selection},{"independent slots",independentSlots},{"signed selectors",signedSelectors},{"ownership/no acknowledgement",ownershipAndAcknowledgement},{"truncated packet",truncatedPacket},{"dispatcher integration",dispatcher},{"borrowed aliases",borrowedAliases}};
    for(const auto& test:tests) try{test.second();++groups;}catch(const std::exception& e){++failures;std::cout<<"FAIL "<<test.first<<": "<<e.what()<<'\n';}
    try{conditionSelectorAndSignedMask();conditionDispatcherAndRetry();groups+=2;}
    catch(const std::exception& e){++failures;std::cout<<"FAIL member condition: "<<e.what()<<'\n';}
    try{require(argc==2,"Expected frozen field-op transport");projections=full_heal_test::projections(oracle::load(argv[1]).at("document"));}
    catch(const std::exception& e){++failures;std::cout<<"FAIL portable projections: "<<e.what()<<'\n';}
    std::cout<<groups<<" grouped tests, "<<projections[0]<<" FullHeal and "<<projections[1]
        <<" member condition projections, "<<failures<<" failures (full field-op family remains pending)\n";
    return failures?1:0;
}
