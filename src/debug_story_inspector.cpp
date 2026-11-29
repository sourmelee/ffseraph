#include "debug_story_inspector.h"
#include "field_story.h"
#include "story_save.h"
#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace seraph {
namespace {
bool hasMapTransition(const FieldEvent& event) {
    return std::any_of(event.commands.begin(),event.commands.end(),[](const FieldCommand& command){
        const auto& bytes=command.bytes;
        if(bytes.size()>=12&&bytes.front()==0x41)return true;
        // Retail door scripts use CallEvent(0x104) after filling the map operands.
        return bytes.size()>=7&&bytes.front()==0x66&&!(bytes[2]&3)&&bytes[3]==1&&bytes[4]==4&&bytes[5]==0&&bytes[6]==0;
    });
}
int offsetToRange(int player,int start,int length,bool wrap,int extent) {
    const auto delta=[&](int origin){return std::clamp(player,origin,origin+length-1)-player;};
    int closest=delta(start);
    if(wrap&&extent>0)for(int shifted:{start-extent,start+extent})
        if(std::abs(delta(shifted))<std::abs(closest))closest=delta(shifted);
    return closest;
}
int distance(const DebugStoryTrigger& trigger){return std::abs(trigger.dx)+std::abs(trigger.dy);}
}

std::vector<DebugStoryTrigger> nearbyStoryTriggers(const std::vector<FieldEvent>& events,const FieldBanks& banks,
    const FieldTileMap& map,const std::vector<FieldCollisionActor>& actors,FieldCell player,const FieldEventLoop* loop,int controlId) {
    std::vector<DebugStoryTrigger> result;
    if(player.layer<0||std::size_t(player.layer)>=map.layers.size())return result;
    const auto& layer=map.layers[player.layer];
    constexpr const char* inputs[]{nullptr,"Face and confirm",nullptr,nullptr,nullptr,nullptr,
        "Step onto tile","Stand on tile","Confirm on tile"};
    for(const auto& event:events){
        const auto& h=event.header;
        if(h[8]>=std::size(inputs)||!inputs[h[8]]||event.id()==controlId||event.commands.empty())continue;
        FieldCell origin{h[46],h[2],h[3]};
        int width=h[4],height=h[5];
        if(h[7]==0&&h[8]==1){
            const auto actor=std::find_if(actors.begin(),actors.end(),[&](const auto& a){return a.eventId==event.id();});
            if(actor==actors.end()||!(actor->flags&0x400))continue;
            origin=actor->after.value_or(actor->cell);width=height=1;
        }else if(h[8]==1)origin.layer&=15;
        if(origin.layer!=player.layer||!width||!height)continue;
        DebugStoryTrigger trigger;
        trigger.event=event.id();trigger.input=inputs[h[8]];
        trigger.dx=offsetToRange(player.x,origin.x,width,layer.wrapX,int(map.start.width));
        trigger.dy=offsetToRange(player.y,origin.y,height,layer.wrapY,int(map.start.height));
        if(distance(trigger)>16)continue;
        try{if(!fieldEventAppears(event,banks))continue;trigger.state=DebugStoryTrigger::State::ready;}
        catch(const Unsupported&){continue;} // A hidden or unresolved appearance rule must not expose a location.
        if(loop&&loop->eventActive(event.id()))trigger.state=DebugStoryTrigger::State::running;
        else if(map.scriptFlags&0x2000U)trigger.state=DebugStoryTrigger::State::undetermined;
        trigger.exit=hasMapTransition(event);
        result.push_back(trigger);
    }
    std::stable_sort(result.begin(),result.end(),[](const auto& a,const auto& b){return distance(a)<distance(b);});
    return result;
}

std::string debugStoryTriggerLabel(const DebugStoryTrigger& trigger) {
    std::ostringstream out;
    out<<(trigger.exit?"Possible exit":"Interaction")<<"   ";
    if(!distance(trigger))out<<"Here";
    if(trigger.dx)out<<std::abs(trigger.dx)<<(trigger.dx<0?" W":" E");
    if(trigger.dx&&trigger.dy)out<<", ";
    if(trigger.dy)out<<std::abs(trigger.dy)<<(trigger.dy<0?" N":" S");
    out<<"   "<<trigger.input<<"   ";
    switch(trigger.state){
    case DebugStoryTrigger::State::ready:out<<"Visible";break;
    case DebugStoryTrigger::State::running:out<<"Running";break;
    case DebugStoryTrigger::State::undetermined:out<<"Status unknown";break;
    }
    return out.str();
}

DebugStoryInspection inspectDebugStory(const FieldStoryRuntime& r,const std::string& stop) {
    DebugStoryInspection result;
    result.location="Map "+std::to_string(r.mapId)+"   Frame "+std::to_string(r.frame);
    if(r.actors&&r.battleGame.current==3&&!r.fieldSceneReleased){
        const auto& a=r.actors->at(0);
        const FieldCell p{a[FieldActor::layer],a[FieldActor::x],a[FieldActor::y]};
        result.location+="   Tile "+std::to_string(p.x)+", "+std::to_string(p.y)+"   Layer "+std::to_string(p.layer);
        result.nearby=nearbyStoryTriggers(r.local,r.banks,r.map,r.actors->collision(r.map,r.chipAttributes),p,r.loop.get(),r.scene.controlEventId);
    }
    const auto* wait=r.loop?r.loop->synchronousWaitDescription():nullptr;
    if(!stop.empty()||r.retainedBoundary)result.wait="Engine stopped";
    else if(r.pendingService)result.wait="Engine operation pending";
    else if(r.battleGame.current!=3||r.battleGame.requestFlag)result.wait="Battle owns the scene";
    else if(r.scene.mapChange&&r.scene.mapChange->load)result.wait="Map transition pending";
    else if(r.scene.yesNo.active)result.wait="Waiting for a choice";
    else if(r.scene.message.active()||r.scene.sentences.awaitingInput())result.wait="Dialogue is open";
    else if(r.menuHostReady()||r.fieldMenu.active()||r.fieldShopOpen())result.wait="Menu is open";
    else if(wait)result.wait=wait;
    else if(r.loop&&r.loop->synchronousActive())result.wait="Event running";
    else if(!r.loop)result.wait="Field is loading";
    else result.wait="No story event is waiting";
    std::ostringstream diagnostic;
    diagnostic<<"FFSeraph "<<checkpointRuntime<<"\r\n"<<result.location<<"\r\n"<<result.wait<<"\r\n";
    if(r.loop){
        const auto& trace=r.loop->trace();
        for(std::size_t i=trace.size()>5?trace.size()-5:0;i<trace.size();++i){
            const auto& at=trace[i];
            result.recent="Event "+std::to_string(at.event)+"   Block "+std::to_string(at.block)+"   Offset "+std::to_string(at.sourceOffset);
            diagnostic<<result.recent<<"\r\n";
        }
    }
    if(!stop.empty())diagnostic<<stop<<"\r\n";
    diagnostic<<"RNG draws "<<r.randomDraws<<"\r\n";
    result.diagnostic=diagnostic.str();
    return result;
}
}
