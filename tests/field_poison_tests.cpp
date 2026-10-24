#include "field_poison.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const std::array<MemberStatusImage,8>& images){std::uint64_t v=14695981039346656037ULL;for(const auto& m:images)for(unsigned j=0;j<0x4c4;j++)v=(v^m.view().u8(j))*1099511628211ULL;return v;}
}
int main(int argc,char** argv){try{
    check(argc==3,"Expected walking-Poison native and pinned fixtures");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_WALKING_POISON_ARM_V1","Walking-Poison fixture schema");unsigned profile,cases=0;
    while(in>>profile){int steps,period,divisor;in>>steps>>period>>divisor;std::array<int,8> ids;for(auto& id:ids)in>>id;std::array<MemberStatusImage,8> images;
        for(unsigned i=0;i<8;i++){int hp,maximum;std::uint32_t status;in>>hp>>maximum>>status;auto v=images[i].view();for(unsigned j=0;j<0x4c4;j++)v.put8(j,(profile+17*i+13*j)&255);v.put32(0x118,hp);v.put32(0x1f0,maximum);v.put32(0x120,status);}
        int due;unsigned requests;in>>due>>requests;std::array<int,8> expectedHp;for(auto& hp:expectedHp)in>>hp;std::uint64_t expected;in>>expected;check(bool(in),"Truncated walking-Poison profile");
        FieldPartyMembers party{[&]{return ids;},[&](unsigned slot)->MemberStatusImage*{return ids.at(slot)<0?nullptr:&images.at(ids[slot]);}};
        const auto before=hash(images);check(fieldPoisonDue(steps,std::uint8_t(period),party)==bool(due)&&hash(images)==before,"Original Poison predicate/short-circuit must be read-only");
        unsigned sounds=0;check(damageFieldPoison(party,std::uint8_t(divisor),[&](int id){check(id==12,"Original Poison sound ID");++sounds;})==requests&&sounds==requests,"Original ordered slot sound reservations");
        check(hash(images)==expected,"Original complete persistent-member images differ");for(unsigned i=0;i<8;i++)check(images[i].view().i32(0x118)==expectedHp[i],"Original HP clamp/overflow/alias differs");++cases;
    }
    check(in.eof()&&cases==512,"All512 native predicate/mutation profiles");
    std::ifstream pinned(argv[2]);std::getline(pinned,header);check(header=="SERAPH_WALKING_POISON_PINNED_V1","Pinned hazard fixture schema");int steps;unsigned oldCases=0;
    while(pinned>>steps){int period,divisor;std::array<MemberStatusImage,8> images{};std::array<int,8> present; pinned>>period>>divisor;
        for(unsigned i=0;i<8;i++){int hp,maximum;std::uint32_t status;pinned>>present[i]>>hp>>maximum>>status;images[i].view().put32(0x118,hp);images[i].view().put32(0x1f0,maximum);images[i].view().put32(0x120,status);}
        int expected;unsigned sounds;pinned>>expected>>sounds;FieldPartyMembers party{{},[&](unsigned slot)->MemberStatusImage*{return present[slot]?&images[slot]:nullptr;}};
        const bool due=fieldPoisonDue(steps,std::uint8_t(period),party);check(due==bool(expected),"Pinned original poison predicate differs");unsigned requests=0;if(due)damageFieldPoison(party,std::uint8_t(divisor),[&](int id){check(id==12,"Pinned original sound");++requests;});check(requests==sounds,"Pinned original sound count");
        for(unsigned i=0;i<8;i++){int has,hp,maximum;std::uint32_t status;pinned>>has>>hp>>maximum>>status;check(has==present[i]&&(!has||(images[i].view().i32(0x118)==hp&&images[i].view().i32(0x1f0)==maximum&&images[i].view().u32(0x120)==status)),"Pinned original poison member differs");}check(bool(pinned),"Truncated pinned poison record");++oldCases;
    }
    check(pinned.eof()&&oldCases==60,"Complete pinned original poison inventory");
    MemberStatusImage member;member.view().put32(0x120,1);member.view().put32(0x118,1);member.view().put32(0x1f0,100);FieldPartyMembers party{{},[&](unsigned slot){return slot?nullptr:&member;}};
    unsigned sounds=0;damageFieldPoison(party,0,[&](int){++sounds;});check(member.view().i32(0x118)==1&&sounds==1,"At1 HP Poison still requests sound and cannot KO");
    bool blocked=false;try{damageFieldPoison(party,16,{});}catch(const Unsupported&){blocked=true;}check(blocked&&member.view().i32(0x118)==1,"Missing sound owner must not apply damage");
    std::cout<<cases<<" original predicate/mutation profiles;1024 ARM invocations;60 unchanged pinned vectors;complete member images, sound counts, aliases and eligibility match\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
