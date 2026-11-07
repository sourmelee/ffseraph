#include "field_story.h"
#include "story_save.h"
#include "battle_effects.h"
#include "battle_spells.h"
#include <fstream>
#include <iostream>
using namespace seraph;
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& text){return int(text.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){require(bank==0,"Original story bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
int main(int argc,char** argv){try{
    const bool weaponStatus=argc==5&&std::string(argv[4])=="weapon-status";
    require(argc==4||weaponStatus,"Expected assets, frozen prefix, report path and optional weapon-status family");const std::filesystem::path root=argv[1];const auto c=readStoryCheckpoint(argv[2]);
    StoryReplay replay(c,c.assets,10,root,[&](auto& s){configure(s,root);});while(!replay.step()){}auto s=replay.take();
    std::ofstream out(argv[3]);out<<"{\"scope\":\"Isolated adapter-only EFD asset probe; effects are explicitly invoked without a live battle command. No gameplay or native numeric conformance claim.\",\"cases\":[";bool comma=false;
    struct Sample {int spell,caster,target;};
    std::vector<Sample> samples;
    if(weaponStatus){
        for(const auto& [spell,magic]:s->battlePersistent.magic)
            if(battleWeaponStatusMagicFamily(magic.view()))samples.push_back({spell,5,1});
        require(samples.size()==15,"Complete retail weapon status family");
    }else samples={{5,0,5},{5,0,1},{28,0,5},{28,0,1},{20,0,1},{3,0,1}};
    for(const auto [spell,caster,target]:samples){
        auto& f=*s->scene.effects;const auto beforeObjects=f.objectPool.used.size(),beforeAnimations=f.animationPool.used.size(),beforeControllers=f.controllerPool.used.size();const auto history=s->battleEffects.history.size();
        const auto magic=s->battlePersistent.magic.at(spell).view();const auto actor=s->battle.actor(caster);const int entry=magic.i16(0x46)-1;
        const int id=s->battleEffects.play(root,f,s->resources,s->battle,s->battlePersistent,s->battleModels,4,entry,caster,target,magic.u8(0x4e),(magic.u16(0x56)&2U)?0:7,actor.i32(0x17c));require(id>=0,"Actual EFD could not allocate");
        const auto duration=f.controllers[id].duration;unsigned frames=0,rasters=0,pixels=0;std::vector<int> sounds;
        for(;frames<1000&&!s->battleEffects.bindings.empty();++frames){s->battleEffects.exec(f,s->resources,s->battle,s->battleModels,[&](int n){sounds.push_back(n);});
            if(s->battleEffects.bindings.count(id)&&(frames==0||frames==unsigned(duration/2)||frames==unsigned(std::max(0,duration-2)))){
                ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4)};s->battleEffects.draw(id,image,f,s->resources);++rasters;
                for(unsigned i=3;i<image.rgba.size();i+=4)if(image.rgba[i])++pixels;
            }
        }
        require(s->battleEffects.bindings.empty(),"Actual EFD did not retire within frame cap");require(pixels>0&&rasters>0,"Actual EFD did not produce sampled pixels");
        require(f.objectPool.used.size()==beforeObjects&&f.animationPool.used.size()==beforeAnimations&&f.controllerPool.used.size()==beforeControllers,"Effect owner counts did not return to their original baseline");
        if(comma)out<<',';comma=true;out<<"{\"spell\":"<<spell<<",\"target\":"<<target<<",\"bank\":4,\"entry\":"<<entry<<",\"duration\":"<<duration<<",\"executed_frames\":"<<frames<<",\"allocated_effects\":"<<s->battleEffects.history.size()-history<<",\"sampled_rasters\":"<<rasters<<",\"nontransparent_sample_pixels\":"<<pixels<<",\"sound_requests\":"<<sounds.size()<<",\"owners_restored\":true}";
        std::cout<<"EFD spell="<<spell<<" entry="<<entry<<" frames="<<frames<<" rasters="<<rasters<<" pixels="<<pixels<<" effects="<<s->battleEffects.history.size()-history<<" owners restored\n";
    }
    out<<"]}\n";require(bool(out),"Probe evidence write");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
