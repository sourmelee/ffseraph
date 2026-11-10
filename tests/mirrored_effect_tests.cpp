#include "field_story.h"
#include "story_save.h"
#include "battle_effects.h"
#include "battle_render.h"
#include <iostream>

// Back attack (BC+0x7de8 bit 2): BattleDraw applies Flip(1), Translate(-490) to the whole scene,
// effects included (libjniproxy c:65466-65478). The effect raster must be the plain raster
// reflected about the 490 px battle area, and the scene renderer must draw it.
using namespace seraph;
namespace {
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& text){return int(text.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){require(bank==0,"Original story bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
}
int main(int argc,char** argv){try{
    require(argc==3,"Expected assets and frozen battle prefix");const std::filesystem::path root=argv[1];const auto c=readStoryCheckpoint(argv[2]);
    StoryReplay replay(c,c.assets,10,root,[&](auto& s){configure(s,root);});while(!replay.step()){}auto s=replay.take();
    auto& f=*s->scene.effects;const auto magic=s->battlePersistent.magic.at(45).view();const auto actor=s->battle.actor(0);
    const int id=s->battleEffects.play(root,f,s->resources,s->battle,s->battlePersistent,s->battleModels,4,magic.i16(0x46)-1,0,5,magic.u8(0x4e),(magic.u16(0x56)&2U)?0:7,actor.i32(0x17c));
    require(id>=0,"Retail effect could not allocate");
    const auto assets=prepareBattleRenderAssets(*s);const auto flags=s->battle.view().u32(0x7de8);
    unsigned rasters=0,scenes=0;std::size_t pixels=0;
    for(unsigned frame=0;frame<1000&&s->battleEffects.bindings.count(id);++frame){
        s->battleEffects.exec(f,s->resources,s->battle,s->battleModels,[](int){});
        if(!s->battleEffects.bindings.count(id)||frame%4)continue;
        ImagePixels plain{640,384,std::vector<std::uint8_t>(640*384*4)},mirrored=plain;
        s->battleEffects.draw(id,plain,f,s->resources);s->battleEffects.draw(id,mirrored,f,s->resources,true);++rasters;
        for(int y=0;y<384;++y)for(int x=0;x<490;++x){
            const auto p=std::size_t(y*640+x)*4,q=std::size_t(y*640+489-x)*4;
            if(plain.rgba[p+3])++pixels;
            for(unsigned k=0;k<4;++k)require(plain.rgba[p+k]==mirrored.rgba[q+k],"Mirrored effect raster is the reflection x -> 490-x");
        }
        // The whole back-attack scene draws, and differs from the front-facing one.
        const auto front=renderBattleStory(*s,assets,BattleRenderMode::startupInspection);
        s->battle.view().put32(0x7de8,flags|4U);
        const auto back=renderBattleStory(*s,assets,BattleRenderMode::startupInspection);
        s->battle.view().put32(0x7de8,flags);
        require(front.pixels.rgba!=back.pixels.rgba,"Back-attack scene is mirrored");++scenes;
    }
    require(rasters>=3&&scenes==rasters&&pixels>0,"Effect produced sampled pixels");
    std::cout<<"MIRRORED_EFFECTS: "<<rasters<<" rasters, "<<pixels<<" effect pixels reflected exactly; "<<scenes<<" back-attack scenes drawn\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
