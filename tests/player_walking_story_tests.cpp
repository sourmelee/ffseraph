#include "field_story.h"
#include "story_save.h"
#include "help_story_evidence.h"
#include <iostream>
#include <set>
#include <fstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>void rejects(F fn,const char* why){bool rejected=false;try{fn();}catch(const std::exception&){rejected=true;}require(rejected,why);}
void worldPass(const std::filesystem::path& fixture) {
    std::ifstream in(fixture);std::string header;std::getline(in,header);require(header=="SERAPH_WORLD_PASS_ARM_V1","World collision fixture header");unsigned count=0,d,a,fa,b,fb,player;int expected;
    while(in>>d>>a>>fa>>b>>fb>>player>>expected) {
        FieldTileMap m;m.start.width=m.start.height=5;m.layers.resize(1);m.layers[0].enabled=true;m.layers[0].tiles.assign(25,0);
        constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};m.layers[0].tiles[12]=1;m.layers[0].tiles[std::size_t(2+dy[d])*5+2+dx[d]]=2;
        std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0},{a,fa},{b,fb}};
        std::vector<FieldCollisionActor> actors(2);actors[0]={125,0xc43,{0,2,2},FieldCell{0,2,2},d,1,0,0};
        const auto actual=fieldMovePass(m,chips,actors,0,player,d,[](FieldCell){return std::optional<FieldContactEvent>{};});
        require(int(actual)==expected,"World collision differs from original ARM");++count;
    }
    require(in.eof() && count==512,"All512 original world collision cases must replay");
}
FieldEvent event(int id,std::vector<std::vector<std::uint8_t>> commands,int boot=0) {
    FieldEvent e{};e.header[0]=std::uint8_t(id>>8);e.header[1]=std::uint8_t(id);e.header[7]=1;e.header[8]=std::uint8_t(boot);
    for(const auto& bytes:commands)e.commands.push_back({100+e.commands.size(),bytes});return e;
}
void engineCommon() {
    Bytes c{std::vector<std::uint8_t>(256)};FieldSceneServices scene(c);FieldBanks banks(0);
    FieldEventLoop loop({event(270,{{0x6b,2,1,0,0,0,0,0,15},{0x57}}),event(271,{{0x6b,2,1,0,1,0,0,0,8},{0x57}},5)});
    require(loop.commonResult(270,banks,scene)==15 && banks.variable(2,1)==0 && !loop.rootCount(),"Engine common must run only its own root and return bank2:0");
    const auto trace=loop.trace().size();require(trace==2,"Immediate common keeps its original trace");
    require(loop.commonResult(270,banks,scene)==15 && loop.trace().size()==trace*2,"Common calls append to current pass trace");
    FieldEventLoop waiting({event(272,{{0x32,0,2},{0x6b,2,1,0,0,0,0,0,9},{0x57}})});
    require(waiting.commonResult(272,banks,scene)==15 && waiting.rootCount()==1,"Engine common wait must retain its root and current result");
    rejects([&]{waiting.commonResult(272,banks,scene);},"Active common stacking must stay explicit");
    waiting.tick(banks,{},scene);waiting.tick(banks,{},scene);require(!waiting.rootCount() && banks.variable(2,0)==9,"Normal event pass resumes an engine common's real wait");
    FieldEventLoop pending({event(273,{{0x42},{0x57}})});rejects([&]{pending.commonResult(273,banks,scene);},"Unsupported common service must remain pending");
    require(pending.rootCount()==1 && pending.trace().back().block==0,"Unsupported common packet cannot be acknowledged");
    rejects([&]{loop.commonResult(999,banks,scene);},"Missing common must stay explicit");
    rejects([&]{loop.commonResult(271,banks,scene);},"Automatic common stacking must stay explicit");
}
void run(const std::filesystem::path& root,bool counter) {
    FieldStoryRuntime s(root);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&](int bank,int id,int w){require(bank==0,"Actual message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    const std::set<unsigned> menu=counter?std::set<unsigned>{4488,4510,4686,4708,4862,4884}:std::set<unsigned>{4500,4504,4508,4512};
    const auto ready=counter?7866U:8226U;
    while(s.frame<ready){const auto frame=s.frame;const bool cancel=!counter && frame==4504;
        const bool confirm=!cancel && (opening.count(frame) || menu.count(frame) || (s.battleSceneEnd.completed && frame>=(counter?5040U:5306U) && frame%120==0));
        require(!s.tick(cancel?0x400000U:confirm?0x100000U:0U,confirm).service,"Story reached a new service before control");
    }
    require(worldMapInputReady(s) && !s.loop->rootCount(),"Original Map1 handoff changed");
    std::cout<<(counter?"Counter":"Established")<<" READY frame="<<s.frame<<" age="<<s.fieldScene.fbd0<<" player="<<s.actors->at(0)[A::x]<<','<<s.actors->at(0)[A::y]<<'\n';
    const auto beforeRandom=s.randomDraws;const auto battle=s.battle.words;const auto party=s.scene.partyMembers->ids();
    const auto members=s.battlePersistent.members;const auto lifecycle=s.lifecycle.size();unsigned endings=0;
    require(s.fieldScene.fbd0==14,"Original post-Help input delay changed");
    for(unsigned i=0;i<48;++i){
        require(!s.tick(i<24?0x40000U:0U).service,"Live step returned an unknown service");
        const auto& a=s.actors->at(0);const int expectedX=i<2?2128:i<26?2128+32*int((i-2)/6)+int(((i-2)%6+1)*32/6):2256;
        require(a[A::pixelX]==expectedX && a[A::pixelY]==2704,"Live keyboard/motor step timing differs from the original six-tick contract");
        if(s.playerControl.moveEnded){++endings;require(a[A::elapsed]==6 && a[A::duration]==6 && s.scene.mapChange->continueSource,"Move-end must retain its original timing and map-change source");
            require(std::count_if(s.scene.nextFrameTriggers.begin(),s.scene.nextFrameTriggers.end(),[](const auto& t){return t.type==0x13 && !t.parameter;})==1,"Move-end trigger must occur exactly once");}
        for(unsigned layer=0;layer<s.scroll.size();++layer){const auto& l=s.map.layers[layer];const auto& look=s.actors->at(unsigned(s.lookActorSlot));
            require(s.scroll[layer].base==std::array<int,2>{fieldCameraPosition(s.map.start.width,640,look[A::pixelX],look[A::offsetX],l.scrollX,s.map.clampCamera,s.map.optionDc34),fieldCameraPosition(s.map.start.height,384,look[A::pixelY],look[A::offsetY],l.scrollY,s.map.clampCamera,s.map.optionDc34)},"Live camera stopped following the original owner");}
    }
    require(endings==4 && s.randomDraws==beforeRandom+4 && s.actors->at(0)[A::x]==70,"Four steps must consume four real Rand(1) draws, including mid-step key release");
    require(s.battle.words==battle && s.scene.partyMembers->ids()==party && s.lifecycle.size()==lifecycle && s.mapId==1 && s.mapGeneration==12,"Walking changed battle/party/map ownership");
    for(const auto& [id,m]:members)require(s.battlePersistent.members.at(id).words==m.words,"Walking changed a healed persistent member");
    std::cout<<(counter?"Counter":"Established")<<" WALK verified frame="<<s.frame<<" four forward steps, release/completion, camera, members and RNG; original handoff="<<ready<<'\n';
    std::string boundary;
    if(counter) {
        // Continue real walking until the next original event asks for its
        // unimplemented reference. Retain the exact packet and completed prefix.
        for(unsigned i=0;i<24 && boundary.empty();++i)try{s.tick(0x10000U);}catch(const Unsupported& e){boundary=e.what();}
        require(boundary=="Field reference target 15 requires an unimplemented service at event 262 block 34 offset 3920","Walking must preserve the actual next common262 query");
        require(s.loop->trace().back().event==262 && s.loop->trace().back().block==34 && s.loop->trace().back().sourceOffset==3920,"Next walking stop lost packet provenance");
    } else {
        // Separate in-memory hazard fixture, not a retail asset/story mutation.
        auto& a=s.actors->at(0);const auto tile=s.map.layers[unsigned(a[A::layer])].tiles[std::size_t(a[A::y])*s.map.start.width+a[A::x]];
        s.chipAttributes[tile>>8][tile&255].b|=16U;
        a[A::action]=2;a[A::duration]=6;a[A::elapsed]=5;a[A::origin]=a[A::x]|(a[A::y]<<8);a[A::moveDirection]=0;
        try{s.tick();}catch(const Unsupported& e){boundary=e.what();}
        require(boundary=="Live damage-floor effects are not integrated","Damage-floor service must remain explicit");
    }
    std::cout<<"RETAIN frame="<<s.frame<<" player="<<s.actors->at(0)[A::x]<<','<<s.actors->at(0)[A::y]<<" rng="<<s.randomDraws<<" why="<<boundary<<'\n';
    const auto retained=storyStateFingerprint(s);rejects([&]{s.tick();},"Unsupported service must remain retained");require(storyStateFingerprint(s)==retained,"Retry changed retained state");

}
}
int main(int argc,char** argv){try{require(argc==3,"Expected original assets and collision fixture");worldPass(argv[2]);engineCommon();run(argv[1],true);run(argv[1],false);return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
