#include "field_story.h"
#include "story_save.h"
#include "battle_effects.h"
#include "battle_render.h"
#include <fstream>
#include <iostream>

// 0.1.211: btlanm bank 5 layers (EffectPlay, libjniproxy.so_new.c:85770). The image list's second
// half-word names a monster image (mon{id}_0 below 0x200) or a character image (id - 0x200), shared
// under reference key 0x5000000 | id. The summon effects 5/4 (Judgment Bolt) and 5/5 (Diamond Dust)
// must bind those images, draw them and release every reference when the effect ends.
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
    require(argc==3||argc==4,"Expected assets, frozen battle prefix and an optional snapshot path");
    const std::filesystem::path root=argv[1];const auto c=readStoryCheckpoint(argv[2]);
    {   // 0.1.215: SetAnimeData has no size. Empty bank-4 entries 9-12 read entry 13's record;
        // 4/97 sequence 5 reads its one loop from the start of the key table.
        const auto archive=Bytes::load(root/"btlanm_sp.dat");const auto next=battleAnimation(archive,4,13);
        for(unsigned entry:{9U,10U,11U,12U}){const auto empty=battleAnimation(archive,4,entry);
            require(empty.frames.size()==next.frames.size()&&empty.sequences.size()==next.sequences.size()&&empty.imageReferences==next.imageReferences,"An empty animation entry reads the next record");}
        const auto a=battleAnimation(archive,4,97);
        require(a.sequences.size()==6&&a.sequences[5].loops.size()==1&&a.sequences[0].keys.size()==1,"4/97 keeps its six sequences");
        const auto& loop=a.sequences[5].loops[0];const auto& key=a.sequences[0].keys[0];
        require(loop.start==key.duration&&loop.end==int(key.parts.size())&&loop.limit==0,"4/97 sequence 5 reads its loop from the key table");
        std::cout<<"btlanm empty entries alias the next record; 4/97 loop read from the key table\n";
    }
    unsigned effects=0,images=0;std::size_t pixels=0;
    for(const int entry:{4,5}) {
        StoryReplay replay(c,c.assets,10,root,[&](auto& s){configure(s,root);});while(!replay.step()){}auto s=replay.take();
        auto& f=*s->scene.effects;
        const auto before=f.textureReferences.size();
        const int id=s->battleEffects.play(root,f,s->resources,s->battle,s->battlePersistent,s->battleModels,5,entry,0,5,0,7,0);
        require(id>=0,"Summon effect could not allocate");++effects;
        const auto& binding=s->battleEffects.bindings.at(id);const auto& data=*f.controllers[id].data;
        std::vector<int> owned=binding.ownedReferences;unsigned bound=0;
        for(std::size_t i=0;i<data.layers.size();++i){const auto& l=data.layers[i];if(l.category||l.type!=3||l.bank!=5)continue;
            for(int t:binding.textures.at(i)){require(t>=0&&s->resources.effectImage(t)!=nullptr,"Bank-5 image list binds a loaded monster image");++bound;}}
        require(bound>0,"Summon effect has bank-5 image cells");images+=bound;
        require(f.textureReferences.size()==before,"Bank-5 images are not effect-image pack references");
        const auto assets=prepareBattleRenderAssets(*s);std::size_t drawn=0;unsigned frames=0;
        for(unsigned frame=0;frame<2000&&s->battleEffects.bindings.count(id);++frame){
            s->battleEffects.exec(f,s->resources,s->battle,s->battleModels,[](int){});++frames;
            if(!s->battleEffects.bindings.count(id)||frame%8)continue;
            ImagePixels raster{640,384,std::vector<std::uint8_t>(640*384*4)};s->battleEffects.draw(id,raster,f,s->resources);
            std::size_t n=0;for(std::size_t p=3;p<raster.rgba.size();p+=4)n+=raster.rgba[p]!=0;drawn+=n;
            if(argc==4&&entry==4&&frame==48){
                const auto scene=renderBattleStory(*s,assets,BattleRenderMode::startupInspection);
                std::ofstream out(argv[3],std::ios::binary);out<<"P6\n"<<scene.pixels.width<<' '<<scene.pixels.height<<"\n255\n";
                for(std::size_t p=0;p<scene.pixels.rgba.size();p+=4)out.write(reinterpret_cast<const char*>(&scene.pixels.rgba[p]),3);
            }
        }
        require(!s->battleEffects.bindings.count(id),"Summon effect ends");require(drawn>0,"Summon effect draws pixels");pixels+=drawn;
        for(int t:owned)require(s->resources.effectReferenceCount(t)==0,"Summon effect releases its monster image references");
        std::cout<<"effect 5/"<<entry<<": "<<bound<<" monster image cells, "<<frames<<" frames, "<<drawn<<" sampled pixels\n";
    }
    std::cout<<"SUMMON_EFFECTS: "<<effects<<" effects, "<<images<<" bank-5 image cells bound, "<<pixels<<" sampled pixels, references released\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
