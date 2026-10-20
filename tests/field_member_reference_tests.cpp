#include "field_story.h"
#include "oracle_data.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
void replay(const std::filesystem::path& path) {
    std::ifstream in(path);std::string magic;std::getline(in,magic);require(magic=="SERAPH_FIELD_MEMBER_ARM_V1","Original ARM reference fixture header");
    int n=0,c,kind,id,type,index;std::uint32_t ret,prints;
    while(in>>c>>kind>>id>>type>>index>>ret>>prints) {
        FieldBanks banks(0);MemberStatusImage member;BattleItemImage item;std::array<std::uint8_t,16> shared{};std::array<int,8> party{};
        const auto byte=[&](unsigned o){return std::uint8_t((unsigned(c)*17+o*13+(o>>3))&255);};
        for(unsigned o=0;o<member.size;++o) member.view().put8(o,byte(o));member.view().put8(0x34,c%24);
        for(unsigned o=0;o<item.size;++o)item.view().put8(o,byte(o));
        for(unsigned o=0;o<shared.size();++o)shared[o]=byte(o);
        for(unsigned o=0;o<party.size();++o)party[o]=c%32%3==0 && (o==2 || o==6)?c%24:(c%24+1+o)%24;
        const auto m=member.words;const auto it=item.words;const auto sh=shared;const auto p=party;
        banks.memberReferences=std::make_shared<FieldMemberReferences>();auto& mr=*banks.memberReferences;
        mr.member=[&](int actual)->const MemberStatusImage& {require(actual==c%24,"Wrong persistent member ID");return member;};
        mr.party=[&]{return party;};mr.sharedAbilities=[&]()->const std::array<std::uint8_t,16>&{return shared;};
        banks.itemReferences=std::make_shared<FieldItemReferences>();auto& ir=*banks.itemReferences;
        ir.item=[&](int actual)->const BattleItemImage& {require(actual==c%640,"Wrong loaded item ID");return item;};
        const auto actual=fieldReference(banks,kind?7:4,id,type,index);
        if(std::uint32_t(actual)!=ret || (kind?ir.diagnostics:mr.diagnostics)!=prints) throw std::runtime_error("Original reference differs at case "+std::to_string(c));
        require(member.words==m && item.words==it && shared==sh && party==p,"Read-only reference changed persistent records");++n;
    }
    require(n==768,"Original reference record inventory");std::cout<<n<<" original ARM reference records, zero mismatches\n";
}
void ownership(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);auto banks=s.banks;const auto memberOwner=banks.memberReferences;const auto itemOwner=banks.itemReferences;
    const auto party=s.scene.partyMembers->ids();const auto members=s.battlePersistent.members;const auto rng=s.battlePersistent.random.used();
    auto& m=s.battlePersistent.members.at(0);m.view().put16(0x56,0x8001);
    require(fieldReference(banks,4,0,4,4)==-32767,"Equipment reference must read signed actual member slot");
    banks.resetForMapSelect();require(banks.memberReferences==memberOwner && banks.itemReferences==itemOwner,"Map reset detached persistent references");
    m.view().put16(0x56,393);require(fieldReference(banks,4,0,4,4)==393 && fieldReference(banks,7,393,0,0)==393,"Shared actual equipment/item identity");
    m=members.at(0);require(s.scene.partyMembers->ids()==party && s.battlePersistent.random.used()==rng,"Reference changed party/RNG");
    for(const auto& [id,image]:members)require(s.battlePersistent.members.at(id).words==image.words,"Reference changed persistent member image");
    const auto refusal=[&](int target,int id,int type,int i){bool stopped=false;try{fieldReference(banks,target,id,type,i);}catch(const Unsupported&){stopped=true;}require(stopped,"Missing/unsafe owner was guessed");};
    refusal(4,0,5,-1);refusal(4,0,3,-387);refusal(4,0,3,224);refusal(7,-1,0,0);refusal(7,640,1,0);
    for(int id=0;id<24;++id)if(!s.battlePersistent.members.count(id))refusal(4,id,4,4);
    banks.memberReferences=std::make_shared<FieldMemberReferences>();refusal(4,0,4,4);refusal(4,0,6,0);refusal(4,0,5,0);
    require(fieldReference(banks,4,24,4,0)==0 && banks.memberReferences->diagnostics==1,"Native invalid-member diagnostic");
    require(fieldReference(banks,4,0,5,128)==0,"Out-of-range ability short circuit");
    banks.itemReferences.reset();refusal(7,393,0,0);
}
void frozen(const std::filesystem::path& evref,const std::filesystem::path& subref) {
    int members=0,items=0;
    const auto a=oracle::load(evref),b=oracle::load(subref);
    for(const auto& v:a.at("document").at("vectors").array) {
        const auto& s=v.at("state");const auto& call=s.at("call");if(call.at(0).number()!=4)continue;
        std::array<MemberStatusImage,24> images{};std::array<std::uint8_t,16> ability{};std::array<int,8> party{};
        for(const auto& [id,image]:s.at("members").object)for(const auto& [offset,value]:image.object)
            images.at(std::stoul(id)).view().put32(std::stoul(offset,nullptr,0),std::uint32_t(value.number()));
        for(unsigned i=0;i<8;++i)party[i]=int(s.at("party").at(std::size_t(s.at("side").number())).at(i).number());
        for(unsigned i=0;i<16;++i)ability[i]=std::uint8_t(s.at("abil").at(std::size_t(s.at("bag").number())*16+i).number());
        FieldMemberReferences owner;owner.member=[&](int id)->const MemberStatusImage&{return images.at(id);};owner.party=[&]{return party;};
        owner.sharedAbilities=[&]()->const std::array<std::uint8_t,16>&{return ability;};
        require(std::uint32_t(fieldMemberReference(owner,int(call.at(1).number()),int(call.at(2).number()),int(call.at(3).number())))==std::uint32_t(v.at("expect").at("value").number()),"Frozen member reference return");
        require(owner.diagnostics==v.at("expect").at("prints").number() && v.at("expect").at("null").number()==0 && v.at("expect").at("pass").array.empty(),"Frozen member reference diagnostics/pass/null");++members;
    }
    for(const auto& v:b.at("document").at("vectors").array) {
        const auto& s=v.at("state");const auto& call=s.at("call");if(call.at(0).number()!=7 || call.at(2).number()==3)continue;
        const int id=int(call.at(1).number());const auto& hex=s.at("items").at(std::to_string(id)).string();BattleItemImage image;
        require(hex.size()==image.size*2,"Frozen item image size");
        for(unsigned i=0;i<image.size;++i)image.view().put8(i,std::stoul(hex.substr(i*2,2),nullptr,16));
        FieldItemReferences owner;unsigned reads=0;owner.item=[&](int actual)->const BattleItemImage&{require(actual==id,"Frozen item lookup ID");++reads;return image;};
        require(std::uint32_t(fieldItemReference(owner,id,int(call.at(2).number()),int(call.at(3).number())))==std::uint32_t(v.at("expect").at("ret").number()),"Frozen item reference return");
        const auto& e=v.at("expect");const auto& hook=e.at("hooks").array;
        require(owner.diagnostics==e.at("prints").number() && e.at("null").number()==0 && reads==1 && hook.size()==1 && hook[0].at(0).string()=="GameClass::GetItemData" && hook[0].at(1).number()==id,"Frozen item lookup/diagnostic/null");++items;
    }
    require(members==51 && items==51,"Frozen reference subset inventory");std::cout<<members<<" frozen member records and "<<items<<" frozen item records pass; whole families pending\n";
}
}
int main(int argc,char** argv){try{require(argc==5,"Expected ARM fixture, retail assets and frozen transports");replay(argv[1]);ownership(argv[2]);frozen(argv[3],argv[4]);std::cout<<"Reference ownership/unsafe alias checks pass\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
