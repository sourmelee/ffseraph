#include "debug_story_inspector.h"
#include "story_save.h"
#include <iostream>

using namespace seraph;
namespace {
void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
FieldEvent event(int id,int x,int y,int input,std::vector<std::uint8_t> bytes){
    FieldEvent result{0,{},{FieldCommand{10,std::move(bytes)}}};
    auto& h=result.header;
    h[1]=std::uint8_t(id);h[2]=std::uint8_t(x);h[3]=std::uint8_t(y);h[4]=h[5]=1;h[7]=1;h[8]=std::uint8_t(input);
    return result;
}
void localCases(){
    FieldTileMap map;map.start.width=20;map.start.height=30;map.layers.resize(1);map.layers.front().wrapX=true;
    FieldBanks banks(0);
    const auto door=event(1,0,2,6,{0x66,0,0,1,4,0,0});
    auto npc=event(2,11,12,1,{0x57});npc.header[7]=0;
    auto hidden=event(3,19,2,7,{0x57});hidden.header[9]=1;hidden.header[10]=1;hidden.header[12]=7;hidden.header[13]=1;
    auto otherLayer=event(4,19,2,8,{0x57});otherLayer.header[46]=1;
    auto unknown=event(5,19,2,8,{0x57});unknown.header[28]=1;
    FieldCollisionActor actor;actor.eventId=2;actor.cell={0,17,2};actor.flags=0x400;
    const auto list=nearbyStoryTriggers({door,npc,hidden,otherLayer,unknown},banks,map,{actor},{0,19,2},nullptr,-1);
    require(list.size()==2,"Hidden, unknown and other-layer triggers must stay hidden");
    require(list[0].event==1&&list[0].exit&&list[0].dx==1,"Wrapped walk-on door should be one tile east");
    require(list[1].event==2&&!list[1].exit&&list[1].dx==-2,"Confirm interaction must follow the live actor position");
    require(debugStoryTriggerLabel(list[0]).find("Step onto tile")!=std::string::npos,"Door input label");
    require(debugStoryTriggerLabel(list[1]).find("Face and confirm")!=std::string::npos,"NPC input label");
    map.scriptFlags=0x2000;
    require(nearbyStoryTriggers({door},banks,map,{},{0,19,2},nullptr,-1).at(0).state==DebugStoryTrigger::State::undetermined,
        "A visible exit is not certified during script suppression");
    auto timer=event(6,0,0,4,{0x32,0,6});
    FieldMachine machine({timer},6);
    require(machine.step(banks)==FieldOutcome::waiting&&std::string(machine.waitDescription())=="Waiting for a timer","Script timer wait");
}
void inspectCheckpoint(const std::filesystem::path& assetRoot,const std::filesystem::path& savePath){
    StorySuspend anchor;anchor.anchor=readNativeSave(savePath);anchor.layout=10;
    const auto layout=[](FieldStoryRuntime& state){state.setFieldTextLayout([](const auto& text){return int(text.size())*10;});};
    auto runtime=loadStorySuspendAnchor(anchor,assetRoot,layout,storyReplayDataFingerprint(assetRoot));
    const auto before=storyStateFingerprint(*runtime);
    const auto rng=runtime->randomDraws;
    const auto inspection=inspectDebugStory(*runtime,{});
    require(runtime->mapId==1015,"Expected the post-Styx retail checkpoint");
    require(std::any_of(inspection.nearby.begin(),inspection.nearby.end(),[](const auto& trigger){
        return trigger.event==1&&trigger.exit&&trigger.dx==0&&trigger.dy==14;
    }),"Retail walk-on exit missing from the read-only inspector");
    require(storyStateFingerprint(*runtime)==before&&runtime->randomDraws==rng,"Inspection changed state or RNG");
    std::cout<<inspection.location<<'\n'<<inspection.wait<<'\n';
    for(const auto& trigger:inspection.nearby)std::cout<<debugStoryTriggerLabel(trigger)<<'\n';
}
}

int main(int argc,char** argv){try{
    localCases();
    if(argc==3)inspectCheckpoint(argv[1],argv[2]);
    std::cout<<"Story inspector checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
