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

int main(int argc,char** argv) {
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

        ids={0,4,10,-1,-1,-1,-1,-1};controlPosition=2;
        FieldEvent variable=memberEvent(10);
        variable.header[19]=1;variable.header[20]=0;
        variable.header[21]=0;variable.header[22]=0;
        for(unsigned i=23;i<28;++i)variable.header[i]=0;
        variable.header[27]=1;
        banks.setVariable(0,0,0);
        check(!fieldEventAppears(variable,banks),"member match does not bypass enabled variable condition");
        FieldEvent flag=memberEvent(10);
        flag.header[9]=1;flag.header[10]=0;flag.header[12]=7;flag.header[13]=1;
        flag.header[19]=0;
        banks.setFlag(0,7,false);
        check(!fieldEventAppears(flag,banks),"matching member cannot bypass a failed flag condition");
        FieldEvent timer=memberEvent(10);timer.header[34]=1;
        banks.timer.ticks=14;
        check(fieldEventAppears(timer,banks),"A matching member and timer inside the window make the event appear");
        banks.timer.ticks=15;
        check(!fieldEventAppears(timer,banks),"A matching member cannot bypass the end of the timer window");
        banks.timer.ticks=0;
        FieldEvent independentVariable=memberEvent(10);
        independentVariable.header[19]=1;independentVariable.header[20]=0;
        independentVariable.header[21]=0;independentVariable.header[22]=0;
        for(unsigned i=23;i<28;++i)independentVariable.header[i]=0;
        independentVariable.header[27]=1;
        banks.setVariable(0,0,0);
        check(!fieldEventAppears(independentVariable,banks),"matching member cannot bypass an independent failed variable condition");

        FieldEvent item{};item.header[28]=1;
        rejects([&]{fieldEventAppears(item,banks);},"item appearance at offset 28 needs an inventory owner");

        if(argc==2) {
            const std::filesystem::path root=argv[1];
            const auto index=mapPackIndex(Bytes::load(root/"mpkh3.dat"));
            const auto mapEntry=std::find_if(index.begin(),index.end(),[](const MapPackEntry& entry){return entry.mapId==1000;});
            check(mapEntry!=index.end(),"story bank 3 Map 1000 is indexed");
            if(mapEntry!=index.end()) {
                const auto chunk=mapPackChunk(Bytes::load(root/("mpk3_"+std::to_string(mapEntry->pack)+".dat")),*mapEntry);
                const auto local=fieldEvents(chunk);
                const FieldEvent* candidate=nullptr;
                for(const auto& event:local)if(event.id()==25){candidate=&event;break;}
                if(candidate) {
                    std::cout<<"RETAIL_MAP1000_EVENT25 at28="<<int(candidate->header[28])
                        <<" at31="<<int(candidate->header[31])<<" at32="<<int(candidate->header[32])
                        <<" at33="<<int(candidate->header[33])<<" at34="<<int(candidate->header[34])
                        <<" flagPresent="<<int(candidate->header[9])
                        <<" variablePresent="<<int(candidate->header[19])<<'\n';
                    check(candidate->header[31]!=0,"Map 1000 Event 25 has native member appearance enabled");
                    check(candidate->header[32]==0&&candidate->header[33]==10,"Map 1000 Event 25 targets member ID 10");
                    ids={0,4,10,-1,-1,-1,-1,-1};controlPosition=2;
                    check(fieldEventAppears(*candidate,banks),"Map 1000 Event 25 evaluates against live member 10");
                } else {
                    const auto commonEntry=std::find_if(index.begin(),index.end(),[](const MapPackEntry& entry){return entry.mapId==10000;});
                    check(commonEntry!=index.end(),"story bank 3 common map 10000 is indexed");
                    if(commonEntry!=index.end()) {
                        const auto commonChunk=mapPackChunk(Bytes::load(root/("mpk3_"+std::to_string(commonEntry->pack)+".dat")),*commonEntry);
                        const auto common=fieldEvents(commonChunk);
                        for(const auto& event:common)if(event.id()==25){candidate=&event;break;}
                        check(candidate!=nullptr,"story bank 3 common Event 25 exists");
                        if(candidate) {
                            std::cout<<"RETAIL_COMMON_EVENT25 at28="<<int(candidate->header[28])
                                <<" at31="<<int(candidate->header[31])<<" at32="<<int(candidate->header[32])
                                <<" at33="<<int(candidate->header[33])<<" at34="<<int(candidate->header[34])
                                <<" flagPresent="<<int(candidate->header[9])
                                <<" variablePresent="<<int(candidate->header[19])<<'\n';
                            check(candidate->header[31]!=0,"common Event 25 has native member appearance enabled");
                            check(candidate->header[32]==0&&candidate->header[33]==10,"common Event 25 targets member ID 10");
                            ids={0,4,10,-1,-1,-1,-1,-1};controlPosition=2;
                            check(fieldEventAppears(*candidate,banks),"common Event 25 evaluates against live member 10");
                        }
                    }
                }
            }
        }

        std::cout<<failures<<" member-appearance failures\n";
        return failures?1:0;
    }catch(const std::exception& error) {
        std::cout<<"FAIL "<<error.what()<<'\n';
        return 1;
    }
}
