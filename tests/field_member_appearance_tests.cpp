#include "field_party_reference.h"
#include "field_runtime.h"
#include <array>
#include <iostream>
#include <stdexcept>

using namespace seraph;

namespace {
int failures=0;
void check(bool ok,const char* name) {
    if(ok)std::cout<<"PASS "<<name<<'\n';
    else{std::cout<<"FAIL "<<name<<'\n';++failures;}
}
template<class F>
void rejects(F fn,const char* name) {
    try{fn();check(false,name);}catch(const std::runtime_error&){check(true,name);}
}
FieldEvent memberEvent(int target) {
    FieldEvent event{};
    event.header[31]=1;
    event.header[32]=std::uint8_t(std::uint16_t(target)>>8);
    event.header[33]=std::uint8_t(target);
    return event;
}
}

int main() {
    try {
        FieldBanks banks(3);
        std::array<int,8> ids{0,4,10,-1,-1,-1,-1,-1};
        int controlPosition=2;
        banks.partyReferences=std::make_shared<FieldPartyReferences>();
        banks.partyReferences->game=[&](const std::string& name,int arg) {
            if(name=="GameClass::GetPartyMemberID") {
                if(arg<0||arg>=8)throw std::runtime_error("party slot outside live group");
                return ids[std::size_t(arg)];
            }
            if(name=="GameClass::GetControlMemberPos")return controlPosition;
            if(name=="GameClass::GetMemberNum")return int(std::count_if(ids.begin(),ids.end(),[](int id){return id!=-1;}));
            throw std::runtime_error("unexpected party query");
        };

        check(fieldEventAppears(memberEvent(10),banks),"member 10 matches party slots 0-4");
        ids={0,4,-1,-1,-1,10,-1,-1};controlPosition=5;
        check(fieldEventAppears(memberEvent(10),banks),"member 10 matches control-member position");
        ids={0,4,-1,-1,-1,-1,-1,-1};controlPosition=1;
        check(!fieldEventAppears(memberEvent(10),banks),"member 10 does not match an absent party member");
        ids={-1,-1,-1,-1,-1,-1,-1,-1};controlPosition=0;
        check(fieldEventAppears(memberEvent(-1),banks),"empty party slots preserve native -1 matching");
        check(!fieldEventAppears(memberEvent(10),banks),"empty party does not match member 10");

        FieldEvent variable=memberEvent(10);
        variable.header[19]=1;variable.header[20]=0;
        variable.header[21]=0;variable.header[22]=0;
        for(unsigned i=23;i<28;++i)variable.header[i]=0;
        variable.header[27]=1;
        banks.setVariable(0,0,0);
        check(!fieldEventAppears(variable,banks),"member match does not bypass enabled variable condition");

        FieldEvent item{};item.header[28]=1;
        rejects([&]{fieldEventAppears(item,banks);},"item appearance at offset 28 remains unsupported");
        FieldEvent timer{};timer.header[34]=1;
        rejects([&]{fieldEventAppears(timer,banks);},"timer appearance at offset 34 remains unsupported");

        std::cout<<failures<<" member-appearance failures\n";
        return failures?1:0;
    }catch(const std::exception& error) {
        std::cout<<"FAIL "<<error.what()<<'\n';
        return 1;
    }
}
