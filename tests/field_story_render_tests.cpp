#include "field_story_render.h"
#include <algorithm>
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
void fade() {
    Bytes c;c.data.resize(0x100);c.data[0x69]=1;
    FieldFade f;f.state=2;f.type=0;f.color=0x000000ff;f.progress=5;f.duration=10;
    require(fieldFadeLayers(f,c)==std::vector<std::uint32_t>{0x0000007f},"Original fade integer alpha");
    ImagePixels image{1,1,{100,100,100,255}};drawFieldFade(image,f,c);
    require(image.rgba==std::vector<std::uint8_t>{50,50,50,255},"Fade raster alpha");
    f.flashCount=1;f.flashColor=0xff0000ff;drawFieldFade(image,f,c);
    require(image.rgba==std::vector<std::uint8_t>{255,0,0,255},"Flash order/mask");
    f.flashCount=2;require(fieldFadeLayers(f,c).size()==1,"Original flash count mask");
}
void background(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto c=Bytes::load(root/"field_constant.dat");
    // Isolated presentation fixture: remove coverage to observe the map fill.
    for(auto& plane:s.map.layers) plane.enabled=false;
    for(unsigned i=0;i<64;++i) s.actors->at(i)[FieldActor::flags]=0;
    s.map.images.farEnabled=false;s.map.color=0xff123456U;
    auto image=renderFieldStory(s,c).pixels;
    require(image.rgba[0]==0x12 && image.rgba[1]==0x34 && image.rgba[2]==0x56 && image.rgba[3]==255,"Map fill ignored serialized ARGB owner");
    s.map.color=0x000000ffU;image=renderFieldStory(s,c).pixels;
    require(image.rgba[0]==0 && image.rgba[1]==0 && image.rgba[2]==0,"Transparent map fill became opaque blue");
    s.actors->at(0)[FieldActor::flags]|=0xc00;s.characterAnimations[0].clock.sequence=100000;
    image=renderFieldStory(s,c).pixels;require(image.rgba[0]==0,"Original invalid-sequence drawing guard failed");
}
void live(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto c=Bytes::load(root/"field_constant.dat");const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    s.scene.sentenceLayout=[&](int id,int width){return sentenceLines(fieldNameText(messages.records.at(std::size_t(id)).text,s.names),width,[](const auto& t){return int(t.size())*10;});};
    s.scene.messageLayout=[&](int bank,int id,int width) {
        require(bank==0,"Actual opening message bank");const auto& text=messages.records.at(std::size_t(id));
        return FieldMessageContent{sentenceLines(fieldNameText(text.text,s.names),width,[](const auto& t){return int(t.size())*10;}),fieldNameText(text.speaker,s.names)};
    };
    const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    std::set<int> maps;unsigned renders=0;bool stopped=false;
    auto render=[&] {
        const auto frame=s.frame,generation=s.mapGeneration,draws=s.randomDraws;const auto battle=s.battle.words;
        const auto actors=s.actors->slots();const auto triggers=s.scene.nextFrameTriggers;const auto* loop=s.loop.get();
        std::array<float,64> phases{};for(unsigned i=0;i<64;++i) phases[i]=s.characterAnimations[i].clock.phase;
        const auto image=renderFieldStory(s,c);
        for(unsigned i=0;i<16;++i) s.scene.sentences.drawLines(int(i));
        require(image.pixels.width==640 && image.pixels.height==384 && image.pixels.rgba.size()==640*384*4,"Live canvas dimensions");
        require(s.frame==frame && s.mapGeneration==generation && s.randomDraws==draws && s.battle.words==battle && s.loop.get()==loop && s.scene.nextFrameTriggers.size()==triggers.size(),"Drawing advanced live game ownership");
        for(unsigned i=0;i<64;++i) require(s.actors->at(i).words==actors[i].words && s.characterAnimations[i].clock.phase==phases[i],"Drawing mutated actors/animation phase");
        if(maps.insert(s.mapId).second) {
            if(s.mapId==1){
                const auto expanded=renderFieldStoryArea(s,c,{-160,-96,960,576}).pixels;
                require(expanded.width==960 && expanded.height==576,"Expanded map dimensions");
                for(int y=0;y<384;++y)for(int x=0;x<640;++x)for(int k=0;k<4;++k)
                    require(expanded.rgba[((y+96)*960+x+160)*4+k]==image.pixels.rgba[(y*640+x)*4+k],"Expanding map changed the central view");
                const auto mode=s.work.miniMapMode;const auto zoom=s.work.selection[17];
                s.work.miniMapMode=1;s.work.selection[17]=3000;
                require(renderFieldView(s,c).pixels.rgba==image.pixels.rgba,"Fractional world zoom did not snap to 1x");
                s.work.selection[17]=1800;const auto enlarged=renderFieldView(s,c).pixels;
                for(int y=0;y<384;++y)for(int x=0;x<640;++x)for(int k=0;k<4;++k)
                    require(enlarged.rgba[(y*640+x)*4+k]==image.pixels.rgba[((y/2+96)*640+x/2+160)*4+k],"World pixels are not exact 2x blocks");
                require(s.work.selection[17]==1800,"Presentation mutated original zoom owner");
                s.work.miniMapMode=mode;s.work.selection[17]=zoom;
                std::cout<<"Expanded Map1 central crop and integer world zoom pass\n";
            }
            std::cout<<"RENDER frame="<<s.frame<<" map="<<s.mapId<<" layers="<<image.layers.size()<<" actors="<<image.actors.size()<<" far="<<image.farBindings<<'\n';
        }
        ++renders;
    };
    render();
    for(unsigned i=0;i<5000;++i) {
        const bool key=inputs.count(i)!=0;
        try {const auto result=s.tick(key?0x100000U:0U,key);require(!result.service,"Renderer path reached an unimplemented field service");}
        catch(const Unsupported& e) {require(std::string(e.what()).find("pre-damage prefix")!=std::string::npos,"Unexpected live gameplay boundary");stopped=true;}
        render();if(s.frame==4369) stopped=true;if(stopped) break;
    }
    require(stopped && s.frame==4369 && s.mapId==300 && s.battleGame.current==4 && s.mapGeneration==9 && s.battleFade.frames==10 && s.battleFade.groupPreparations==10 && !s.battleFade.mainPending && s.battleMain.completedFrames==84 && !s.battleMain.schedulerPending && s.battle.view().i32(0x6de8)==2 && s.battle.view().i32(0x6dec)==2 && s.battle.view().u32(0x7dbc)==94 && !s.battle.view().u64(0x6df0) && !s.battle.view().u32(0x6df8),"Rendering changed the actual completed fade/caller boundary");
    require(maps==std::set<int>{0,1,100,101,200,300},"Rendered a synthetic or missing map");
    const auto image=renderFieldStory(s,c);require(image.pixels.rgba==renderFieldStory(s,c).pixels.rgba,"Repeated retained-boundary drawing differs");
    require(!image.layers.empty() && s.battlePersistent.members.size()==21,"Retained Map300 scene or member provenance lost");
    require(s.battleOpeningStage && s.battleScene.initialized && !s.resources.chips()[0] && !s.resources.palette.controllers.texture(108).valid,"Stop raster must survive original shared texture release");
    require(image.pixels.rgba==s.battleOpeningStage->pixels.rgba,"Stop raster differs from actual captured field stage");
    require(s.battleModels[0].clock.phase==19 && s.battleModels[5].clock.phase==1 && s.battleInit.playerBeforeModel->executions==85 && s.battleEnemies.objects[0]->executions==85 && s.battle.view().i32(0x816c)==48 && s.battle.view().i32(0x8170)==1 && s.battle.view().u64(0x8198)==21 && !s.battle.view().u32(0x7df8) && !s.battle.view().u32(0x7df4) && s.battlePersistent.random.used()==5,"Field painting changed live fade ownership, grouping, waits or RNG");
    std::cout<<renders<<" read-only live frame render calls; historical prefix4369/Map300 retained\n";
}
}
int main(int argc,char** argv) {
    try {require(argc==2,"Expected original assets");fade();background(argv[1]);live(argv[1]);std::cout<<"3 grouped presentation/live corridor cases, 0 failures\n";return 0;}
    catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
