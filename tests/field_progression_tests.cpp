#include "battle_members.h"
#include "field_runtime.h"
#include <fstream>
#include <iostream>

using namespace seraph;
namespace {
constexpr unsigned offsets[]{0x114,0x38,0x118,0x11c,0x1f0,0x1f4};
constexpr char sourceHash[]="a9b722c540d5a7ea0268bb36ccea074708b72dbe9c2c946bb68efd87fb1b5880";
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}

FieldCommand readCommand(std::istream& in,unsigned length) {
    std::string packet;
    in>>packet;
    check(packet.size()==length*2,"Bad field progression packet");
    FieldCommand command{0,{}};
    for(unsigned i=0;i<packet.size();i+=2)command.bytes.push_back(std::uint8_t(std::stoul(packet.substr(i,2),nullptr,16)));
    return command;
}

void checkLevel(std::istream& in,int ordinal) {
    const auto command=readCommand(in,5);
    std::array<int,8> ids{};
    for(int& id:ids)in>>id;
    FieldBanks banks(0);
    for(int i=0;i<32;++i){int value;in>>value;banks.setVariable(2,i,value);}
    std::vector<LevelRow> table(99);
    for(auto& row:table)in>>row.experience;
    unsigned count;in>>count;
    check(count<=8,"SetJobStatus trace exceeds the party owner");
    std::vector<int> expectedCalls(count),calls;
    for(int& id:expectedCalls)in>>id;
    BattlePersistentState game;
    std::array<MemberStatusImage,24> expected{};
    for(int id=0;id<24;++id){
        auto member=game.members[id].view();
        for(unsigned offset:offsets){
            int value;in>>value;
            if(offset==0x114)member.put8(offset,value);
            else member.put32(offset,value);
        }
        expected[id]=game.members[id];
        for(unsigned i=0;i<4;++i){
            int value;in>>value;
            auto result=expected[id].view();
            if(i==0)result.put8(offsets[i],value);
            else result.put32(offsets[i],value);
        }
    }
    check(bool(in),"Truncated field level projection");
    const Bytes constants{std::vector<std::uint8_t>(0x100)};
    FieldSceneServices scene(constants);
    scene.progression=&game;
    scene.partyMembers=FieldPartyMembers{[&]{return ids;},{}};
    scene.setMemberLevel=[&](MemberStatusImage& member,int level,bool absolute){
        setBattleMemberLevel(member,table,level,absolute,[&](MemberStatusImage& updated){
            for(auto& [id,image]:game.members)if(&image==&updated)calls.push_back(id);
        });
    };
    FieldEvent event{0,{},{command}};event.header[1]=1;
    FieldMachine vm({event},1);
    check(vm.step(banks)==FieldOutcome::service&&vm.service()->opcode==0x7c,"SetMemberLevel must request a field service");
    check(scene.apply(*vm.service()),"Level request needs progression and party owners");
    if(calls!=expectedCalls)throw std::runtime_error("SetJobStatus call order in ARM vector "+std::to_string(ordinal));
    for(int id=0;id<24;++id)
        if(game.members.at(id).words!=expected[id].words)
            throw std::runtime_error("Member "+std::to_string(id)+" differs from ARM vector "+std::to_string(ordinal));
}

void checkJob(std::istream& in,int ordinal) {
    const auto command=readCommand(in,6);
    BattlePersistentState game;
    in>>game.learnedJobs;
    FieldBanks banks(0);
    for(int i=0;i<32;++i){int value;in>>value;banks.setVariable(2,i,value);}
    std::array<std::int32_t,10> work{};
    for(auto& value:work)in>>value;
    int member,job;in>>member>>job;
    check(bool(in),"Truncated field job projection");
    for(int id=0;id<24;++id)game.members[id].view().put8(0x34,0xff);
    const Bytes constants{std::vector<std::uint8_t>(0x100)};
    FieldSceneServices scene(constants);
    scene.progression=&game;
    scene.changeMemberJob=[](MemberStatusImage& image,int change){image.view().put8(0x34,change);};
    FieldEvent event{0,{},{command}};event.header[1]=1;
    FieldMachine vm({event},1);
    check(vm.step(banks)==FieldOutcome::service&&vm.service()->opcode==0x0b,"ChangeJob must request a field service");
    check(scene.apply(*vm.service()),"Job request needs progression and a job owner");
    if(vm.scriptWork()!=work)throw std::runtime_error("ChangeJob work differs from ARM vector "+std::to_string(ordinal));
    for(int id=0;id<24;++id)
        if(game.members.at(id).view().u8(0x34)!=(id==member?job:0xff))
            throw std::runtime_error("ChangeJob dispatch differs from ARM vector "+std::to_string(ordinal));
}
}

int main(int argc,char** argv){try{
    check(argc==2,"Expected an ARM progression fixture");
    std::ifstream in(argv[1]);
    std::string line,tag;
    check(bool(std::getline(in,line))&&line.find(sourceHash)!=std::string::npos,"Open pinned FFOracle progression projection");
    unsigned levels=0,jobs=0;
    while(in>>tag){
        int ordinal;check(bool(in>>ordinal),"Expected an ARM vector ordinal");
        if(tag=="V"){checkLevel(in,ordinal);++levels;}
        else if(tag=="J"){checkJob(in,ordinal);++jobs;}
        else throw std::runtime_error("Expected a field progression vector");
    }
    check(levels==32&&jobs==26,"Incomplete field progression projection");
    std::cout<<levels<<" ARM SetMemberLevel vectors and "<<jobs<<" ARM ChangeJob dispatch vectors match\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
