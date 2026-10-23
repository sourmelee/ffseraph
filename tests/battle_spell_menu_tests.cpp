#include "battle_spells.h"
#include "battle_controls.h"
#include "field_story.h"
#include "story_save.h"
#include "oracle_data.h"
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void require(bool b,const char* s){if(!b)throw std::runtime_error(s);}
std::vector<std::uint8_t> image(const oracle::Node& runs,std::size_t size) {
    std::vector<std::uint8_t> out(size);
    for(const auto& r:runs.array){const auto off=std::size_t(r.at(0).number());const auto& hex=r.at(1).string();
        require(off+hex.size()/2<=size,"Oracle image bounds");
        for(std::size_t i=0;i<hex.size();i+=2)out[off+i/2]=std::uint8_t(std::stoul(hex.substr(i,2),nullptr,16));}
    return out;
}
void patch(std::vector<std::uint8_t>& out,const oracle::Node& runs) {
    for(const auto& r:runs.array){const auto off=std::size_t(r.at(0).number());const auto& hex=r.at(1).string();
        for(std::size_t i=0;i<hex.size();i+=2)out.at(off+i/2)=std::uint8_t(std::stoul(hex.substr(i,2),nullptr,16));}
}
std::uint64_t u(const std::vector<std::uint8_t>& b,unsigned at,unsigned n=4){std::uint64_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint64_t(b.at(at+i))<<(8*i);return v;}
template<class T>void records(std::map<int,T>& out,const std::vector<std::uint8_t>& bytes,unsigned count,unsigned size,unsigned base=0) {
    for(unsigned i=0;i<count;++i){T rec;auto v=rec.view();for(unsigned k=0;k<size;++k)v.put8(k,bytes.at(base+i*size+k));out.emplace(int(i),std::move(rec));}
}
void oracleCases(const std::filesystem::path& path) {
    const auto bytes=Bytes::load(path);const auto package=oracle::Reader(bytes).read();unsigned starts=0,checks=0;
    for(const auto& test:package.at("document").at("cases").array) {
        const auto name=test.at("case").string();if(name!="skillstart" && name!="skillcheck")continue;
        const auto& state=test.at("state");auto bc=image(state.at("bc"),0x8140),gc=image(state.at("gc"),0x50000);
        auto cmds=image(state.at("commands"),unsigned(state.at("commands_size").number()));
        const auto cmd=unsigned(u(bc,0x6e28));const bool build=name=="skillstart" && test.at("args").at("build").number();
        if(name=="skillcheck" && u(bc,0x6e18)!=2)continue;
        if(name=="skillstart" && ((build && (u(cmds,cmd*0x30+0x20)&1U)) || (!build && u(bc,0x6e18)!=2)))continue;
        auto expected=bc;patch(expected,test.at("expect").at("bc"));
        const auto originalActor=u(bc,0x6e20,8);require(originalActor>=0x200501a8,"Oracle menu actor");
        const auto slot=(originalActor-0x200501a8)/0x840;require(slot<13,"Oracle actor slot");
        BattleState b;auto v=b.view();for(unsigned k=0;k<bc.size();++k)v.put8(k,bc[k]);v.put64(0x6e20,battleActorHandle(int(slot)));
        for(unsigned i=0;i<8;++i)expected[0x6e20+i]=std::uint8_t(battleActorHandle(int(slot))>>(i*8));
        BattlePersistentState game;records(game.commands,cmds,unsigned(cmds.size()/0x30),0x30);
        records(game.members,gc,24,0x4c4,0x1a180);
        const auto ptr=u(bc,0x1a8+slot*0x840+8,8);require(ptr>=0x2001a180,"Native member pointer");const auto member=(ptr-0x2001a180)/0x4c4;
        v.put64(0x1a8+slot*0x840+8,member+1);for(unsigned i=0;i<8;++i)expected[0x1a8+slot*0x840+8+i]=std::uint8_t((member+1)>>(i*8));
        records(game.items,gc,640,0x60,0x25380);
        records(game.magic,image(state.at("magic"),unsigned(state.at("magic_size").number())),unsigned(state.at("magic_size").number()/0x58),0x58);
        const auto counts=0x21734U+0xa00U*unsigned(u(gc,0x21730));
        BattleMenuServices services;services.itemCount=[&](int id){return int(u(gc,counts+4*unsigned(id)));};
        services.makeItemList=[&]{std::vector<int> list;for(unsigned i=0;i<u(gc,0x17654);++i)list.push_back(int(u(gc,0x1766c+4*i)));return list;};
        services.prepareItemList=[](bool){};std::vector<std::pair<std::string,int>> hooks;
        services.startTarget=[&](unsigned flags){hooks.emplace_back("StartSelectTarget",int(flags));};
        services.endMenu=[&](bool yes){hooks.emplace_back("EndBattleMenu",int(yes));};
        services.updateItemRows=[]{};services.firstItemRow=[](int){};
        if(name=="skillstart") {startBattleSpellMenu(b,game,services,build,test.at("args").at("keep").number()!=0);++starts;}
        else {checkBattleSpellMenu(b,game);++checks;}
        for(unsigned k=0;k<expected.size();++k)if(v.u8(k)!=expected[k])throw std::runtime_error(name+" ARM image differs at "+std::to_string(k));
    }
    require(starts>0&&checks>0,"Original spell menu subset missing");
    std::cout<<"Original spell menu complete BC images: starts="<<starts<<" checks="<<checks<<"; prescribed original scratch list; widget allocation excluded\n";
}
}
int main(int argc,char** argv){try{require(argc==3,"Expected exact pinned menu fixture and retail messages");oracleCases(argv[1]);BattleControls labels;const auto messages=Bytes::load(argv[2]);loadBattleControlMessages(labels,messages,1);const auto original=labels.spells;loadBattleControlMessages(labels,messages,1);require(labels.spells==original&&labels.spells.size()==512&&labels.spells[1][0]=="Cure","Repeated battle message loads must replace spell labels");std::cout<<"Repeated retail message load preserved512 spell labels\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
