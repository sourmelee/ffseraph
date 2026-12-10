#include "battle_script_visual.h"
#include "battle_actors.h"
#include <algorithm>

namespace seraph {
namespace {
void owner(ConstBattleImageView a,const BattlePlayerModel& model,const FieldEffects& effects){
    const auto h=a.u64(0x648);
    if(!h || h>effects.objects.size() ||
       std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(h-1))==effects.objectPool.used.end() ||
       (model.singleImage?model.textures.empty():!model.data))throw Unsupported("Battle script visual requires its live actor object/model owner");
}
constexpr std::array<std::uint32_t,27> colors{
#include "battle_script_colors.inc"
};
std::vector<unsigned> group(const BattleState& b,int selected,unsigned mode,unsigned partySlots,bool normal){
    if(partySlots>5)throw Unsupported("Battle script palette party partition exceeds its owner");
    std::vector<unsigned> slots;
    if(mode==0){if(std::uint32_t(selected)>=13)throw Unsupported("Battle script palette requires its selected actor");slots.push_back(unsigned(selected));}
    else if(mode==3){const int n=b.view().i32(0x7e9c);if(n<0||n>13)throw Unsupported("Battle script palette target list exceeds its owner");
        for(int i=0;i<n;++i){const auto slot=battleActorSlot(b.view().u64(0x7ea0+8*i));if(!slot)throw Unsupported("Battle script palette requires a real target actor");slots.push_back(unsigned(*slot));}}
    else for(unsigned i=mode==2?5:0;i<(mode==1?partySlots+unsigned(normal):13);++i)slots.push_back(i);
    return slots;
}
}
void setBattleScriptScreenFade(BattleState& b,unsigned layer,unsigned color,unsigned from,unsigned to,unsigned frames,bool continuous){
    if(layer>1||color>=colors.size()||from>255||to>255||frames>255)
        throw Unsupported("Battle script screen fade requires its original layer and byte operands");
    const unsigned base=layer?0xa8:0x50;
    auto v=b.view();
    v.put32(base+4,colors[color]);v.put32(base+8,colors[color]);
    v.put32(base+12,from);v.put32(base+16,to);v.put32(base+20,frames);v.put32(base+24,frames);
    const auto flags=v.u32(base);v.put32(base,continuous?flags|7U:(flags&0xfffffff0U)|3U);
}
void clearBattleScriptScreenFade(BattleState& b,unsigned layer){
    if(layer==2)throw Unsupported("Battle script background fade requires its original backdrop owner");
    if(layer>1)return;
    const unsigned base=layer?0xa8:0x50;
    auto v=b.view();v.put32(base,v.u32(base)&0xffffffc0U);
}
void setBattleScriptBackgroundFade(BattleState& b,PaletteControllers& palettes,int color,unsigned strength,unsigned frames,bool reverse) {
    if(color<-1||color>=int(colors.size())||strength>255||frames>255)
        throw Unsupported("Battle script backdrop fade exceeds its original operands");
    if(palettes.texture(12).valid)palettes.setEventFade(12,color<0?0xffffffffU:colors[unsigned(color)],int(strength),int(frames),reverse);
    b.view().put8(0x20,1);
}
void setBattleScriptActorOrder(const BattleState& b,int selected,unsigned order,unsigned partySlots,
    std::array<BattlePlayerModel,13>& models,const FieldEffects& effects){
    if(std::uint32_t(selected)>=13)return;
    if(partySlots>5||order>255)throw Unsupported("Battle script order exceeds its native owner");
    const auto a=b.actor(unsigned(selected));owner(a,models[unsigned(selected)],effects);
    if(order==255){const auto index=a.u32(4);order=a.i32(0x14)==0&&index<partySlots?index+2:1;}
    models[unsigned(selected)].objectPriority=int(order);
}
void setBattleScriptAnimation(BattleState& b,unsigned slot,unsigned sequence,bool reverse,BattlePlayerModel& model,FieldEffects& effects,PaletteControllers& palettes){
    auto a=b.actor(slot);owner(a,model,effects);
    if(sequence==255)setBattleWaitAnimation(b,a,model,palettes);
    else {model.clock.sequence=int(sequence);model.clock.phase=0;}
    model.placement.flip=reverse?1:0;
}
void setBattleScriptPlayerModel(BattleState& b,BattlePersistentState& game,int selected,unsigned image,unsigned palette,unsigned animation,
    const std::function<void(unsigned)>& setModel,const std::function<void(unsigned)>& waitAnimation){
    if(std::uint32_t(selected)>=13)return;
    auto actor=b.actor(unsigned(selected));
    if(actor.i32(0x14)!=0)return;
    const auto handle=actor.u64(8);
    if(!handle||handle>std::uint64_t(INT32_MAX)+1||!game.members.count(int(handle-1))||
        actor.i32(0x10)!=int(handle-1))throw Unsupported("BSC player model requires its persistent member owner");
    if(!setModel||!waitAnimation)throw Unsupported("BSC player model requires model and wait-animation owners");
    auto member=game.members.at(int(handle-1)).view();
    member.put16(0xb2,image);member.put8(0xb0,image!=0);member.put8(0xb4,palette);member.put8(0xb5,animation);
    setModel(unsigned(selected));waitAnimation(unsigned(selected));
}
void setBattleScriptPaletteFade(const BattleState& b,int selected,unsigned mode,unsigned color,unsigned strength,unsigned duration,bool reverse,
    unsigned partySlots,const std::array<BattlePlayerModel,13>& models,const FieldEffects& effects,PaletteControllers& palettes){
    if(color>=colors.size() || partySlots>5)throw Unsupported("Battle script palette selector exceeds its original table");
    const auto slots=group(b,selected,mode,partySlots,false);
    for(auto slot:slots)if(b.actor(slot).u8(0)){owner(b.actor(slot),models[slot],effects);for(int id:models[slot].textures)if(id<0||id>=512)throw Unsupported("Battle script palette requires its original texture owner");}
    for(auto slot:slots)if(b.actor(slot).u8(0))for(int id:models[slot].textures)palettes.setEventFade(id,colors[color],int(strength),int(duration),reverse);
}
void setBattleScriptActorsShown(BattleState& b,int selected,unsigned selector,bool shown,std::array<BattlePlayerModel,13>& models){
    // BattleScriptExec cases 0xdc / 0xdd (libjniproxy.so_new.c:76768): object byte +0x8e.
    for(auto slot:group(b,selected,selector,5,false))if(b.actor(slot).u8(0))models[slot].visible=shown;
}
void setBattleScriptEventStart(BattleState& b,int selected,unsigned selector,bool on,bool revive,const BattleScriptEventStartServices& services){
    // BSC_SetEventStartParam(actor, on, revive), c:103487 and FFOracle bsc_exec.set_event_start_param.
    constexpr std::uint32_t ko=0x80,stone=0x40,critical=0x20000000;
    if(!services.waitAnimation)throw Unsupported("BSC_SetEventStartParam requires SetChrWaitAnim");
    if(on&&revive&&(!services.setPlayerModel||!services.setStatusPalette))
        throw Unsupported("BSC_SetEventStartParam revival requires its player model and status palette owners");
    const auto slots=group(b,selected,selector,5,false);
    for(auto slot:slots){
        auto a=b.actor(slot);
        if(!a.u8(0))continue;
        a.put32(0xc0,on?a.u32(0xc0)|0x1000000U:a.u32(0xc0)&~0x1000000U);
        if(on&&revive&&a.i32(0x14)==0&&(a.u32(0xb4)&(ko|stone))){
            if(a.u32(0xb4)&ko){
                a.put32(0x30,1);
                a.put32(0xb4,a.u32(0xb4)&~ko);
                a.put32(0xb8,(a.u32(0xb8)&~critical)|(a.i32(0x2c)>7?critical:0U));
                services.setPlayerModel(slot);
            }
            a.put32(0xb4,a.u32(0xb4)&~stone);
            services.setStatusPalette(slot);
        }
        services.waitAnimation(slot);
    }
}
void setBattleScriptPaletteNormal(BattleState& b,int selected,unsigned mode,unsigned partySlots,
    std::array<BattlePlayerModel,13>& models,const FieldEffects& effects,PaletteControllers& palettes){
    const auto slots=group(b,selected,mode,partySlots,true);
    for(auto slot:slots)if(b.actor(slot).u8(0))owner(b.actor(slot),models[slot],effects);
    for(auto slot:slots)if(b.actor(slot).u8(0))setBattleStatusPalette(models[slot],b.actor(slot),palettes);
}
void setBattleScriptPaletteEffect(BattleState& b,int selected,unsigned who,unsigned kind,unsigned color,
    const std::array<BattlePlayerModel,13>& models,const FieldEffects& effects,PaletteControllers& palettes){
    if(kind>1||who>1||(who==0&&std::uint32_t(selected)>=13))return;if(color>=colors.size())throw Unsupported("Script palette effect requires its original color");
    std::vector<unsigned> slots;if(who==0)slots.push_back(unsigned(selected));else {const auto n=b.view().u32(0x7e9c);if(n>13)throw Unsupported("Script palette effect target count exceeds its owner");
      for(unsigned i=0;i<n;++i){const auto k=battleActorSlot(b.view().u64(0x7ea0+8*i));if(!k||*k<0||*k>=13)throw Unsupported("Script palette effect requires its real target");const auto a=b.actor(unsigned(*k));if(kind?bool(a.u32(0xbc)&0x3f0U):bool(a.u32(0xbc)&1U))slots.push_back(unsigned(*k));}}
    for(unsigned k:slots)if(!models[k].textures.empty()){owner(b.actor(k),models[k],effects);for(int texture:models[k].textures)if(texture<0||texture>=512)throw Unsupported("Script palette effect requires its native texture");}
    for(unsigned k:slots)for(int texture:models[k].textures){if(kind)palettes.setMagicTargetRotate(texture,colors[color]);else palettes.setScriptTargetFade(texture,colors[color]);b.actor(k).put8(0x62a,1);}
}
void dispatchBattleScriptEffect(BattleState& b,const BattlePersistentState& game,int base,int target,unsigned mode,bool hitOnly,
    unsigned kind,int entry,unsigned variant,unsigned priority,
    const std::function<bool(unsigned,int,int,int,unsigned,unsigned,int,bool)>& play){
    if(std::uint32_t(base)>=13)throw Unsupported("Battle script effect requires its original base actor");
    auto a=b.actor(unsigned(base));const MemberStatusImage* member=nullptr;
    if(a.u64(8)){const auto it=game.members.find(int(a.u64(8)-1));if(it==game.members.end())throw Unsupported("Battle script effect lacks its persistent member");member=&it->second;}
    setBattleUseWeaponParam(a,member,game,a.i32(0x174));
    std::vector<unsigned> targets;
    if(mode==0){if(std::uint32_t(target)>=13)throw Unsupported("Battle script effect requires its original target actor");targets.push_back(unsigned(target));}
    else if(mode==1){const int n=b.view().i32(0x7e9c);if(n<0||n>13)throw Unsupported("Battle script effect target list exceeds its owner");
        for(int i=0;i<n;++i){const auto s=battleActorSlot(b.view().u64(0x7ea0+8*i));if(!s)throw Unsupported("Battle script effect requires real target handles");targets.push_back(unsigned(*s));}}
    for(auto slot:targets)if(!hitOnly||(b.actor(slot).u32(0xbc)&0x3f0U)){
        if(kind>5)continue;
        if(!play)throw Unsupported("Battle script effect requires its live effect owner");
        const bool flip=a.u8(0x83c)!=0;
        if(kind!=1||entry!=0x1000){
            play(kind+1,entry,base,int(slot),variant,priority,a.i32(0x17c),flip);
            continue;
        }
        // PlayThrowItemEffect uses the chosen item, its flight and impact entries,
        // and the resolved hit list. The outer BSC effect target is independent.
        const int weapon=a.i32(0x470);
        a.put32(0x17c,std::uint32_t(weapon));
        const auto item=game.items.find(weapon);
        if(item==game.items.end())continue;
        const auto record=item->second.view();
        const auto view=b.view();
        const int count=view.i32(0x7e9c);
        if(count<0||count>13)throw Unsupported("Thrown-item effect target list exceeds its owner");
        for(int i=0;i<count;++i){
            const auto victim=battleActorSlot(view.u64(0x7ea0+8*i));
            if(!victim)throw Unsupported("Thrown-item effect requires real target handles");
            if(!(b.actor(unsigned(*victim)).u32(0xbc)&0x3f0U))continue;
            const int flight=record.i16(0x52),impact=record.i16(0x54);
            if(flight<0||!play(1,flight,base,*victim,record.u16(0x50),7,weapon,flip))break;
            if(impact<0||!play(1,impact,base,*victim,0,7,weapon,flip))break;
        }
    }
}
}
