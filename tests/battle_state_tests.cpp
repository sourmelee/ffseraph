#include "battle_state_replay.h"
#include "field_battle.h"
#include <iostream>
#include <limits>
using namespace seraph;
using namespace battle_test;
namespace {
template<class F> void bounds(F f) {
    try {f();} catch(const std::out_of_range&) {return;}
    throw std::runtime_error("Unsafe image access was accepted");
}
void ownership() {
    BattleEncounter b;b.words.fill(0xa5c37e19);
    auto a=b.actor(12);a.put32(0x30,0x100000001ULL);
    require(a.u32(0x30)==1 && b.at(BattleState::actorBase+12*0x840+0x30)==1,"Actor and handover use different owners");
    require(b.actor(11).u32(0x30)==0xa5c37e19 && b.at(0x7dec)==0xa5c37e19,"Actor write damaged other owners");
    a.put16(3,0x123456);require(a.u16(3)==0x3456,"Unaligned halfword wrap");
    a.put64(7,0xfedcba9876543210ULL);require(a.u64(7)==0xfedcba9876543210ULL,"Unaligned pointer word");
    a.put8(0x114,0x180);a.put16(0x4e,0xffff);a.put32(0xb4,0x80000000U);
    require(a.i8(0x114)==-128 && a.i16(0x4e)==-1 && a.i32(0xb4)==INT32_MIN,"Signed byte/halfword/word interpretation");
    const auto old=b.at(0x6e34);b.setAutoOn(3);
    require(b.autoOn()==3 && ((b.at(0x6e34)^old)&~0xff00U)==0,"Auto toggle duplicated/clobbered neighboring byte");
    b.view().put8(0x6e35,0);require(b.autoOn()==0,"Raw and named Auto aliases differ");
    auto copy=b;copy.actor(12).put32(0x30,9);
    require(b.actor(12).u32(0x30)==1 && copy.actor(12).u32(0x30)==9,"Copied owner views alias original");
    bounds([&]{b.actor(13);});bounds([&]{a.put32(0x83f,0);});bounds([&]{a.u64(0x839);});bounds([&]{b.at(1);});bounds([&]{b.at(0x8bc8);});
    Bytes patch;patch.data={1,2};const auto before=a.bytes().data;
    bounds([&]{a.copy(0x83f,patch);});require(before==a.bytes().data,"Failed bulk write partially mutated actor");
    // Slot8 TARGET_SAVE counts overlap init-hook bytes in the real owner.
    b.view().put32(0x89cc+112*4,0x44332211);
    require(b.view().u8(0x8b8c)==0x11 && b.view().u8(0x8b8d)==0x22,"TARGET_SAVE alias lost");
    b.view().put8(0x8b8d,0xaa);require(b.at(0x8b8c)==0x4433aa11,"Init-hook alias lost");
}
void handles() {
    require(!battleActorSlot(0),"Null actor handle");
    for(int i=-6;i<=12;++i) if(i!=-1) require(battleActorSlot(battleActorHandle(i))==i,"Portable/pseudo actor handle roundtrip");
    require(battleActorHandle(-1)==0,"Minus-one null target encoding");
    bounds([]{battleActorHandle(13);});bounds([]{battleActorHandle(-7);});bounds([]{battleActorSlot(14);});
}
void randomStream() {
    BattleRandom r;require(r.rand(0)==0 && r.used()==0,"Rand0 consumed production input");
    try {r.rand(10);throw std::runtime_error("Missing production RNG silently used fixture zero");} catch(const Unsupported&) {}
    require(r.used()==0,"Missing RNG consumed input");
    r.inject({0xffffffffU,0x80000000U,0xfffffffdU});
    require(r.rand(10)==7 && r.rand(-3)==0 && r.rand(INT32_MIN)==0x7ffffffd,"Mask/sign/INT_MIN Rand behavior");
    require(r.used()==3 && r.rand(0)==0 && r.used()==3,"Rand0 consumed injected stream");
    require(r.rand(17)==0 && r.used()==4,"Explicit fixture zero extension");
    unsigned calls=0;r.source([&]{++calls;return 0xffffffffU;});
    require(r.injected().empty() && r.used()==0 && r.rand(-10)==7 && calls==1 && r.used()==1,"Production shared source after injection");
    require(r.rand(0)==0 && calls==1,"Production Rand0 called GetRand");
}
Node equipRoundtrip(const Node& d) {
    MemberStatusImage member;unruns(member.view(),d.at("member"));
    std::map<int,BattleItemImage> items;tables(items,d.at("items"));
    std::map<int,std::vector<std::int64_t>> abilities;
    for(const auto& [k,v]:d.at("abilities").object) for(const auto& n:v.array) abilities[std::stoi(k)].push_back(n.number());
    std::map<int,std::int64_t> mods;for(const auto& [k,v]:d.at("mods").object) mods[std::stoi(k)]=v.number();
    std::array<std::uint32_t,3> flags{std::uint32_t(d.at("f124").number()),std::uint32_t(d.at("flags12c").number()),std::uint32_t(d.at("job_mask").number())};
    std::vector<std::int64_t> recollect;for(const auto& n:d.at("recollect").array) recollect.push_back(n.number());
    auto out=object();out.object["member"]=runs(member.view());out.object["items"]=tables(items);
    auto ab=object();for(const auto& [k,v]:abilities) {auto n=array();for(const auto x:v) n.array.push_back(number(x));ab.object[std::to_string(k)]=n;}out.object["abilities"]=ab;
    auto md=object();for(const auto& [k,v]:mods) md.object[std::to_string(k)]=number(v);out.object["mods"]=md;
    out.object["f124"]=number(flags[0]);out.object["flags12c"]=number(flags[1]);out.object["job_mask"]=number(flags[2]);
    auto rc=array();for(const auto x:recollect) rc.array.push_back(number(x));out.object["recollect"]=rc;return out;
}
}
int main(int argc,char** argv) {
    unsigned decoded=0,failed=0;std::map<std::string,unsigned> counts;
    try {
        require(argc==2,"Expected frozen routine FOV");ownership();handles();randomStream();
        std::cout<<"Native owner/alias/bounds, portable handles and RNG edge groups passed\n";
        const auto package=oracle::load(argv[1]);const auto& d=package.at("document");
        require(package.at("sha256").string()=="110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae","Routine input differs from frozen checkpoint");
        std::cout<<"SOURCE "<<package.at("source").string()<<" sha256="<<package.at("sha256").string()<<'\n';
        for(const auto& v:d.at("cases").array) {
            const auto family=v.at("case").string();
            try {
                const auto& input=v.at("state");auto s=decode(input);const auto out=encode(s,input);
                for(const auto& [k,n]:input.object) require(out.object.count(k) && same(n,out.at(k)),"Routine state roundtrip differs at "+family+"."+k);
                require(same(input,out),"Routine state keys differ");
                require(s.game.random.used()==0,"State intake consumed random input");
                // Only stream transport is checked here, not the routine's draw sites.
                const auto draws=unsigned(v.at("expect").at("rand_used").number());
                for(unsigned i=0;i<draws+2;++i) {
                    const auto expected=i<input.at("rand").array.size()?std::uint32_t(input.at("rand").at(i).number())&0x7fffffffU:0;
                    require(s.game.random.rand(INT32_MIN)==expected,"Fixture RNG stream differs");
                    const auto used=s.game.random.used();require(s.game.random.rand(0)==0 && s.game.random.used()==used,"Fixture Rand0 consumed input");
                }
                ++decoded;++counts[family];
            } catch(const std::exception& e) {++failed;if(failed<=12) std::cerr<<"FAIL "<<family<<": "<<e.what()<<'\n';}
        }
        for(const auto& v:d.at("equip").array) {require(same(v.at("state"),equipRoundtrip(v.at("state"))),"Equipment-state intake differs");++decoded;++counts["equip-input"];}
        for(const auto& v:d.at("loaders").array) {
            // Transport the original output image; no loader routine is executed.
            const auto kind=v.at("which").string();const auto bytes=hex(v.at("struct").string());
            BattleImage<0x60> storage;unsigned size=kind=="item"?0x60:kind=="magic"?0x58:0x50;
            require(kind=="item" || kind=="magic" || kind=="monster","Unknown loader image");
            require(bytes.data.size()==size,"Loader image width differs");
            BattleImageView view(storage.words.data(),0,size);view.copy(0,bytes);
            require(hex(view.bytes())==v.at("struct").string() && hex(hex(v.at("body").string()))==v.at("body").string(),"Loader image/body transport differs");
            ++decoded;++counts["loader-image"];
        }
        for(const auto& [family,n]:counts) std::cout<<"  "<<family<<": "<<n<<" decoded (state intake only)\n";
    } catch(const std::exception& e) {++failed;std::cerr<<"ERROR "<<e.what()<<'\n';}
    std::cout<<"Battle state intake: "<<decoded<<" decoded, "<<failed<<" failures; no gameplay pass-count change\n";
    return failed?1:0;
}
