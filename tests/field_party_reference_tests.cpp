#include "field_story.h"
#include "oracle_data.h"
#include <algorithm>
#include <iostream>
using namespace seraph;
namespace {
void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
int word(std::int64_t n){const auto u=std::uint32_t(n);return u<=0x7fffffffU?int(u):int(std::int64_t(u)-0x100000000LL);}
int replay(const std::filesystem::path& file) {
    const auto rows=oracle::load(file);int count=0;
    for(const auto& v:rows.at("document").at("vectors").array) {
        const auto& s=v.at("state");const auto& call=s.at("call");if(call.at(0).number()!=5) continue;
        FieldActor player;player[FieldActor::layer]=word(s.at("player").at("8").number());player[FieldActor::x]=word(s.at("player").at("12").number());
        player[FieldActor::y]=word(s.at("player").at("16").number());player[FieldActor::facing]=word(s.at("player").at("96").number());const auto before=player.words;
        int map=word(s.at("map_id").number());FieldBanks banks(0);banks.partyReferences=std::make_shared<FieldPartyReferences>();auto& w=*banks.partyReferences;
        w.player=&player;w.map=&map;w.game25348.emplace();for(unsigned i=0;i<4;++i) (*w.game25348)[i]=word(s.at("gc_25348").at(i).number());
        using Hook=std::pair<std::string,std::vector<int>>;std::vector<Hook> hooks;
        w.game=[&](const std::string& name,int arg) {
            const bool hasArg=name=="GameClass::GetPartyMemberID" || name=="GameClass::IsLearnJob" || name=="GameClass::IsLearnMagicGlobal" || name=="GameClass::GetMemory";
            hooks.push_back({name,hasArg?std::vector<int>{arg}:std::vector<int>{}});
            if(name=="GameClass::GetPartyMemberID") return arg>=0 && std::size_t(arg)<s.at("party_ids").array.size()?word(s.at("party_ids").at(std::size_t(arg)).number()):0;
            if(name=="GameClass::GetControlMemberPos") return word(s.at("control_pos").number());
            if(name=="GameClass::GetMemberNum") return word(s.at("member_num").number());
            if(name=="GameClass::GetMoney") return word(s.at("money").number());
            if(name=="GameClass::GetMemory") {const auto& memory=s.at("memory").object;const auto entry=memory.find(std::to_string(arg));return entry==memory.end()?0:word(entry->second.number());}
            const auto& values=s.at(name=="GameClass::IsLearnJob"?"learned_jobs":"learned_magic").array;
            return int(std::any_of(values.begin(),values.end(),[&](const auto& n){return n.number()==arg;}));
        };
        const auto& expected=v.at("expect");
        require(std::uint32_t(fieldReference(banks,5,word(call.at(1).number()),word(call.at(2).number()),word(call.at(3).number())))==std::uint32_t(expected.at("ret").number()),"Party reference return differs from frozen ARM");
        require(w.diagnostics==std::uint32_t(expected.at("prints").number()) && expected.at("null").number()==0,"Party reference diagnostic/null state differs");
        const auto& wanted=expected.at("hooks").array;require(wanted.size()==hooks.size(),"Party game hook count");
        for(unsigned i=0;i<hooks.size();++i) {
            require(wanted[i].at(0).string()==hooks[i].first && wanted[i].array.size()==hooks[i].second.size()+1,"Party game hook order/arity");
            for(unsigned k=0;k<hooks[i].second.size();++k) require(word(wanted[i].at(k+1).number())==hooks[i].second[k],"Party game hook argument");
        }
        require(player.words==before,"Party reference mutated player state");++count;
    }
    require(count==66,"Frozen party subset inventory");return count;
}
void ownership() {
    FieldActor player;player[FieldActor::x]=1;player[FieldActor::y]=2;player[FieldActor::layer]=3;int map=300;
    FieldBanks banks(0);banks.partyReferences=std::make_shared<FieldPartyReferences>();const auto owner=banks.partyReferences;owner->player=&player;owner->map=&map;
    require(fieldReference(banks,5,-23,1,0)==(1|2<<8|3<<20),"Packed actual player position");
    auto transaction=banks;transaction.resetForMapSelect();player[FieldActor::x]=7;map=101;
    require(transaction.partyReferences==owner && fieldReference(transaction,5,0,1,1)==7 && fieldReference(transaction,5,0,1,5)==101,"Bank copy/map reset lost live reference ownership");
    for(int type:{2,3,4,5,6,7}) {bool refused=false;try{fieldReference(banks,5,0,type,0);}catch(const Unsupported&){refused=true;}require(refused,"Missing game owner guessed as empty");}
    const auto before=owner->diagnostics;require(fieldReference(banks,5,0,1,-1)==0 && owner->diagnostics==before+1,"Invalid original index diagnostic");
    owner->game=[](const std::string&,int){return 3;};require(fieldReference(banks,5,0,5,17)==1,"Learning result must retain original low bit");
}
void caller() {
    const auto event=[](int id,std::vector<FieldCommand> commands) {FieldEvent e{};e.header[0]=std::uint8_t(unsigned(id)>>8);e.header[1]=std::uint8_t(id);e.header[7]=1;e.commands=std::move(commands);return e;};
    const auto query=[](int id) {return FieldCommand{0,{3,6,0,0,2,0,11,0,0,std::uint8_t(unsigned(id)>>8),std::uint8_t(id),0,0,0,0,0,5}};};
    FieldBanks banks(0);auto root=event(5,{{0,{0x66,0,0,1,1,0,0}},{7,{0xff}}});auto common=event(257,{query(257),{17,{0x57}}});
    FieldMachine vm({root,common},5);require(vm.step(banks)==FieldOutcome::running && vm.depth()==2,"Actual call record push");
    require(vm.step(banks)==FieldOutcome::running && banks.variable(2,11)==5 && vm.depth()==2,"Running common's caller must be the actual root");
    require(vm.step(banks)==FieldOutcome::running && vm.depth()==1 && vm.location().event==5 && vm.location().block==1,"Caller query changed call/return ownership");
    root=event(5,{query(5),{17,{0xff}}});FieldMachine one({root},5);one.step(banks);require(banks.variable(2,11)==5,"Original caller slot clamp at root");
    root=event(5,{{0,{0x66,0,0,1,1,0,0}},{7,{0xff}}});common=event(257,{{0,{0x66,0,0,1,2,0,0}},{7,{0x57}}});auto nested=event(258,{query(258),{17,{0x57}}});
    FieldMachine chain({root,common,nested},5);chain.step(banks);chain.step(banks);chain.step(banks);require(banks.variable(2,11)==257,"Nested common returned root instead of immediate caller");
    root=event(5,{query(257),{17,{0xff}}});FieldMachine other({root,event(257,{{0,{0xff}}})},5);bool refused=false;try{other.step(banks);}catch(const Unsupported&){refused=true;}
    require(refused && other.location().block==0,"Other-event stale stack must remain explicit");
}
void battleBoundary() {
    FieldEvent e{};e.header[1]=5;e.header[7]=1;e.commands={{0,{0x50,0,0xff,0xff,1,0,1,0,0x80,0,1,0,3,0,0,42,1,0,5,0,0,2}},{22,{0xff}}};
    FieldBanks banks(0);banks.setVariable(2,1,18);banks.setVariable(2,3,-7);banks.setVariable(2,5,42);
    FieldMachine vm({e},5);require(vm.step(banks)==FieldOutcome::service && vm.location().block==0,"Battle packet acknowledged before its owner");
    require(vm.service()->opcode==0x50 && vm.service()->arguments==std::vector<std::int32_t>{-1,18,-32768,-7,42,42,2},"Signed battle words/bank2 indirection");
    bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}require(refused && vm.location().block==0 && vm.service(),"Generic battle acknowledgement advanced PC");
    for(unsigned size=1;size<22;++size) {auto truncated=e;truncated.commands[0].bytes.resize(size);FieldMachine shortVm({truncated},5);refused=false;try{shortVm.step(banks);}catch(const std::exception&){refused=true;}require(refused && shortVm.location().block==0,"Truncated battle packet advanced PC");}
}
void partyMemory(const std::filesystem::path& assets) {
    FieldStoryRuntime story(assets,1);
    auto& game=story.battlePersistent;
    game.recollect={11,12,13,250,15};
    for(int member=0;member<9;++member)game.members.at(member).view().put32(0x20c,99999);
    FieldEvent event{};event.header[1]=5;event.header[7]=1;
    event.commands={{0,{0x7b,12,1,0,2}},{5,{0x7b,2,4,0xff,0xf6}},
        {10,{0x7b,7,255,0,10}},{15,{0x57}}};
    story.banks.setVariable(2,1,3);story.banks.setVariable(2,2,20);
    FieldMachine vm({event},5);
    require(vm.step(story.banks)==FieldOutcome::service,"Memory packet requires its owner");
    bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}
    require(refused&&vm.location().block==0,"Unowned Memory changes cannot advance the event");
    vm.applyPartyMemoryService(story.scene.partyMemory);
    require(fieldReference(story.banks,5,0,7,3)==255&&game.recollect==std::array<int,5>{11,12,13,255,15},
        "Indirect relative Memory update clamps to 255 and is visible to references");
    require(vm.step(story.banks)==FieldOutcome::service,"Absolute Memory packet must decode");
    vm.applyPartyMemoryService(story.scene.partyMemory);
    require(game.recollect[4]==10,"Absolute negative values clamp to 10");
    require(vm.step(story.banks)==FieldOutcome::service,"All-counters update ignores the index operand");
    vm.applyPartyMemoryService(story.scene.partyMemory);
    require(game.recollect==std::array<int,5>{10,10,10,10,10}&&vm.step(story.banks)==FieldOutcome::finished,
        "Reset all five counters and retire the event");
    for(int member=0;member<8;++member)
        require(game.members.at(member).view().i32(0x20c)!=99999,"Recompute the first eight members' equipment");
    require(game.members.at(8).view().i32(0x20c)==99999,"Memory refresh leaves the ninth member alone");
}
}
void sharedMagicBank() {
    // GameClass::IsLearnMagicGlobal: bit id of the active side's 32-byte bank; 256 and above are never learned.
    std::array<std::uint8_t,32> bank{};bank[0]=0x01;bank[2]=0x90;bank[31]=0x80;
    for(int id=0;id<256;++id)
        require(fieldSharedMagicLearned(bank,id)==(id==0||id==20||id==23||id==255),"Shared magic bit layout");
    for(int id:{256,257,1000,INT32_MAX})require(!fieldSharedMagicLearned(bank,id),"Shared magic ids above 255 are not learned");
    bool stopped=false;try{fieldSharedMagicLearned(bank,-1);}catch(const Unsupported&){stopped=true;}
    require(stopped,"A negative shared magic id stays explicit");
}
int main(int argc,char** argv) {
    int pass=0,fail=0;try{
        if(argc==3&&std::string_view(argv[1])=="--memory"){
            partyMemory(argv[2]);std::cout<<"Party Memory operations and equipment ownership passed\n";return 0;
        }
        require(argc==2,"Expected frozen subref transport");pass+=replay(argv[1]);ownership();++pass;caller();++pass;battleBoundary();++pass;sharedMagicBank();++pass;}
    catch(const std::exception& e){++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" party-reference cases, "<<fail<<" failures (66 complete party-query records; full subref200 pending)\n";return fail?1:0;
}
