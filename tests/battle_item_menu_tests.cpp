#include "battle_menu.h"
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
    const auto bytes=Bytes::load(path);const auto package=oracle::Reader(bytes).read();unsigned selects=0,starts=0,checks=0;
    for(const auto& test:package.at("document").at("cases").array) {
        const auto name=test.at("case").string();if(name!="selitem" && name!="skillstart" && name!="skillcheck")continue;
        const auto& state=test.at("state");auto bc=image(state.at("bc"),0x8140),gc=image(state.at("gc"),0x50000);
        auto cmds=image(state.at("commands"),unsigned(state.at("commands_size").number()));
        const auto cmd=unsigned(u(bc,0x6e28));const bool build=name=="skillstart" && test.at("args").at("build").number();
        if(name!="selitem") {
            if(name=="skillcheck" && u(bc,0x6e18)!=3)continue;
            if(name=="skillstart" && ((build && !(u(cmds,cmd*0x30+0x20)&1U)) || (!build && u(bc,0x6e18)!=3) || (build && bc[0x6e2d] && !test.at("args").at("keep").number())))continue;
        }
        auto expected=bc;patch(expected,test.at("expect").at("bc"));
        const auto originalActor=u(bc,0x6e20,8);require(originalActor>=0x200501a8,"Oracle menu actor");
        const auto slot=(originalActor-0x200501a8)/0x840;require(slot<13,"Oracle actor slot");
        BattleState b;auto v=b.view();for(unsigned k=0;k<bc.size();++k)v.put8(k,bc[k]);v.put64(0x6e20,battleActorHandle(int(slot)));
        for(unsigned i=0;i<8;++i)expected[0x6e20+i]=std::uint8_t(battleActorHandle(int(slot))>>(i*8));
        BattlePersistentState game;records(game.commands,cmds,unsigned(cmds.size()/0x30),0x30);
        records(game.items,gc,640,0x60,0x25380);
        records(game.magic,image(state.at("magic"),unsigned(state.at("magic_size").number())),unsigned(state.at("magic_size").number()/0x58),0x58);
        const auto counts=0x21734U+0xa00U*unsigned(u(gc,0x21730));
        BattleMenuServices services;services.itemCount=[&](int id){return int(u(gc,counts+4*unsigned(id)));};
        services.makeItemList=[&]{std::vector<int> list;for(unsigned i=0;i<u(gc,0x17654);++i)list.push_back(int(u(gc,0x1766c+4*i)));return list;};
        services.prepareItemList=[](bool){};std::vector<std::pair<std::string,int>> hooks;
        services.startTarget=[&](unsigned flags){hooks.emplace_back("StartSelectTarget",int(flags));};
        services.endMenu=[&](bool yes){hooks.emplace_back("EndBattleMenu",int(yes));};
        if(name=="selitem") {
            const auto& args=test.at("args");const auto ret=selectBattleItem(b,game,services,int(args.at("item").number()),args.at("keep").number()!=0);
            require(int(ret)==test.at("expect").at("ret").number(),"SelectItem ARM return differs");
            const auto& exp=test.at("expect").at("hooks").array;require(hooks.size()==exp.size(),"SelectItem hook count differs");
            for(unsigned i=0;i<hooks.size();++i)require(hooks[i]==std::make_pair(exp[i].at(0).string(),int(exp[i].at(1).number())),"SelectItem hook differs");++selects;
        } else if(name=="skillstart") {startBattleItemMenu(b,game,services,build,test.at("args").at("keep").number()!=0);++starts;}
        else {checkBattleItemMenu(b,services);++checks;}
        for(unsigned k=0;k<expected.size();++k)if(v.u8(k)!=expected[k])throw std::runtime_error(name+" ARM image differs at "+std::to_string(k));
    }
    require(selects==24 && starts>0 && checks>0,"Original Item subset was not replayed");
    std::cout<<"Original ARM: SelectItem="<<selects<<" item skillstart="<<starts<<" skillcheck="<<checks<<"; complete BC images, selection returns/hooks; widget allocation not claimed\n";
}
void layout(FieldStoryRuntime& s,const StoryMessages& messages) {
    auto* owner=&s;const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&,owner,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
    s.scene.messageLayout=[&,owner,width](int,int id,int w){const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};
}
void live(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);layout(s,messages);
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    while(s.frame<5000){const auto v=s.battle.view();if(s.battleGame.current==4 && v.u8(0x6e0d) && v.i32(0x6e18)==1 && v.i32(0x6e30)<=0)break;const bool key=opening.count(s.frame)!=0;s.tick(key?0x100000U:0,key);}
    require(s.frame<5000,"Real battle menu never opened");auto v=s.battle.view();int itemRow=-1,changeRow=-1;
    for(int i=0;i<v.i32(0x6e80);++i){const int id=v.i32(0x6e84+4*i);if(id==2)itemRow=i;if(id==4)changeRow=i;}
    std::cout<<"Live menu frame="<<s.frame<<" Item row="<<itemRow<<" Change row="<<changeRow<<'\n';require(itemRow>=0 && changeRow>=0,"Real first menu omitted Item/Change");
    auto press=[&](unsigned key){s.tick(key,key==0x100000U);s.tick();};
    for(int i=0;i<itemRow;++i)press(0x80000U);press(0x100000U);
    require(v.i32(0x6e18)==3 && !v.u8(0x7c4c) && !s.retainedBoundary,"Item must open its real list");
    const auto count=v.i32(0x6fc8);std::cout<<"Live Item count="<<count<<" rows="<<s.battleControls.rows[1].values.size()<<'\n';
    for(unsigned i=0;i<10;++i)s.tick();press(0x400000U);
    require(v.i32(0x6e18)==1 && !s.battle.actor(0).u32(0x4d0),"Item Back must restore commands and clear play kind");
    // Separate in-memory inventory fixture: select a real Potion, cancel its
    // target, and restore the untouched retail bag before testing Change.
    auto& bag=*s.banks.inventory;const auto original=bag;int potion=-1;
    for(unsigned i=0;i<s.battleControls.items.size();++i)if(s.battleControls.items[i][0]=="Potion")potion=int(i);
    require(potion>0,"Retail Potion name owner");bag.counts[bag.activeBag][potion]=3;bag.slots[bag.activeBag][0]=potion;
    press(0x100000U);require(v.i32(0x6e18)==3,"Reopen Item must keep command cursor");
    auto& rows=s.battleControls.rows[1];const auto found=std::find(rows.values.begin(),rows.values.end(),potion);require(found!=rows.values.end(),"MakeListToCommand omitted the actual usable Potion");
    rows.cursor=int(found-rows.values.begin());const auto stock=bag.counts;const auto random=s.battlePersistent.random.used();
    press(0x100000U);require(v.u8(0x7c4c) && s.battle.actor(0).i32(0x47c)==potion && s.battle.actor(0).i32(0x4d0)==2,"Potion must record the real item/play kind and open its original target class");
    for(unsigned i=0;i<3;++i)s.tick();press(0x400000U);
    require(v.i32(0x6e18)==3 && !v.u8(0x7c4c) && bag.counts==stock && s.battleControls.rows[1].cursor==int(found-rows.values.begin()),"Target Back must retain Item cursor and quantities");
    press(0x400000U);bag=original;
    require(s.battlePersistent.random.used()==random,"Item selection/cancel must not consume battle RNG");
    // The completed Change action must also return after the real Item/cancel corridor.
    for(int i=itemRow;i<changeRow;++i)press(0x80000U);press(0x100000U);
    if(v.u8(0x7c4c)){for(unsigned i=0;i<3;++i)s.tick();press(0x100000U);}
    bool changed=false,settled=false;
    for(unsigned i=0;i<500&&!settled;++i){s.tick();const auto a=s.battle.actor(0);changed|=a.i32(0xa0)==1;
        settled=changed&&!a.u8(0x504)&&!s.battleModels[0].placement.moving;}
    std::cout<<"Change frame="<<s.frame<<" row="<<s.battle.actor(0).i32(0xa0)<<" settled="<<settled<<'\n';
    require(changed&&settled&&!s.retainedBoundary&&s.battle.actor(0).i32(0x63c)==412&&s.battleModels[0].placement.current==s.battleModels[0].placement.home,
        "Change must complete its native row/home movement and parent action after Item cancellation");
    const auto frame=s.frame;s.tick();require(!s.retainedBoundary&&s.frame==frame+1,"Returned Change command must resume the actual battle");
}
}
int main(int argc,char** argv){try{require(argc==3,"Expected assets and committed menu fixture");oracleCases(argv[2]);live(argv[1]);return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
