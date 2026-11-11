// Event ops 0x10 SetMemberHp / 0x11 SetMemberMp against FFOracle's ARM vectors
// (field_op_vectors.json, exported to tests/fixtures/field_member_vitals_arm.txt).
#include "field_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
using Party=std::array<std::optional<std::array<std::int64_t,5>>,8>;
Party readParty(std::istringstream& in) {
    Party p;for(auto& slot:p){std::string cell;check(bool(in>>cell),"Member cell");if(cell=="-")continue;
        std::array<std::int64_t,5> m{};std::istringstream values(cell);std::string part;unsigned i=0;
        while(std::getline(values,part,',')&&i<5)m[i++]=std::stoll(part);check(i==5,"Five member values");slot=m;}
    return p;
}
void bar(std::istringstream& in){std::string s;check(bool(in>>s)&&s=="|","Field separator");}
}
int main(int argc,char** argv) {
    try {
        check(argc==2,"Expected the ARM fixture");std::ifstream file(argv[1]);check(bool(file),"Open fixture");
        std::string line;unsigned cases=0,hp=0,mp=0;
        while(std::getline(file,line)) {
            if(line.empty()||line[0]=='#')continue;std::istringstream in(line);std::string tag,hex;in>>tag>>hex;check(tag=="V"&&hex.size()==10,"Vector row");
            FieldCommand command{0,{}};for(unsigned i=0;i<5;++i)command.bytes.push_back(std::uint8_t(std::stoul(hex.substr(2*i,2),nullptr,16)));
            std::array<int,8> ids{};for(auto& id:ids)in>>id;bar(in);
            FieldBanks banks(0);for(int i=0;i<32;++i){std::int64_t v;in>>v;banks.setVariable(2,i,std::int32_t(std::uint32_t(v)));}bar(in);
            const auto before=readParty(in);bar(in);const auto expected=readParty(in);
            std::array<std::optional<MemberStatusImage>,8> members;
            for(unsigned i=0;i<8;++i)if(before[i]){members[i].emplace();auto v=members[i]->view();const auto& m=*before[i];
                v.put32(0x118,std::uint32_t(m[0]));v.put32(0x1f0,std::uint32_t(m[1]));v.put32(0x11c,std::uint32_t(m[2]));v.put32(0x1f4,std::uint32_t(m[3]));v.put32(0x120,std::uint32_t(m[4]));}
            const auto untouched=members;
            FieldPartyMembers party{[&]{return ids;},[&](unsigned slot)->MemberStatusImage*{return members.at(slot)?&*members[slot]:nullptr;}};
            FieldEvent event{0,{},{command}};event.header[1]=1;
            FieldMachine vm({event},1);
            check(vm.step(banks)==FieldOutcome::service&&vm.service()&&vm.service()->opcode==command.bytes[0],"Op must request its party service: "+hex);
            vm.applyMemberVitalService(party);check(!vm.service(),"Service must complete: "+hex);
            for(unsigned i=0;i<8;++i) {
                check(bool(members[i])==bool(expected[i]),"Slot presence "+hex);if(!members[i])continue;
                const auto v=members[i]->view();const auto& e=*expected[i];
                check(v.i32(0x118)==std::int32_t(e[0])&&v.i32(0x1f0)==std::int32_t(e[1])&&v.i32(0x11c)==std::int32_t(e[2])&&v.i32(0x1f4)==std::int32_t(e[3])&&v.u32(0x120)==std::uint32_t(e[4]),
                    "ARM mismatch for "+hex+" slot "+std::to_string(i)+": HP "+std::to_string(v.i32(0x118))+" MP "+std::to_string(v.i32(0x11c))+" status "+std::to_string(v.u32(0x120)));
                // Nothing outside HP, MP and status may change.
                auto a=*members[i],b=*untouched[i];for(unsigned at:{0x118U,0x11cU,0x120U}){a.at(at)=0;b.at(at)=0;}check(a.words==b.words,"Op changed unrelated member data "+hex);
            }
            ++cases;++(command.bytes[0]==0x10?hp:mp);
        }
        check(cases==81&&hp==48&&mp==33,"Expected 48 HP and 33 MP ARM vectors");
        std::cout<<"Field member HP/MP ops: "<<hp<<" SetMemberHp and "<<mp<<" SetMemberMp ARM vectors match\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
