#include "field_runtime.h"
#include "oracle_data.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
void replay(const std::string& line) {
    std::istringstream in(line);char kind;int action,target,status,stage,elapsed,frames,ticks;
    std::string text,backup,before,expectedText,expectedMember;int done,es,ee,ef,se,pending,reused,seKind;
    in>>kind>>action>>target>>status>>stage>>elapsed>>frames>>ticks>>std::quoted(text)>>std::quoted(backup)>>std::quoted(before)>>std::quoted(expectedText)>>std::quoted(expectedMember)>>done>>es>>ee>>ef>>se>>pending>>reused>>seKind;
    require(bool(in),"Truncated name ARM record");std::string extra;require(!(in>>extra),"Extra name ARM fields");
    FieldNames names;names.defaults.resize(21,"Default");names.members.resize(21,"Untouched");names.members.at(target)=before;const auto other=names.members;
    FieldNameInput input;input.text=text;input.backup=backup;input.member=target;input.inputMode=status;input.stage=stage;input.elapsed=elapsed;input.frames=frames;input.active=true;
    int sound=99,kindWord=0,pendingByte=0,reusedByte=0;const auto reserve=[&](int id){sound=id;kindWord=2;pendingByte=1;reusedByte=0;};bool result=false;
    for(int i=0;i<ticks;++i) result=kind=='N'?input.action(FieldNameAction(action),names,reserve):input.tick(FieldNameAction(action),names,reserve);
    require(input.text==expectedText && names.members.at(target)==expectedMember && result==(done!=0),"Name/member/return differs from ARM");
    require(input.stage==es && input.elapsed==ee && input.frames==ef,"MenuFunc stage/timer/frame differs from ARM");
    require(sound==se && pendingByte==pending && reusedByte==reused && kindWord==seKind,"Name sound reservation differs from ARM");
    for(unsigned i=0;i<21;++i) if(i!=unsigned(target)) require(names.members[i]==other[i],"Name menu changed unrelated member");
}
void ownership(const std::filesystem::path& root) {
    FieldNames names;names.defaults=fieldMemberNames(Bytes::load(root/"system_message.msd"),1);names.members=names.defaults;
    require(names.defaults.size()==21 && names.members.at(0)=="Sol" && names.members.at(1)=="Aigis" && names.members.at(2)=="Dusk","Actual default member names");
    names.members[0]="Custom";FieldNameInput input;std::vector<std::string> parsed;
    input.set(60,20,0,0,names,[&](int id,const FieldNames& state){parsed.push_back(state.members[0]);return id==60?"Caption":state.members[0];});
    require(parsed==std::vector<std::string>{"Custom","Custom","Sol"} && input.text=="Custom" && input.backup=="Sol" && names.members[0]=="Sol","Name parse/reset/backup original ordering");
    input.open();for(int i=0;i<6;++i) require(!input.tick(FieldNameAction::none,names,[](int){}),"Name menu completed during open delay");
    require(input.stage==1 && input.elapsed==7,"Original MenuFunc open counter double increment");
    input.edit("SixSix");input.edit("TooLong");require(input.text=="SixSix","Long platform editor result must retain previous name");
    input.edit("");int sound=0;require(!input.tick(FieldNameAction::accept,names,[&](int id){sound=id;}) && sound==3 && input.active && names.members[0]=="Sol","Empty name accepted");
    require(!input.tick(FieldNameAction::restore,names,[&](int id){sound=id;}) && sound==1 && input.text=="Sol","Original default-name button");
    require(!input.tick(FieldNameAction::accept,names,[&](int id){sound=id;}) && sound==2 && names.members[0]=="Sol" && input.stage==2,"Name acceptance/close ownership");
    for(int i=0;i<4;++i) require(!input.tick(FieldNameAction::none,names,[](int){}),"Menu close delay skipped");
    require(input.tick(FieldNameAction::none,names,[](int){}) && !input.active,"Menu close timing");
    FieldEvent e{};e.header[1]=10;e.header[7]=1;e.commands={{0,{0x6c,0,60,0,20,0,0}},{7,{0xff}}};FieldBanks banks(0);FieldMachine vm({e},10);
    require(vm.step(banks)==FieldOutcome::service,"Name opcode was acknowledged");bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}require(refused && vm.location().block==0,"Generic name acknowledgement");
    FieldEventMode mode{0x20000,0x20000};vm.applyNameService(input,names,[](int,const auto&){return "Sol";},mode);
    require(vm.waiting() && mode.next==0x30003 && vm.location().block==1,"Name menu/wait/mode protocol");
    std::vector<FieldTrigger> q{{0x20,0}};require(!vm.tickWait(nullptr,&q) && q.size()==1,"Menu pause-end wait consumes trigger");
    for(unsigned size=1;size<7;++size) {auto event=e;event.commands[0].bytes.resize(size);FieldMachine shortVm({event},10);bool failed=false;try{shortVm.step(banks);}catch(const std::exception&){failed=true;}require(failed && shortVm.location().block==0,"Truncated name packet advanced");}
}
int projections(const std::filesystem::path& path) {
    const auto b=Bytes::load(path);const auto doc=oracle::Reader(b).read();int count=0;
    for(const auto& v:doc.at("document").at("vectors").array) {
        const auto& hex=v.at("state").at("op").string();std::vector<std::uint8_t> packet;for(std::size_t i=0;i<hex.size();i+=2) packet.push_back(std::uint8_t(std::stoi(hex.substr(i,2),nullptr,16)));if(packet.empty() || packet[0]!=0x6c) continue;
        FieldEvent e{};e.header[1]=10;e.header[7]=1;e.commands={{0,packet},{packet.size(),{0xff}}};FieldMachine vm({e},10);FieldBanks banks(0);
        require(vm.step(banks)==FieldOutcome::service,"Frozen name opcode projection");const auto& hook=v.at("expect").at("hooks").at(0);require(hook.at(0).string()=="FieldClass::SetMenuNameInput","Frozen name helper");
        for(unsigned i=0;i<4;++i) require(vm.service()->arguments.at(i)==hook.at(i+1).number(),"Frozen name operand projection differs");++count;
    }
    require(count>0,"No frozen name projections");return count;
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;try {require(argc==4,"Expected name ARM/dialog fixtures and retail assets");std::ifstream file(argv[1]);std::string line;std::getline(file,line);require(line=="SERAPH_FIELD_NAME_ARM_V1","Name ARM version");int rows=0;
        while(std::getline(file,line)) if(!line.empty()) {try{replay(line);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL name ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}require(rows==256,"Name fixture inventory");ownership(argv[3]);++pass;
        std::cout<<projections(argv[2])<<" frozen dialog name operand projections (whole family pending)\n";
    }catch(const std::exception& e){++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" name/menu cases, "<<fail<<" failures\n";return fail?1:0;
}
