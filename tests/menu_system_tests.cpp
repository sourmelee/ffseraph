#include "field_menu.h"
#include "story_save.h"
#include "audio_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool value,const char* why){if(!value)throw std::runtime_error(why);}
std::array<int*,10> fields(BattlePersistentState& g){return {&g.configBgmVolume,&g.configSeVolume,&g.configMovement,&g.configSoundtrack,&g.configFixScreen,&g.configActive,&g.configBattleSpeed,&g.configMessageSpeed,&g.configCommandMemory,&g.configCursor};}
struct Output:AudioOutput {
    std::array<float,3> gains{1,1,1};float masterGain=0;unsigned starts=0,stops=0;
    void play(unsigned,std::shared_ptr<const AudioClip>,bool)override{++starts;}
    void stop(unsigned)override{++stops;}
    void gain(unsigned k,float g)override{gains.at(k)=g;}
    bool playing(unsigned)const override{return false;}
    std::uint64_t framesPlayed(unsigned)const override{return 0;}
    void pause(bool)override{}
    void master(float g)override{masterGain=g;}
};
}
int main(int argc,char** argv){try{
    check(argc==3,"Expected original fixture and isolated work directory");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_MENU_SYSTEM_ARM_V1","Fixture version");unsigned configs=0,menus=0;
    while(std::getline(in,line)){
        std::istringstream row(line);char kind;row>>kind;
        if(kind=='C'){
            int id,bgm,se;row>>id>>bgm>>se;BattlePersistentState g;for(auto p:fields(g))row>>*p;
            std::array<int,10> expected;for(auto& v:expected)row>>v;
            fieldConfigVolumes(g,bgm,se);fieldConfigChoice(g,id);const auto actual=fields(g);
            for(unsigned i=0;i<10;++i)if(*actual[i]!=expected[i]){std::cerr<<"Config id="<<id<<" field="<<i<<" actual="<<*actual[i]<<" expected="<<expected[i]<<'\n';throw std::runtime_error("Original ConfigFunc state differs");}
            ++configs;
        }else if(kind=='M'){
            int selected,save,result;unsigned key,mask;row>>selected>>key>>mask>>save>>result;std::array<int,4> expected;for(auto& v:expected)row>>v;int n;row>>n;std::vector<int> sounds(n);for(auto& v:sounds)row>>v;
            FieldMenu menu;menu.systemEnabled=true;auto v=menu.state.view();v.put8(0,1);v.put32(4,1);v.put32(8,20);v.put32(0x1c,mask);v.put32(0x20,selected);v.put32(0x38,2);
            BattlePersistentState g;FieldSystemMenuServices system{g,[&]{return save!=0;},[](auto){throw std::runtime_error("Selection cannot perform host I/O");}};
            std::array<int,8> ids;ids.fill(-1);std::vector<int> actualSounds;
            menu.step(key,0,ids,[](int){},[&](int id){actualSounds.push_back(id);},{},nullptr,nullptr,&system);
            unsigned i=0;for(int off:{0x14,0x20,0x38,0x40})check(v.i32(off)==expected[i++],"Original MenuSelectFunc scalar state differs");
            check(actualSounds==sounds,"Original MenuSelectFunc sound calls differ");check((v.i32(4)==2)==(result!=0),"Original main-menu close result differs");++menus;
        }else throw std::runtime_error("Unknown menu-system row");
        check(bool(row),"Incomplete native row");
    }
    check(configs==464&&menus==48,"Complete original matrix");
    const std::filesystem::path work=argv[2];std::filesystem::create_directories(work);
    for(const char* name:{"bgm_loop.dat","se_setting.dat"}){std::ofstream out(work/name,std::ios::binary);const char bytes[]{0,1,0};out.write(bytes,3);}
    auto sink=std::make_unique<Output>();auto* output=sink.get();AudioRuntime audio(work,std::move(sink));
    audio.setCategoryVolumes(25,75);check(output->gains==std::array<float,3>{0.25f,0.75f,0.75f}&&output->masterGain==0.5f,"Category volumes must remain independent of master gain");
    audio.setMuted(true);audio.setCategoryVolumes(60,20);check(output->masterGain==0&&output->gains==std::array<float,3>{0.6f,0.2f,0.2f},"Muted category changes lost their independent gains");
    audio.setMuted(false);check(output->masterGain==0.5f&&!output->starts&&!output->stops,"Changing volume must not restart or stop channels");
    audio.setCategoryVolumes(-10,120);check(output->gains==std::array<float,3>{0,1,1},"Host output range clamp");
    StoryJournal journal;StoryInput input;input.kind=StoryInput::Kind::fieldMenuSystem;input.amount=1;journal.append(input);input.kind=StoryInput::Kind::menuHostAcknowledgement;input.amount=2;journal.append(input);input.kind=StoryInput::Kind::menuSoundtrack;input.amount=0;journal.append(input);check(journal.ticks==0,"Host metadata must not advance game ticks");
    std::cout<<configs<<" original config states / "<<menus<<" original menu selections / audio and journal integration passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
