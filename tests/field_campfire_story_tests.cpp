// Optional live regression using an independently preserved native checkpoint.
// The proprietary checkpoint is not distributed; all advancement uses normal inputs.
#include "story_save.h"
#include "field_story_render.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool value,const char*why){if(!value)throw std::runtime_error(why);}
void image(const std::filesystem::path&path,const ImagePixels&p){std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(p.rgba.data()),p.rgba.size());check(bool(out),"Cannot write campfire image");}
}
int main(int argc,char**argv){try{
    check(argc==4,"Expected assets, preserved campfire checkpoint and output parent");
    const std::filesystem::path root=argv[1],source=argv[2];
    const auto original=Bytes::load(source);StorySuspend recording;recording.anchor=readNativeSave(source);recording.layout=10;
    check(nativePersistentFingerprint(recording.anchor)==15744620487303381821ULL,"Wrong campaign checkpoint; no state is injected to replace it");
    const auto out=std::filesystem::path(argv[3])/("run-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(std::filesystem::create_directories(out),"Refusing to replace campfire captures");
    const auto configure=[](FieldStoryRuntime&r){r.setFieldTextLayout([](const auto&text){return int(text.size())*10;});};
    const auto data=storyReplayDataFingerprint(root);auto r=loadStorySuspendAnchor(recording,root,configure,data);
    const auto constants=Bytes::load(root/"field_constant.dat");const auto light=effectData(Bytes::load(root/"btlefc_sp.dat"),6,51);
    check(r->mapId==103&&r->banks.story==3&&!r->banks.flag(1,203),"Expected the authentic pre-campfire story state");
    const auto packet=fieldEffectCommand(Bytes{{0x25,6,51,1,7,0,0,0,8,0,0,0,0,8,0,0,12}});
    check(packet.bank==6&&packet.entry==51&&packet.sourceX==8&&packet.targetX==8&&packet.flags==60,"Retail campfire event binding");
    unsigned captured=0,age=0,idle=0;bool arrival=false;
    const unsigned frames[]{583360,583506,584597,587037};
    const std::uint64_t fingerprints[]{5644460139813774940ULL,8816149562667059760ULL,16424496985316662028ULL,17463820663885209238ULL};
    const auto capture=[&](unsigned stage){
        const auto state=storyStateFingerprint(*r);check(r->frame==frames[stage]&&state==fingerprints[stage],"Campfire gameplay/frame differs from the pre-fix route");
        const auto&fx=*r->effectPlayer.runtime;
        if(stage<3){
            check(fx.active.size()==1,"Campfire illumination lost or duplicated during dialogue");
            const auto&c=fx.controllers.at(fx.active[0]);check(c.drawOrder==7&&c.data->record.data==light.record.data,"Wrong effect resource or terrain/actor sort order");
            const auto found=std::find_if(fx.records.begin(),fx.records.end(),[&](const auto&x){return x.state&&x.controller==c.index;});
            check(found!=fx.records.end()&&found->sourceCharacter>=0&&found->targetCharacter>=0&&
                r->actors->at(found->sourceCharacter)[FieldActor::id]==8&&r->actors->at(found->targetCharacter)[FieldActor::id]==8&&found->flags==60,
                "Light is not attached to the original fire actor");
            if(stage==1){
                for(int id:{2,3,4,5}){
                    const auto slot=r->actors->find(id);check(bool(slot),"Campfire party actor missing");
                    const auto&actor=r->actors->at(*slot);
                    const auto&color=r->resources.palette.controllers.texture(44+actor[FieldActor::image]).color;
                    check(color.multiply==std::array<float,4>{1,1,1,1}&&color.add==std::array<float,4>{0,0,0,1},
                        "Campfire character retained the pre-scene black palette");
                }
                const auto&base=fx.objects.at(c.base);const auto&target=fx.objects.at(c.target);
                std::cout<<"live endpoints "<<base.x<<','<<base.y<<' '<<target.x<<','<<target.y<<'\n';
                check(base.x==0&&base.y==0&&target.x==0&&target.y==0,"Campfire light centre moved away from the fire");
                ImagePixels only{640,384,std::vector<std::uint8_t>(640*384*4)};r->effectPlayer.draw(only);
                const auto red=[&](int x){return only.rgba[(192*640+x)*4];};
                check(red(320)>red(360)&&red(360)>red(440)&&red(490)==0,"Retail two-layer light does not fade to its transparent edge");
            }
        }else check(fx.active.empty()&&fx.objectPool.used.empty(),"Scene end retained campfire controllers or endpoint objects");
        const auto normal=renderFieldStory(*r,constants),wide=renderFieldStoryArea(*r,constants,{-160,-72,960,528});
        for(int y=0;y<384;++y)for(int x=0;x<640;++x)for(unsigned c=0;c<4;++c)
            check(normal.pixels.rgba[(y*640+x)*4+c]==wide.pixels.rgba[((y+72)*960+x+160)*4+c],"Expanded view changed the original campfire composition");
        check(storyStateFingerprint(*r)==state,"Campfire rendering mutated gameplay");
        recording.state=state;recording.frame=r->frame;recording.map=r->mapId;
        const auto name=std::to_string(stage);writeNativeStorySuspend(out/(name+".ffsave"),recording);
        image(out/(name+".rgba"),normal.pixels);image(out/(name+"-expanded.rgba"),wide.pixels);
        if(stage==1){
            StorySuspendReplay replay(readStorySuspend(out/(name+".ffsave")),root,configure,data,10);while(!replay.step()){}
            const auto restored=replay.take();check(storyStateFingerprint(*restored)==state,"Diana-line session restoration differs");
            check(renderFieldStory(*restored,constants).pixels.rgba==normal.pixels.rgba,"Restoration changed the campfire's rendered frame");
        }
        std::cout<<"stage "<<stage<<" frame "<<r->frame<<" state "<<state<<'\n';++captured;
    };
    for(unsigned t=0;t<6000;++t){
        StoryInput input;input.confirm=t%30==29;input.keys=input.confirm?0x100000:0;
        const auto&p=r->actors->at(0);
        // Walk from the archived entrance to the original event-11 approach tile.
        if(!captured&&r->canOpenFieldMenu()&&p[FieldActor::x]==20&&p[FieldActor::y]>37){input.keys=0x20000;input.confirm=false;}
        check(!applyStoryInput(*r,input).service,"Unexpected unowned campfire service");recording.journal.append(input);
        if(r->mapId==103&&!r->effectPlayer.runtime->active.empty())++age;
        if(captured==0&&age==45)capture(0);
        if(captured==1&&r->scene.message.active()&&r->scene.message.speaker=="Diana"&&r->scene.message.lines==std::vector<std::string>{"Sol..."})capture(1);
        if(captured==2&&r->scene.message.active()&&r->scene.message.speaker=="Gramps")capture(2);
        if(!arrival&&captured==3&&r->scene.message.active()&&r->scene.message.speaker=="Gramps"&&
           std::any_of(r->scene.message.lines.begin(),r->scene.message.lines.end(),[](const auto&s){return s.find("Hoho, don't worry")!=std::string::npos;})){
            check(r->frame==585551&&r->effectPlayer.runtime->active.size()==1,"Light did not survive Gramps's completed entrance");
            const auto state=storyStateFingerprint(*r);recording.state=state;recording.frame=r->frame;recording.map=r->mapId;
            writeNativeStorySuspend(out/"arrival.ffsave",recording);
            image(out/"arrival.rgba",renderFieldStory(*r,constants).pixels);
            image(out/"arrival-expanded.rgba",renderFieldStoryArea(*r,constants,{-160,-72,960,528}).pixels);
            check(storyStateFingerprint(*r)==state,"Arrival rendering mutated gameplay");
            std::cout<<"completed entrance frame "<<r->frame<<" state "<<state<<'\n';arrival=true;
        }
        idle=captured==3&&r->canOpenFieldMenu()&&nativeSaveBlocker(*r).empty()?idle+1:0;
        if(idle==60){capture(3);break;}
    }
    check(captured==4&&arrival&&r->banks.flag(1,203),"Campfire sequence did not complete naturally");
    check(Bytes::load(source).data==original.data,"Original campaign checkpoint changed");
    std::cout<<"Campfire approach, Diana, Gramps, cleanup, expanded view and native-session restoration passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
