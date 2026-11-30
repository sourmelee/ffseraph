#include "battle_models.h"
#include "battle_actors.h"
#include <algorithm>
#include <optional>

namespace seraph {
void releaseBattleModelAnimation(BattlePlayerModel& model) {
    model.data.reset();model.textures.clear();model.clock={};
    model.rotation=0;model.scale={1,1,1};model.statusOffsetY=0;
    model.visible=true;model.singleImage=true;model.sharedSizes=false;model.animationPriority=0;
    model.calls.push_back("MtxAnmCtrl.Release");
}
std::uint32_t BattlePlayerAppearance::packed() const {
    return std::uint32_t(image)|(std::uint32_t(palette)<<16)|(std::uint32_t(animation)<<24);
}
BattlePlayerAppearance battlePlayerAppearance(const MemberStatusImage& member,const BattleMemberTables& tables,
    std::uint32_t status,bool forceStone,bool useJob) {
    const auto m=member.view();const auto palette=m.u8(0xbb);
    if(status&32) return {2,palette,3};
    if(status&16) return {4,palette,0};
    if(m.u8(0xb0)) return {m.i16(0xb2),m.u8(0xb4),m.u8(0xb5)};
    const auto& job=tables.jobs.at(m.u8(0x34));const auto variant=m.u8(0x31);
    // LoadJobData leaves model byte +0x13 zero in the original allocation.
    // Members with appearance variant 2 use their own sheet and animation.
    if(useJob && variant!=2) {
        if(variant>=job.images.size()) throw Unsupported("Player job appearance reads uninitialized sex entry");
        if(job.images[variant] && (!(status&128) || !forceStone)) return {job.images[variant],palette,job.animations[variant]};
    }
    return {m.i16(0xb6),m.u8(0xb8),m.u8(0xba)};
}
void setBattlePlayerModel(BattlePlayerModel& model,BattleImageView a,const MemberStatusImage& member,
    const BattleMemberTables& tables,unsigned partySlots,FieldEffects& effects,FieldResources& resources,const BattleAnimationLoader& load) {
    if(a.i32(0x14)!=0) return;
    a.put8(0x628,1);
    const auto objectHandle=a.u64(0x648);
    if(!objectHandle || objectHandle>effects.objects.size()) throw Unsupported("Player model requires the original bound object");
    const auto object=std::size_t(objectHandle-1);
    if(std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(object))==effects.objectPool.used.end())
        throw Unsupported("Player model object is not owned by the scene pool");
    const auto appearance=battlePlayerAppearance(member,tables,a.u32(0xb4));
    const auto previous=(a.u32(0x24)<<16)|(a.u32(0x1c)<<24)|a.u32(0x20);
    if(appearance.packed()==previous) return;
    const auto slot=a.i32(4);
    if(slot<0 || slot>=13) throw Unsupported("Player model texture slot outside actor owner");
    const bool valid=resources.loadBattleCharacterImage(unsigned(slot),appearance.image,appearance.palette);
    model.calls.insert(model.calls.end(),{"ResetPaletteEvent","DisposeImage","LoadCharaImage"});
    if(valid) {
        if(!load) throw Unsupported("Player model requires battle animation buffer");
        auto data=load(unsigned(appearance.animation));if(!data) throw Unsupported("Player animation record has no native owner");
        model.data=std::move(data);model.textures.assign(model.data->imageReferences.size(),-1);
        model.clock={};model.visible=true;model.singleImage=false;model.mode18=false;model.sharedSizes=true;
        model.calls.push_back("SetAnimeData");
    }
    // On a failed image load, original SetImageList still runs and preserves
    // the previous controller data. The texture object itself is now invalid.
    if(model.singleImage && model.textures.empty()) model.textures.resize(1,-1);
    if(!model.textures.empty()) model.textures[0]=slot+14;
    model.calls.push_back("SetImageList");
    const auto priority=slot>=0 && unsigned(slot)<partySlots?slot+2:1;
    model.objectPriority=model.animationPriority=priority;model.box={32,48};
    effects.objects[object].width=32;effects.objects[object].height=48;
    a.put32(0x1c,appearance.packed()>>24);a.put32(0x20,appearance.packed()&0xffff);a.put32(0x24,(appearance.packed()>>16)&255);
}
void setBattleStatusPalette(BattlePlayerModel& model,BattleImageView a,PaletteControllers& palettes,bool* legacyCurseStop) {
    if(!a.u8(0)) return;
    a.put8(0x62a,0);
    for(int texture:model.textures) {
        if(texture<0) throw Unsupported("Status palette reads an unbound animation texture");
        palettes.resetEvent(texture);palettes.setOriginal(texture);
        model.calls.push_back("Status.ResetPaletteEvent");model.calls.push_back("Status.SetOriginalPalette");
        const auto status=a.u32(0xb4),state=a.u32(0xb8),act=a.u32(0xc0);
        if(!(status&128)) {
            if(status&0x40){palettes.setStatusStoneColor(texture);model.calls.push_back("Status.SetPaletteColor");continue;}
            if(state&2U){palettes.setStatusStopColor(texture);model.calls.push_back("Status.SetPaletteColor");model.calls.push_back("Status.FlushPalette");continue;}
            if(status&0x100){palettes.setStatusGradualStoneColor(texture,a.i32(0x1f8));model.calls.push_back("Status.SetPaletteColor");}
            else if(a.i32(0x14)!=0&&!a.u8(0x628)&&(status&0xffffdfcfU)){
                if(status&~0x7e3fU)throw Unsupported("SetStatusPal requires static enemy status fade");
                if(legacyCurseStop&&(status&0x4000U)){
                    *legacyCurseStop=true;
                    throw Unsupported("SetStatusPal requires static enemy status fade");
                }
                if(status&0x5a0fU)palettes.setStatusAilmentFade(texture,
                    (status&0x1000U)?0x804000ffU:(status&0x800U)?0x008080ffU:(status&0x200U)?0xff0000ffU:
                    (status&8U)?0x808000ffU:(status&4U)?0x000000ffU:(status&0x4000U)?0x800080ffU:0x008000ffU);
            }
            const auto factor=[&](unsigned field){const int n=a.i32(field);return n==24||n==32||n==40;};
            if(!factor(0x140) ||
               (a.i32(0x138)!=8&&a.i32(0x138)!=16&&a.i32(0x138)!=24)||
               !factor(0x144)||!factor(0x14c))
                throw Unsupported("SetStatusPal requires active combat palette event");
            // Source precedence (SetStatusPal, libjniproxy c:88210): speed, attack up, defence up,
            // magic defence up, attack down, defence down, then magic defence down.
            std::optional<std::uint32_t> color;
            if(a.i32(0x138)>16)color=0xff0000ffU;
            else if(a.i32(0x138)<16)color=0xffffffffU;
            else if(a.i32(0x140)>32)color=0x00ffffffU;
            else if(a.i32(0x144)<32)color=0x00ff80ffU;
            else if(a.i32(0x14c)<32)color=0xffff00ffU;
            else if(a.i32(0x140)<32)color=0x008080ffU;
            else if(a.i32(0x144)>32)color=0x008000ffU;
            else if(a.i32(0x14c)>32)color=0x808000ffU;
            // State bit 26, act bit 2 and state bit 3 come first (tests/fixtures/factor_down_palette_arm.txt).
            if(state&0x4000000U){palettes.setStatusStateRotate(texture,0xff00ffffU);model.calls.push_back("Status.SetPaletteEvent");}
            else if(act&4U){palettes.setStatusStateRotate(texture,0x00ffffffU);model.calls.push_back("Status.SetPaletteEvent");}
            else if(state&8U){palettes.setStatusStateRotate(texture,0xffff00ffU);model.calls.push_back("Status.SetPaletteEvent");}
            else if(state&0x20U){palettes.setStatusReflectRotate(texture);model.calls.push_back("Status.SetPaletteEvent");}
            else if(state&0x40U){palettes.setStatusSapRotate(texture);model.calls.push_back("Status.SetPaletteEvent");}
            else if(state&0x80U){palettes.setStatusRegenRotate(texture);model.calls.push_back("Status.SetPaletteEvent");}
            else if(color){palettes.setStatusFactorRotate(texture,*color);model.calls.push_back("Status.SetPaletteEvent");}
        }
        model.calls.push_back("Status.FlushPalette"); // Original function returns its argument; no mutation.
    }
}
void finishBattlePlayer(BattlePlayerModel& model,BattlePlayerObject& object,BattleState& battle,BattlePersistentState& game) {
    if(object.actorSlot<0 || object.memberId<0) throw Unsupported("Player completion requires its original actor/member binding");
    auto a=battle.actor(unsigned(object.actorSlot));
    if(a.u64(0x648)!=std::uint64_t(object.index)+1 || a.i32(0x10)!=object.memberId || !a.u8(0x628))
        throw Unsupported("Player completion requires its real initialized model");
    finishBattlePlayerNumbers(a,game.members.at(object.memberId),battle,game);
    object.complete=true;
    model.calls.push_back("SetBtlPlayerParam.tail");
}
}
