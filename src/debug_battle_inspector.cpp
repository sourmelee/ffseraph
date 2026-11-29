#include "debug_battle_inspector.h"
#include "field_story.h"
#include "story_save.h"
#include <sstream>

namespace seraph {
namespace {
std::string actorName(const FieldStoryRuntime& r,unsigned slot){
    const auto a=r.battle.actor(slot);
    const auto id=std::size_t(a.u32(0x10));
    if(slot<5){if(id<r.names.members.size()&&!r.names.members[id].empty())return r.names.members[id];return "Party "+std::to_string(slot+1);}
    const auto& names=r.battleControls.enemies;
    if(id<names.size()&&!names[id].empty())return names[id];
    return "Enemy "+std::to_string(slot-4);
}
void append(std::string& line,const std::string& part){if(!line.empty())line+=", ";line+=part;}
std::string partyStatus(ConstBattleImageView a){
    // FFOracle battle_resolution.md, status words, timed statuses and interval passes.
    constexpr const char* ailments[]{"Poison","Venom","Blind","Silence","Mini","Toad","Stone","KO",
        "Petrifying","Berserk","Confuse","Sleep","Paralysis","Float","Curse"};
    std::string status;
    for(unsigned bit=0;bit<std::size(ailments);++bit)if(a.u32(0xb4)&(1U<<bit)){
        std::string label=ailments[bit];
        if(bit==8)label+=" (count "+std::to_string(a.i32(0x1f8))+")";
        if(bit==9||bit==10)label+=" ("+std::to_string(a.i32(bit==9?0x23c:0x238))+" turns)";
        append(status,label);
    }
    struct Timed {unsigned bit,timer;const char* name;const char* unit;};
    constexpr Timed timed[]{{0,0x1f0,"Doom"," count"},{1,0x1b0,"Stop"," timer"},{2,0x1dc,"Image"," hits"},
        {5,0x1e0,"Reflect"," timer"},{6,0x1d4,"Sap"," ticks"},{7,0x1cc,"Regen"," ticks"}};
    for(const auto& t:timed)if(a.u32(0xb8)&(1U<<t.bit))
        append(status,std::string(t.name)+" ("+std::to_string(a.i32(t.timer))+t.unit+")");
    if(a.i32(0x138)!=16&&a.i32(0x1b4)>0)
        append(status,std::string(a.i32(0x138)>16?"Haste":"Slow")+" ("+std::to_string(a.i32(0x1b4))+" timer)");
    if(a.i32(0x144)!=32&&a.i32(0x1bc)>0)
        append(status,std::string(a.i32(0x144)<32?"Protect":"Defense down")+" ("+std::to_string(a.i32(0x1bc))+" timer)");
    if(a.i32(0x14c)!=32&&a.i32(0x1c0)>0)
        append(status,std::string(a.i32(0x14c)<32?"Shell":"Magic defense down")+" ("+std::to_string(a.i32(0x1c0))+" timer)");
    return status;
}
std::string signedDelta(int after,int before){const auto delta=std::int64_t(after)-before;return (delta>0?"+":"")+std::to_string(delta);}
}

DebugBattleSample debugBattleSample(const FieldStoryRuntime& r){
    DebugBattleSample result{};
    if(r.battleGame.current!=4||!r.battleScene.initialized)return result;
    for(unsigned slot=0;slot<result.size();++slot){
        const auto a=r.battle.actor(slot);auto& out=result[slot];
        out.visible=a.u8(0)&&(slot<5||r.battleModels[slot].visible);
        if(!out.visible)continue;
        out.party=slot<5;out.acting=a.u8(0x504)!=0;out.result=a.u32(0xbc);
        if(out.acting){
            const auto record=0x508LL+std::int64_t(a.i32(0x608))*32;
            if(record>=0x508&&record+32<=std::int64_t(a.size())){
                out.action=a.i32(unsigned(record));out.step=a.i32(unsigned(record)+8);
            }
        }
        if(out.party){out.hp=a.i32(0x30);out.mp=a.i32(0x38);}
    }
    return result;
}

void observeDebugBattle(const FieldStoryRuntime& r,const DebugBattleSample& before,std::deque<std::string>& recent){
    if(r.battleGame.current!=4){recent.clear();return;}
    const auto after=debugBattleSample(r);
    for(unsigned slot=0;slot<after.size();++slot){
        const auto& old=before[slot];const auto& now=after[slot];
        if(!old.visible||!now.visible)continue;
        std::string details;
        if(now.acting&&(!old.acting||now.action!=old.action))append(details,"Action "+std::to_string(now.action));
        if(now.party&&now.hp!=old.hp)append(details,"HP "+signedDelta(now.hp,old.hp));
        if(now.party&&now.mp!=old.mp)append(details,"MP "+signedDelta(now.mp,old.mp));
        const auto newResult=now.result&~old.result;
        if(newResult&2)append(details,"Miss");
        if(newResult&4)append(details,"Reflected");
        if(newResult&0x1000)append(details,"Barrier used");
        if(!details.empty()){
            if(recent.size()==16)recent.pop_front();
            recent.push_back("#"+std::to_string(r.frame)+"  "+actorName(r,slot)+"  "+details);
        }
    }
}

DebugBattleInspection inspectDebugBattle(const FieldStoryRuntime& r,bool revealEnemies,const std::string& stop){
    DebugBattleInspection out;
    out.location="Map "+std::to_string(r.mapId)+"   Frame "+std::to_string(r.frame);
    if(r.battleGame.current!=4){out.wait="No active battle";return out;}
    const auto view=r.battle.view();
    const auto phase=view.i32(0x6de8);
    const auto waits=view.u32(0x7df4);
    if(!stop.empty()||r.retainedBoundary)out.wait="Engine stopped";
    else if(!r.battleInitTail.completed||phase<=1)out.wait="Battle is opening";
    else if((waits&1)&&view.u8(0x38))out.wait="Waiting for result confirmation";
    else if(phase==2&&view.u8(0x6e0d))out.wait="Waiting for player command";
    else if((waits&2)&&view.i32(0x7df8)>0)out.wait="Battle timer   "+std::to_string(view.i32(0x7df8))+" ticks";
    else if(waits&0x40c)out.wait="Battle movement or effect wait pending";
    else if(waits&0x330)out.wait="Battle message or animation wait pending";
    else if(phase==3)out.wait="Battle results";
    else if(r.battleScriptRuntime.active)out.wait="Battle script active";
    else if(view.i32(0x8134)>0)out.wait="Resolving queued actions";
    else if(r.battleSchedulerMain.held)out.wait="ATB scheduler held";
    else out.wait="ATB scheduler active";
    const auto sample=debugBattleSample(r);
    if(view.i32(0x8134)>0)for(unsigned i=0;i<13;++i){
        const auto slot=view.i32(0x8138+4*i);
        if(slot>=0&&std::size_t(slot)<sample.size()&&sample[slot].visible)append(out.queue,actorName(r,unsigned(slot)));
    }
    for(unsigned slot=0;slot<sample.size();++slot){
        const auto& actor=sample[slot];if(!actor.visible)continue;
        const auto raw=r.battle.actor(slot);
        std::string row=actorName(r,slot);
        if(actor.party||revealEnemies)row+="   HP "+std::to_string(raw.i32(0x30))+"/"+std::to_string(raw.i32(0x2c))+
            "   MP "+std::to_string(raw.i32(0x38))+"/"+std::to_string(raw.i32(0x34));
        if(actor.acting)row+="   Acting "+std::to_string(actor.action)+" / "+std::to_string(actor.step);
        else if(actor.result&0x80000U)row+="   Menu queue";
        else if(actor.result&0x100000U)row+="   Charging";
        else if(actor.result&0x200000U)row+="   Command queue";
        out.roster.push_back(row);
        if(actor.party||revealEnemies)if(auto status=partyStatus(raw);!status.empty())out.roster.push_back("  "+std::move(status));
    }
    std::ostringstream diagnostic;
    diagnostic<<"FFSeraph "<<checkpointRuntime<<"\r\n"<<out.location<<"\r\n"<<out.wait<<"\r\n";
    if(!out.queue.empty())diagnostic<<"Pending actions: "<<out.queue<<"\r\n";
    for(const auto& row:out.roster)diagnostic<<row<<"\r\n";
    const auto& trace=r.battleScriptRuntime.trace;
    for(std::size_t i=trace.size()>5?trace.size()-5:0;i<trace.size();++i){
        const auto& op=trace[i];
        diagnostic<<"Battle script PC "<<op.pc<<" opcode "<<op.opcode<<" owner slot "<<op.owner<<"\r\n";
    }
    if(!stop.empty())diagnostic<<stop<<"\r\n";
    out.diagnostic=diagnostic.str();return out;
}
}
