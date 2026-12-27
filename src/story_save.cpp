#include <cstdlib>
#include <cmath>
#include "battle_ailments.h"
#include "battle_shapes.h"
#include "battle_auto_command.h"
#include "battle_petrification.h"
#include "battle_incapacitation.h"
#include "battle_spells.h"
#include "battle_item_result.h"
#include "battle_victory.h"
#include "battle_disappearance.h"
#include "battle_script_physical.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include "story_save.h"
#include "game_card.h"
#include "sd_asset_directory.h"
#include "text_utf8.h"
#include "gameplay_files.h"
#include "field_modes.h"
#include <cstring>
#include <map>
#include "field_party_reference.h"
#include "field_sentence.h"
#include "field_auto.h"
#include "field_actor_commands.h"
#include "field_poison.h"
#include "debug_profile.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string_view>

namespace seraph {
namespace {
constexpr unsigned maxTicks=1000000,maxRecords=100000;
constexpr int mapFlagsAdoptedPatch=300;
// The replay feature cutoffs below are patch numbers from the 0.1 series.
int checkpointCompatibilityPatch(const std::string& runtime) {
    return runtime.compare(0,4,"0.1.")==0?std::stoi(runtime.substr(4)):std::numeric_limits<int>::max();
}
constexpr std::uintmax_t maxFile=8*1024*1024;
// A portable corruption/compatibility checksum, not an authentication primitive.
struct Fingerprint {
    static constexpr std::uint64_t prime=1099511628211ULL;
    static constexpr auto zeroBytes=[]{
        std::array<std::uint64_t,65> powers{};
        powers[0]=1;
        for(unsigned i=1;i<powers.size();++i)powers[i]=powers[i-1]*prime;
        return powers;
    }();
    std::uint64_t value=14695981039346656037ULL;
    void byte(unsigned char c){value=(value^c)*prime;}
    void number(std::uint64_t n){
        unsigned remaining=8;
        while(n){byte(n&255U);n>>=8;--remaining;}
        value*=zeroBytes[remaining];
    }
    void text(const std::string& s){number(s.size());for(unsigned char c:s)byte(c);}
    template<class T>void words(const T& a){
        // The serialized words stay eight bytes wide. A zero byte only
        // multiplies the accumulator, so sparse arrays can skip whole runs.
        unsigned skipped=0;
        for(const auto word:a){
            const auto n=std::uint64_t(word);
            if(n!=0){
                if(skipped)value*=zeroBytes[skipped];
                skipped=0;
                number(n);
            }else if((skipped+=8)==64){
                value*=zeroBytes[64];
                skipped=0;
            }
        }
        if(skipped)value*=zeroBytes[skipped];
    }
};
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void validate(const StoryInput& a) {
    require(a.repeat>=1 && a.repeat<=maxTicks,"Invalid checkpoint input count");
    const int kind=int(a.kind);require(kind>=0 && kind<=int(StoryInput::Kind::boost),"Unknown checkpoint input");
    require((a.keys&~(0x7f0e80U|battleAutoToggleInput|battleRunHeldInput|fieldMenuGridInput|fieldMenuConsoleInput|fieldDashInput|fieldSafeDashMotorInput|fieldItemsSortInput|fieldReserveInput|fieldScriptButtonOnlyInput))==0,"Unknown checkpoint key");
    require(a.text.size()<=6 && std::all_of(a.text.begin(),a.text.end(),[](unsigned char c){return c>=33 && c<127;}),"Invalid checkpoint name");
    if(a.kind==StoryInput::Kind::tick)require(a.text.empty() && a.amount==0,"Invalid checkpoint tick");
    else require(a.repeat==1 && !a.keys && !a.confirm,"Invalid checkpoint edit");
    if(a.kind==StoryInput::Kind::debugDragoonLoadout)require(a.text.empty(),"Invalid Dragoon loadout input");
    if(a.kind==StoryInput::Kind::debugMemorandomLoadout)require(a.text.empty(),"Invalid Memorandom loadout input");
    // Battle pointer: list*0x10000 + row*2 + pick (lists 0..8: rows, hand boxes, sprites, target buttons).
    if(a.kind==StoryInput::Kind::scriptButton)require(a.text.empty()&&a.amount>=0&&a.amount<256,"Invalid script button");
    else if(a.kind==StoryInput::Kind::battlePointer)require(a.text.empty()&&a.amount>=0&&(a.amount>>16)<=8&&((a.amount&0xffff)>>1)<640,"Invalid battle pointer");
    else if(a.kind==StoryInput::Kind::actorFrequencyWaitProfile||a.kind==StoryInput::Kind::actorRelativeWaitProfile||a.kind==StoryInput::Kind::actorLongWaitProfile||a.kind==StoryInput::Kind::mapFlagsProfile||a.kind==StoryInput::Kind::fieldTeleportProfile||a.kind==StoryInput::Kind::battleEffectAnchorProfile||a.kind==StoryInput::Kind::chapterGateProfile||a.kind==StoryInput::Kind::weaponFlagsProfile||a.kind==StoryInput::Kind::fieldMenuSystem||a.kind==StoryInput::Kind::menuSoundtrack||a.kind==StoryInput::Kind::fieldMenuFormation||a.kind==StoryInput::Kind::fieldMenuAbility||a.kind==StoryInput::Kind::fieldMenuJob||a.kind==StoryInput::Kind::fieldMenuRest)require(a.text.empty()&&(a.amount==0||a.amount==1),"Invalid replay preference");
    else if(a.kind==StoryInput::Kind::menuHostAcknowledgement)require(a.text.empty()&&(a.amount==1||a.amount==2),"Invalid menu host acknowledgement");
    else if(a.kind==StoryInput::Kind::clearSaveResult)require(a.text.empty()&&(a.amount==0||a.amount==1),"Invalid clear-save result");
    else if(a.kind==StoryInput::Kind::assists)require(a.text.empty()&&(a.amount&~0x33)==0&&(a.amount&15)<=2&&(a.amount>>4)<=2,"Invalid assist setting");
    else if(a.kind==StoryInput::Kind::boost)require(a.text.empty()&&a.amount>=0&&StoryBoosts::valid(a.amount>>16,a.amount&0xffff),"Invalid boost setting");
    else if(a.kind!=StoryInput::Kind::scroll)require(a.amount==0,"Invalid checkpoint scroll");
    else require(a.amount>=-10000 && a.amount<=10000 && a.text.empty(),"Invalid checkpoint scroll");
    if((a.kind==StoryInput::Kind::restore || a.kind==StoryInput::Kind::fieldMenu || a.kind==StoryInput::Kind::fieldMenuItems || a.kind==StoryInput::Kind::fieldMenuMagic || a.kind==StoryInput::Kind::fieldMenuEquipment || a.kind==StoryInput::Kind::debugProfileSolNacht || a.kind==StoryInput::Kind::fieldMenuEquipmentAuto))require(a.text.empty(),"Invalid checkpoint restore");
}
}
void StoryJournal::append(const StoryInput& a) {
    validate(a);require(a.repeat==1,"Append one live input at a time");
    require(ticks<maxTicks && inputs.size()<maxRecords,"This checkpoint has reached its session length limit");
    if(a.kind==StoryInput::Kind::tick){++ticks;
        if(!inputs.empty()){auto& last=inputs.back();if(last.kind==a.kind && last.keys==a.keys && last.confirm==a.confirm){++last.repeat;return;}}
    }
    inputs.push_back(a);
}
FieldDispatch applyStoryInput(FieldStoryRuntime& s,const StoryInput& a) {
    switch(a.kind) {
    case StoryInput::Kind::fieldMenuFormation:s.requestFieldFormationMenu(a.amount);break;
    case StoryInput::Kind::fieldMenuAbility:s.requestFieldAbilityMenu(a.amount);break;
    case StoryInput::Kind::fieldMenuJob:s.requestFieldJobMenu(a.amount);break;
    case StoryInput::Kind::fieldMenuRest:s.requestFieldRestMenu(a.amount);break;
    case StoryInput::Kind::fieldMenuSystem:s.requestFieldSystemMenu(a.amount);break;
    case StoryInput::Kind::menuHostAcknowledgement:s.acknowledgeMenuHostAction(FieldMenuHostAction(a.amount));break;
    case StoryInput::Kind::clearSaveResult:s.clearSaveResult(a.amount!=0);break;
    case StoryInput::Kind::assists:s.setAssists(a.amount&15,a.amount>>4);break;
    case StoryInput::Kind::boost:s.setBoost(a.amount>>16,a.amount&0xffff);break;
    case StoryInput::Kind::menuSoundtrack:s.systemMenusAdopted=true;fieldConfigChoice(s.battlePersistent,0x1cf+a.amount);break;
    case StoryInput::Kind::actorFrequencyWaitProfile:s.useLegacyActorFrequencyWaits(a.amount!=0);break;
    case StoryInput::Kind::actorRelativeWaitProfile:s.useLegacyActorRelativeWaits(a.amount!=0);break;
    case StoryInput::Kind::actorLongWaitProfile:s.useLegacyActorLongWaits(a.amount!=0);break;
    case StoryInput::Kind::mapFlagsProfile:s.scene.view.useLegacyMapFlags(a.amount!=0);break;
    case StoryInput::Kind::fieldTeleportProfile:s.useLegacyFieldTeleport(a.amount!=0);break;
    case StoryInput::Kind::battleEffectAnchorProfile:s.useLegacyEffectAnchors(a.amount!=0);break;
    case StoryInput::Kind::chapterGateProfile:s.useLegacyChapterGate(a.amount!=0);break;
    case StoryInput::Kind::weaponFlagsProfile:s.battlePersistent.legacyWeaponPriceFlags=a.amount!=0;break;
    case StoryInput::Kind::scriptButton:s.pressScriptButton(a.amount);break;
    case StoryInput::Kind::battlePointer:s.pointBattleMenu(a.amount>>16,(a.amount&0xffff)>>1,(a.amount&1)!=0);break;
    case StoryInput::Kind::tick:return s.tick(a.keys,a.confirm);
    case StoryInput::Kind::fieldMenu:s.requestFieldMenu(false,false,false,false);break;
    case StoryInput::Kind::fieldMenuItems:s.requestFieldMenu(true,false,false,false);break;
    case StoryInput::Kind::fieldMenuMagic:s.requestFieldMenu(true,true,false,false);break;
    case StoryInput::Kind::fieldMenuEquipment:s.requestFieldMenu(true,true,true,false);break;
    case StoryInput::Kind::fieldMenuEquipmentAuto:s.requestFieldMenu(true,true,true,true);break;
    case StoryInput::Kind::debugProfileSolNacht:applySolNachtDebugProfile(s);break;
    case StoryInput::Kind::debugDragoonLoadout:applyDragoonDebugLoadout(s);break;
    case StoryInput::Kind::debugMemorandomLoadout:applyMemorandomDebugLoadout(s);break;
    case StoryInput::Kind::name:
        require(s.scene.nameInput.active && s.scene.nameInput.stage==1,"Checkpoint name entry is out of sequence");s.scene.nameInput.edit(a.text);break;
    case StoryInput::Kind::restore:
        require(s.scene.nameInput.active,"Checkpoint name restore is out of sequence");s.scene.nameAction=FieldNameAction::restore;break;
    case StoryInput::Kind::scroll:
        require(s.scene.helpInput.active && s.scene.helpInput.stage==1,"Checkpoint Help scroll is out of sequence");s.scene.helpInput.scrollBy(a.amount,s.scene.helpCatalog);break;
    }
    return {};
}
static std::uint64_t stateFingerprint(const FieldStoryRuntime& s,bool legacy=false) {
    Fingerprint h;h.number(s.frame);
    if(s.scene.appFlags!=FieldSceneServices::initialAppFlags){h.text("FieldAppFlags");h.number(s.scene.appFlags);}
    if(s.jobMenuAdopted){
        h.text("JobMenu160");h.number(s.fieldJobMenuPending());h.number(s.battlePersistent.learnedJobs);
        if(s.fieldMenu.active()){h.number(s.fieldMenu.jobEnabled);h.number(s.fieldMenu.jobFollow);}
    }
    if(s.abilityMenuAdopted){
        h.text("AbilityMenu159");h.number(s.fieldAbilityMenuPending());
        if(s.fieldMenu.active()){h.number(s.fieldMenu.abilityEnabled);h.words(s.fieldMenu.ability.equipped);}
        h.number(s.battlePersistent.selectAbilityCount);h.words(s.battlePersistent.selectAbilities);
    }
    if(s.formationMenusAdopted){
        h.text("FormationMenus158");h.number(s.fieldFormationMenuPending());
        if(s.fieldMenu.active()){h.number(s.fieldMenu.formationEnabled);const auto& w=s.fieldMenu.formationWidget;
            h.number(w.active);h.number(w.selected);h.number(w.dragRow);h.number(w.dragItem);h.words(w.marks);}
    }
    if(s.assists.used){h.text("Assists");h.number(s.assists.encounters);h.number(s.assists.text);
        if(!s.battlePersistent.boosts.original()){h.text("Boosts");h.words(s.battlePersistent.boosts.values);}} // Absent in original play.
    if(s.debugProfile){h.text("DebugProfile122");h.number(s.debugProfile);h.number(s.battlePersistent.learnedJobs);}
    if(const auto p=s.pendingBattlePointer()){h.text("BattlePointer248");h.number(p->list);h.number(p->row);h.number(p->pick);} // Transient; absent before 0.1.248.
    if(s.scene.scriptButtons&&std::any_of(s.scene.scriptButtons->begin(),s.scene.scriptButtons->end(),[](const auto& b){return bool(b);})){
        h.text("ScriptButtons248");for(const auto& b:*s.scene.scriptButtons){h.number(bool(b));if(b)for(int n:{b->id,b->bank,b->message,b->x,b->y,b->width,b->height,int(b->select),int(b->follow)})h.number(n);}
    }
    if(const auto& p=s.pendingScriptButton()){h.text("ScriptButtonPress248");h.number(p->id);h.number(p->select);}
    if(s.saveSceneOpen()){h.text("SaveScene248");h.number(int(s.menuHostAction));} // Absent from every earlier state.
    if(s.debugProfile==3){h.text("Memorandom149");h.number(s.battlePersistent.configCommandMemory);}
    if(s.systemMenusAdopted){
        h.text("SystemMenus156");const auto& g=s.battlePersistent;
        for(int value:{g.configActive,g.configCommandMemory,g.configBattleSpeed,g.configMessageSpeed,g.configBgmVolume,g.configSeVolume,g.configMovement,g.configCursor,g.configFixScreen,g.configSoundtrack})h.number(value);
        h.number(int(s.menuHostAction));h.number(s.fieldSystemMenuPending());h.number(s.fieldSystemSoundtrack());
        h.number(s.banks.variable(5,6));
        if(s.fieldMenu.active()){const auto& m=s.fieldMenu;h.number(m.systemEnabled);h.number(m.saveAllowed);h.number(m.configRow);h.number(m.configSoundtrackDisplay);h.number(m.confirmSelection);}
    }
    if(s.background&&s.background->data) {
        h.text("FieldBackground");h.words(s.work.background);h.number(s.background->clock.tick());
        h.words(s.background->textures);
    }
    if(s.work.mapNameScripted){h.text("MapName150");h.number(s.work.mapNameEnabled);h.number(s.work.mapNameId);}
    if(s.work.dialogueControlsScripted||s.scene.scriptMessageOwned){
        h.text("DialogueControls153");h.number(s.work.messageSkipMode);h.number(s.work.mapNameEnabled);
        h.number(s.work.mapNameId);h.number(s.work.headerMapNameEnabled);
        const auto& m=s.scene.message;h.words(m.words);h.number(m.windowPosition());h.number(m.alignment);h.text(m.speaker);
        h.number(m.lines.size());for(const auto& line:m.lines)h.text(line);
        h.number(s.scene.nextFrameTriggers.size());for(const auto& t:s.scene.nextFrameTriggers){h.number(t.type);h.number(t.parameter);}
    }
    if(s.scene.scriptMessageOwned) {
        h.text("ScriptMessage162");
        if(const auto& mode=s.scene.eventMode) {
            h.number(mode->current);h.number(mode->next);h.number(mode->currentParameter);h.number(mode->nextParameter);
        }
        h.number(s.modeWork.previous);
        const auto roots=s.loop?s.loop->messageWaitingRoots():std::vector<std::array<int,2>>{};
        h.number(roots.size());for(const auto& root:roots)h.words(root);
    }
    if(s.scene.yesNo.active||s.scene.yesNo.result>=0) {
        const auto& choice=s.scene.yesNo;h.text("FieldYesNo163");
        h.number(choice.active);h.number(choice.allowCancel);h.number(choice.cursor);h.number(choice.result);
        h.words(choice.rect);for(const auto& label:choice.labels)h.text(label);
        const auto roots=s.loop?s.loop->choiceWaitingRoots():std::vector<std::array<int,2>>{};
        h.number(roots.size());for(const auto& root:roots)h.words(root);
        if(choice.multiple) {
            h.text("FieldMultiChoice182");h.number(choice.first);h.number(choice.labels.size());
            const auto branches=s.loop?s.loop->multiChoiceWaitingRoots():std::vector<std::vector<int>>{};
            h.number(branches.size());for(const auto& row:branches){h.number(row.size());h.words(row);}
        }
    }
    if(s.chapterGateVisible()) {
        const auto& c=*s.scene.connect;
        h.text("ChapterGate225");h.number(c.current);h.number(c.next);h.number(c.selection);h.number(unsigned(s.menuHostAction));
    }
    if(s.scene.textboxWaitUsed) {
        h.text("TextboxMusicWait178");
        h.number(s.modeWork.textboxFrames);h.number(s.musicClock.bank);h.number(s.musicClock.id);
        h.number(s.musicClock.started);h.number(s.musicClock.stoppedAt.value_or(UINT32_MAX));
    }
    if(!legacy){h.number(s.fieldScene.fbd0);h.number(s.playerControl.keyActive);h.number(s.playerControl.moveEnded);h.number(s.playerControl.idleTicks);}
    if(s.scene.scriptFlashOwned){
        h.text("ScriptFlash154");const auto& f=s.scene.fade;
        h.number(f.state);h.number(f.nextState);h.number(f.mode);h.number(f.type);h.number(f.color);
        h.number(f.progress);h.number(f.duration);h.number(f.flashColor);h.number(f.flashCount);
        const auto roots=s.loop?s.loop->flashWaitingRoots():std::vector<int>{};h.number(roots.size());h.words(roots);
        h.number(s.scene.nextFrameTriggers.size());for(const auto& t:s.scene.nextFrameTriggers){h.number(t.type);h.number(t.parameter);}
    }
    if(s.scene.screenFilter) {
        h.text("FieldScreenFilter173");
        const auto& f=*s.scene.screenFilter;
        h.number(f.kind);h.number(f.color);h.number(f.strengthBits);h.words(f.flags);h.number(f.word);h.number(f.floatBits);
    }
    h.number(s.mapId);h.number(s.mapGeneration);h.number(s.randomDraws);
    if(s.loadedStoryBank()!=0){
        h.text("StoryMapBank238");h.number(s.loadedStoryBank());h.number(s.banks.messageBank.value_or(-1));
    }
    if(s.map.scriptOverheadChanged) {
        h.text("FieldMapOverhead168");h.number(s.map.overhead);h.number(s.map.scriptFlags&4U);
    }
    if(s.map.scriptCameraClampChanged){h.text("FieldCameraClamp254");h.number(s.map.clampCamera);}
    if(s.map.scriptReferenceFlagsChanged&&!s.scene.view.legacyMapFlags&&s.banks.map){
        h.text("FieldMapReferenceFlags300");h.words(s.banks.map->flags);
    }
    if(s.map.scriptFlags&0x2000U)h.text("FieldMapEventStartsDisabled190");
    if(s.map.scriptFlags&0x800U)h.text("FieldMapDc31_248"); // Script-set save-menu gate bit; absent before.
    if(s.map.scriptRectChanged) {
        h.text("FieldFillMapRect165");
        h.number(s.map.layers.size());
        for(const auto& layer:s.map.layers) {
            h.number(layer.tiles.size());h.words(layer.tiles);
            h.number(layer.effects.size());h.words(layer.effects);
        }
    }
    if(s.scene.effects) for(const auto& record:s.scene.effects->records) {
        if(!record.state || (record.sourceCharacter<0&&record.targetCharacter<0)) continue;
        const auto& effects=*s.scene.effects;
        const auto real=[&](float value){std::uint32_t bits;std::memcpy(&bits,&value,sizeof(bits));h.number(bits);};
        h.text("FieldEffectAttachment166");h.number(record.index);h.number(record.state);h.number(record.flags);
        h.number(record.sourceCharacter);h.number(record.targetCharacter);h.number(record.observe);h.words(record.position);
        for(int actor:{record.sourceActor,record.targetActor}) {
            h.number(actor);
            const int index=effects.actorObject.at(actor);h.number(index);
            if(index>=0) {const auto& object=effects.objects.at(index);real(object.x);real(object.y);}
        }
        h.number(record.controller);
        if(record.controller>=0) {
            const auto& controller=effects.controllers.at(record.controller);
            h.number(controller.drawOrder);h.number(controller.duration);real(controller.elapsed);
            for(const auto& key:controller.keys) h.words(key.bytes);
        }
    }
    h.number(s.battleGame.current);h.number(s.battleGame.requested);h.number(s.battlePersistent.random.used());h.words(s.battle.words);
    if(s.battleInit.nextFormationActor||s.battleInit.formationScriptPending){
        h.text("BattleFormationInit252");h.number(s.battleInit.nextFormationActor);h.number(s.battleInit.formationScriptPending);
    }
    if(!s.battleScene.bottomMessageLines.empty()){
        h.text("BattleBottomMessage229");
        for(const auto& line:s.battleScene.bottomMessageLines)h.text(line);
    }
    for(const auto& [id,m]:s.battlePersistent.members){h.number(id);h.words(m.words);}
    if(!s.battlePersistent.learnedEntries.empty()){
        h.text("BattleApLearning229");
        for(const auto& [kind,id]:s.battlePersistent.learnedEntries){h.number(kind);h.number(id);}
    }
    for(unsigned bank=0;bank<5;++bank) {
        constexpr int flags[]{128,512,96,512,32},vars[]{128,80,512,24,8};
        for(int i=0;i<flags[bank];++i)h.number(s.banks.flag(bank,i));
        for(int i=0;i<vars[bank];++i)h.number(s.banks.variable(bank,i));
    }
    if(s.actors)for(unsigned i=0;i<64;++i)h.words(s.actors->at(i).words);
    if(s.scene.partyMembers)h.words(s.scene.partyMembers->ids());
    if(s.banks.inventory&&s.banks.inventory->sortMode){h.text("ItemSort248");h.number(s.banks.inventory->sortMode);} // Absent before 0.1.248.
    if(s.banks.inventory){h.number(s.banks.inventory->activeBag);for(const auto& a:s.banks.inventory->counts)h.words(a);for(const auto& a:s.banks.inventory->slots)h.words(a);}
    if(s.scene.money){h.number(s.scene.money->wallets[0]);h.number(s.scene.money->wallets[1]);h.number(s.scene.money->side);}
    const auto& learned=s.battlePersistent;
    const auto nonzero=[](const auto& bank){return std::any_of(bank.begin(),bank.end(),[](auto n){return n!=0;});};
    const auto thirdGil=s.scene.money?s.scene.money->wallets[2]:0;
    if(thirdGil||(s.scene.money&&s.scene.money->side==2)||learned.bagSide==2||
        nonzero(learned.sharedAbilities[2])||nonzero(learned.sharedMagic[2])){
        h.text("ThirdItemBag304");h.number(thirdGil);h.number(learned.bagSide);
        h.words(learned.sharedAbilities[2]);h.words(learned.sharedMagic[2]);
    }
    for(const auto& name:s.names.members)h.text(name);
    h.text(s.scene.nameInput.text);h.number(s.scene.nameInput.stage);h.number(s.scene.nameInput.active);
    h.number(s.scene.helpInput.active);h.number(s.scene.helpInput.stage);h.number(s.scene.helpInput.scroll);
    h.number(s.lifecycle.size());h.number(s.loop?s.loop->rootCount():0);
    if(s.loop)for(const auto& t:s.loop->trace()){h.number(t.event);h.number(t.block);h.number(t.sourceOffset);}
    if(s.worldMap){const auto& m=*s.worldMap;h.text("WorldMap309");h.number(m.tab);h.number(m.selection);h.number(m.places.size());h.number(m.list.size());
        for(const auto v:{m.view[0],m.view[1],m.zoom[0],m.zoom[1],m.target[0],m.target[1]})h.number(std::uint64_t(std::int64_t(std::lround(v*256.0f))));}
    if(s.fieldMenu.active()){h.text("FieldMenu109");h.words(s.fieldMenu.state.words);h.number(s.fieldMenu.previousKeys);h.text(s.fieldMenu.notice);}
    if(s.fieldMenu.active()&&s.fieldMenu.reserveNavigation)h.text("FieldMenuReserveNavigation");
    if(s.fieldMenu.active()&&s.fieldMenu.preferredColumn>=0){h.text("FieldMenuPreferredColumn");h.number(s.fieldMenu.preferredColumn);}
    if(s.fieldMenu.active()&&s.fieldMenu.commandFocus>=0){h.text("FieldMenuCommandFocus");h.number(s.fieldMenu.commandFocus);}
    if(s.fieldShop) {
        const auto& shop=*s.fieldShop;
        h.text("FieldShop170");h.number(shop.active);h.number(shop.definition.magic);h.number(shop.definition.title);
        h.number(shop.definition.ids.size());h.words(shop.definition.ids);h.number(shop.rows.size());h.words(shop.rows);
        h.number(int(shop.phase));h.number(shop.cursor);h.number(shop.top);h.number(shop.quantity);h.number(shop.total);h.text(shop.notice);
    }
    if(s.clearSave){h.text("ClearSave309");h.number(s.clearSave->state);h.number(s.clearSave->selection);h.number(s.clearSave->awaitingResult);}
    if(s.shopMagicPurchased) {
        h.text("ShopMagic170");for(unsigned b=0;b<2;++b)h.words(learned.sharedMagic[b]);
    }
    if(s.scene.scriptKnowledgeOwned){
        h.text("ScriptKnowledge227");h.number(s.battlePersistent.learnedJobs);
        for(unsigned b=0;b<2;++b)h.words(learned.sharedMagic[b]);
    }
    // Absent before 0.1.308: op 0x0d's shared ability tables and op 0x14's entry bits.
    if(s.scene.scriptAbilityOwned){h.text("ScriptAbility308");for(unsigned b=0;b<2;++b)h.words(learned.sharedAbilities[b]);}
    if(learned.entryMembers){h.text("PartyEntry308");h.number(learned.entryMembers);}
    if(s.banks.timer.flags||s.banks.timer.ticks||s.banks.timer.sub){h.text("ScriptTimer309");h.number(s.banks.timer.flags);h.number(s.banks.timer.ticks);h.number(s.banks.timer.sub);}
    if(s.banks.map&&s.banks.map->scriptEnvironment){
        h.text("ScriptMapEnvironment228");h.number(s.banks.map->values[0]);h.number(s.banks.map->values[5]);
    }
    if(s.fieldMenu.active()&&s.fieldMenu.itemsEnabled)h.text("FieldItems119.enabled");
    if(s.fieldMenu.active()&&s.fieldMenu.restItemsEnabled)h.text("RestItems206.enabled");
    if(s.fieldRestMenuPending())h.text("RestItems206.pending");
    if(s.fieldItemsPending())h.text("FieldItems119.pending");
    if(s.fieldMagicPending())h.text("FieldMagic120.pending");
    if(s.fieldEquipmentAutoPending())h.text("FieldEquipmentAuto122.pending");
    if(s.fieldMenu.active()&&s.fieldMenu.equipmentAutoEnabled)h.text("FieldEquipmentAuto122.enabled");
    if(s.fieldEquipmentPending())h.text("FieldEquipment121.pending");
    if(s.fieldMenu.active()&&s.fieldMenu.equipmentEnabled){const auto& e=s.fieldMenu.equipment;h.text("FieldEquipment121.enabled");h.number(e.ids.size());h.words(e.ids);h.number(e.keys.size());h.words(e.keys);h.number(e.cursor);}
    if(s.fieldMenu.active()&&s.fieldMenu.magicEnabled){const auto& m=s.fieldMenu.magic;h.text("FieldMagic120.enabled");h.number(m.commands.size());h.words(m.commands);h.number(m.commandEnabled.size());h.words(m.commandEnabled);h.number(m.spells.size());h.words(m.spells);h.words(m.icons);h.words(m.selectable);h.number(m.columns);h.number(m.cursor);}

    // The new event2 owner is explicit, while all pre124 palette profiles keep
    // their historical fingerprint shape. Float bits include active color work.
    for(int id=0;id<512;++id)if(s.resources.palette.controllers.controller(id).magicRotate||s.resources.palette.controllers.controller(id).statusRotate||s.resources.palette.controllers.controller(id).statusColor){
        const auto& c=s.resources.palette.controllers.controller(id);const auto& t=s.resources.palette.controllers.texture(id);
        h.text(c.statusColor?"BattleStatusColor128":c.statusRotate?"BattleStatusPalette126":"BattleMagicPalette124");h.number(id);h.number(c.flags);h.number(c.elapsed);h.number(c.duration);h.number(c.loops);h.number(c.reverse);
        h.number(c.eventMode);h.number(c.eventLoops);h.number(c.staticAttackFlash);h.number(c.staticDisappearance);h.number(c.scriptFade);
        const auto color=[&](const PaletteColor& p){h.number(p.blend);h.number(p.staticDisappearance);h.number(p.eventBlend);
            for(const auto& array:{p.multiply,p.add})for(float n:array){std::uint32_t bits;std::memcpy(&bits,&n,sizeof(bits));h.number(bits);}};
        color(c.target);color(c.eventStart);color(c.eventEnd);h.number(t.valid);h.number(t.references);color(t.color);
    }
    if(s.battleGame.current==4&&battleStrikeScriptFrame(s.battle,s.battleScene.script)==161){
        h.text("ScriptedStrikeOrder146");for(const auto& model:s.battleModels)h.number(model.objectPriority);
    }
    for(unsigned slot=0;slot<s.battleModels.size();++slot) {
        const auto& model=s.battleModels[slot];
        if(!model.disintegration)continue;
        h.text("BossDisintegration177");h.number(slot);h.number(model.visible);
        for(float value:{model.disintegration->top,model.disintegration->height,model.disintegration->offsetX,model.placement.current[1]}) {
            std::uint32_t bits;std::memcpy(&bits,&value,sizeof(bits));h.number(bits);
        }
    }
    if(s.scene.effects)for(int id:s.scene.effects->particlePool.used) {
        const auto& particle=s.scene.effects->particles.at(id);
        if(particle.bossFragment){h.text("BossFragment177");h.number(id);h.words(particle.image.words);}
    }
    return h.value;
}
std::uint64_t storyStateFingerprint(const FieldStoryRuntime& s){return stateFingerprint(s);}
int ownGameTextWidth(const std::string& text) {
    int width=0;
    for(const char byte:text){
        const auto c=static_cast<unsigned char>(byte);
        if((c&0xc0U)==0x80U)continue;                 // the rest of a letter
        width+=c>=0xe3U?20:10;                        // from U+3000: letters as wide as high
    }
    return width;
}
void configureStoryFixedWidth10(FieldStoryRuntime& runtime) {
    // The original's texts are measured by their bytes, which every recorded
    // session relies on. A game of one's own counts letters: with bytes a
    // Greek line would break at half its width.
    if(gameCardBeside(runtime.assetsRoot()))runtime.setFieldTextLayout(ownGameTextWidth);
    else runtime.setFieldTextLayout([](const std::string& text){return int(text.size())*10;});
}
namespace {
// Historical GDI+ MeasureString, one UTF-16 unit at a time, Segoe UI 16 px,
// GenericTypographic with trailing spaces. These advances affect pagination
// and replay only. The SDL pixel font remains the renderer.
constexpr unsigned char windowsAdvances[]={
    4,4,6,9,8,13,12,3,4,4,6,10,3,6,3,6,
    8,8,8,8,8,8,8,8,8,8,3,3,10,10,10,7,
    15,10,9,9,11,8,7,10,11,4,5,9,7,14,11,12,
    8,12,9,8,8,10,9,14,9,8,9,4,6,4,10,6,
    4,8,9,7,9,8,5,9,9,3,3,7,3,13,9,9,
    9,9,5,6,5,9,7,11,7,7,7,4,3,4,10,4,
    10,10,10,10,4,0,10,10,10,10,10,10,10,10,10,10,
    10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,
    4,4,8,8,8,8,3,7,6,14,6,8,10,0,14,6,
    6,10,5,5,4,9,7,3,3,5,6,8,14,14,15,7,
    10,10,10,10,10,10,13,9,8,8,8,8,4,4,4,4,
    11,11,12,12,12,12,12,10,12,10,10,10,10,8,8,8,
    8,8,8,8,8,8,13,7,8,8,8,8,3,3,3,3,
    8,9,9,9,9,9,9,10,9,9,9,9,9,7,9,7
};
constexpr unsigned char windowsPunctuation[]={
    8,16,8,16,5,4,2,8,3,3,2,0,0,0,0,0,
    6,6,8,8,16,16,7,6,3,3,3,3,6,6,6,6,
    6,6,6,6,4,9,11,4,0,0,0,0,0,0,0,2,
    19,23,3,6,8,5,5,5,6,5,5,12,7,7,6,13
};
constexpr std::uint64_t historicalLayoutId(){
    std::uint64_t h=14695981039346656037ULL;
    for(int c=33;c<127;++c)h=(h^windowsAdvances[c-32])*1099511628211ULL;
    return h;
}
static_assert(historicalLayoutId()==storyWindows16Layout);
}
void configureStoryWindows16(FieldStoryRuntime& runtime){
    runtime.setFieldTextLayout([](const std::string& text){
        int width=0;
        for(const auto c:utf8ToWide(text)){
            if(c=='\n')continue;
            if(c>=32&&c<=255)width+=windowsAdvances[c-32];
            else if(c>=0x2000&&c<=0x203f)width+=windowsPunctuation[c-0x2000];
            else throw Unsupported("Legacy Windows session needs a glyph outside its measured layout.");
        }
        return width;
    });
}
namespace {
bool previewArtwork(const std::filesystem::path& relative) {
    if(relative.extension()==".png" || relative=="sysanm.dat")return true;
    if(relative.has_parent_path() || relative.extension()!=".dat")return false;
    const auto stem=relative.stem().string();
    for(const std::string_view prefix:{"fldchr","mc","feimg","mon","btlbg","sysimg","efcimg"}) {
        if(stem.compare(0,prefix.size(),prefix)!=0)continue;
        const auto key=std::string_view(stem).substr(prefix.size());
        if(!key.empty() && key.front()>='0' && key.front()<='9' && key.find('_')!=key.npos &&
            std::all_of(key.begin(),key.end(),[](char c){return (c>='0' && c<='9') || c=='_';}))return true;
    }
    return false;
}
std::uint64_t assetFingerprint(const std::filesystem::path& root,bool replayDataOnly) {
    std::vector<std::filesystem::path> files;
    const auto include=[&](const std::filesystem::path& path){
        return !replayDataOnly || !previewArtwork(path.lexically_relative(root));
    };
#ifdef __3DS__
    std::map<std::filesystem::path,std::uintmax_t> sizes;
    const auto entries=sdAssetDirectory(root);
    const bool flat=entries&&std::none_of(entries->begin(),entries->end(),[](const auto& entry){return entry.directory;});
    if(flat){
        for(const auto& entry:*entries)if(include(entry.path)){
            files.push_back(entry.path);
            sizes.emplace(entry.path,entry.size);
        }
    }else
#endif
    {
        for(const auto& e:std::filesystem::recursive_directory_iterator(root))
            if(e.is_regular_file() && include(e.path()))files.push_back(e.path());
    }
    std::sort(files.begin(),files.end());Fingerprint h;
    std::vector<char> buf(65536); // Heap, not stack: handheld stacks are small (M1).
    for(const auto& p:files){
        h.text(p.lexically_relative(root).generic_string());
#ifdef __3DS__
        h.number(flat?sizes.at(p):std::filesystem::file_size(p));
#else
        h.number(std::filesystem::file_size(p));
#endif
        std::ifstream in(p,std::ios::binary);require(bool(in),"Cannot check game data for saves");
        while(in){in.read(buf.data(),std::streamsize(buf.size()));for(std::streamsize i=0;i<in.gcount();++i)h.byte(static_cast<unsigned char>(buf[std::size_t(i)]));}
        require(in.eof(),"Game data could not be read");
    }
    require(!files.empty(),"No game data found");return h.value;
}
}
namespace {
// Content identity v2 (docs/NATIVE_SAVE_IDENTITY.md): the listed gameplay
// files by lower-case name, independent of folder layout, file-name case,
// stray files, artwork and audio encoding.
std::uint64_t gameDataContent(const std::filesystem::path& root,const ContentProgress& progress) {
    std::map<std::string,std::filesystem::path> present;
    const auto add=[&](const std::filesystem::path& path){
        auto name=path.filename().string();
        for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
        present.emplace(std::move(name),path);
    };
#if defined(__3DS__) || defined(__vita__)
    if(const auto entries=sdAssetDirectory(root)){
        for(const auto& entry:*entries)if(!entry.directory)add(entry.path);
    }else
#endif
    {
        for(const auto& e:std::filesystem::directory_iterator(root))
            if(e.is_regular_file())add(e.path());
    }
    Fingerprint h;h.text("ffseraph.gamedata/2");std::size_t found=0,done=0;
    constexpr auto total=std::size(gameplay_files::entries);
    for(const auto& entry:gameplay_files::entries) {
        if(progress)progress(done++,total);
        h.text(entry.name);
        const auto file=present.find(entry.name);
        if(file==present.end()){h.byte(0);continue;}
        ++found;h.byte(1);
        const auto data=Bytes::load(file->second);
        if(entry.use==gameplay_files::Use::duration) {
            std::uint64_t frames=~0ULL;
            try{frames=fieldVorbisFrames(data);}catch(const std::exception&){}
            h.number(frames);
        }else{h.number(data.data.size());for(const auto b:data.data)h.byte(b);}
    }
    require(found!=0,"No game data found");
    if(progress)progress(total,total);
    return h.value;
}
}
std::uint64_t storyGameDataContent(const std::filesystem::path& root) {return gameDataContent(root,{});}
std::uint64_t storyGameDataContent(const std::filesystem::path& root,const ContentProgress& progress) {return gameDataContent(root,progress);}
GameDataIdentity storyGameDataIdentity(const std::filesystem::path& root) {
    GameDataIdentity identity{assetFingerprint(root,true),gameDataContent(root,{})};
    if(auto card=gameCardBeside(root))identity.game=std::move(card->game);
    return identity;
}
std::uint64_t storyAssetFingerprint(const std::filesystem::path& root) {return assetFingerprint(root,false);}
std::uint64_t storyReplayDataFingerprint(const std::filesystem::path& root) {return assetFingerprint(root,true);}
bool storyReplayAssetsMatch(const StoryCheckpoint& saved,std::uint64_t selected,std::optional<std::uint64_t> replayData) {
    if(saved.assets==selected)return true;
    if(!replayData)return false;
    if(saved.replayData)return saved.replayData==replayData;
    // Legacy player saves recorded only the full asset checksum. These two
    // stock extracts were audited against the same replay data fingerprint.
    constexpr std::uint64_t android=12678790212838797241ULL,mobile=12911898339405630654ULL;
    constexpr std::uint64_t stockReplayData=7910758241964154391ULL;
    return (saved.assets==android || saved.assets==mobile) && *replayData==stockReplayData;
}
namespace {
std::string readCheckedPayload(const std::filesystem::path& path) {
    require(std::filesystem::file_size(path)<=maxFile,"Save file is too large");std::ifstream in(path,std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)),{});require(bool(in),"Save could not be read");
    const auto end=bytes.rfind("\nchecksum ");require(end!=std::string::npos,"Save file is incomplete");
    Fingerprint hash;const auto payload=bytes.substr(0,end+1);hash.text(payload);std::istringstream checksum(bytes.substr(end+10));std::uint64_t expected=0;std::string extra;
    require(bool(checksum>>expected) && !(checksum>>extra) && hash.value==expected,"Save file is damaged");
    return payload;
}
void writeCheckedPayload(const std::filesystem::path& path,const std::string& payload) {
    require(payload.size()<maxFile-64,"Save file is too large");Fingerprint hash;hash.text(payload);
    if(path.has_parent_path())std::filesystem::create_directories(path.parent_path());
    auto temporary=path;temporary+=L".tmp-"+std::to_wstring(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        {std::ofstream out(temporary,std::ios::binary|std::ios::trunc);out<<payload<<"checksum "<<hash.value<<'\n';out.close();require(bool(out),"Save could not be written");}
#ifdef _WIN32
        require(MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,"Save could not be replaced");
#else
        std::filesystem::rename(temporary,path);
#endif
    }catch(...){std::error_code ignored;std::filesystem::remove(temporary,ignored);throw;}
}
StoryJournal readInputs(std::istream& data,unsigned count,unsigned limit) {
    require(count<=maxRecords,"Save file has invalid metadata");
    StoryJournal journal;
    unsigned actions=0;
    for(unsigned i=0;i<count;++i){StoryInput a;int kind=0,confirm=0;
        require(bool(data>>kind>>a.repeat>>a.keys>>confirm>>a.amount>>std::quoted(a.text)) && (confirm==0 || confirm==1),"Save input is incomplete");
        a.kind=StoryInput::Kind(kind);a.confirm=confirm!=0;validate(a);
        if(limit!=maxTicks){require(a.repeat<=limit-actions,"Suspend exceeds its input limit");actions+=a.repeat;}
        if(a.kind==StoryInput::Kind::tick){require(journal.ticks<=maxTicks-a.repeat,"Save session is too long");journal.ticks+=a.repeat;}
        journal.inputs.push_back(std::move(a));
    }
    return journal;
}
void writeInputs(std::ostream& data,const StoryJournal& journal) {
    require(journal.inputs.size()<=maxRecords && journal.ticks<=maxTicks,"Save session is too long");
    for(const auto& a:journal.inputs){validate(a);data<<int(a.kind)<<' '<<a.repeat<<' '<<a.keys<<' '<<a.confirm<<' '<<a.amount<<' '<<std::quoted(a.text)<<'\n';}
}
void validateSuspend(const StorySuspend& s) {
    require(!s.anchor.suspend,"A session cannot contain another suspended session");
    require(storyCheckpointRuntimeSupported(s.runtime),"Unsupported suspend runtime");
    require(s.formation>=-1&&s.formation<=32767&&s.background>=0&&s.background<=255,"Invalid suspend encounter");
    unsigned actions=0;
    for(const auto& a:s.journal.inputs){
        validate(a);require(a.repeat<=s.maxInputs-actions,"Suspend exceeds its input limit");actions+=a.repeat;
    }
}
}
bool storyCheckpointRuntimeSupported(const std::string& runtime) {
    if(runtime=="0.3.9")return true;
    if(runtime=="0.2.18"||runtime=="0.2.19"||runtime=="0.2.20"||runtime=="0.2.21"||runtime=="0.2.22"||runtime=="0.2.23"||runtime=="0.2.24"||runtime=="0.2.25"||runtime=="0.2.26"||runtime=="0.2.27"||runtime=="0.3.0"||runtime=="0.3.1"||runtime=="0.3.2"||runtime=="0.3.3"||runtime=="0.3.5"||runtime=="0.3.6"||runtime=="0.3.7")return true;
    if(runtime==checkpointRuntime||runtime=="0.2.0"||runtime=="0.2.1"||runtime=="0.2.2"||runtime=="0.2.3"||runtime=="0.2.4"||runtime=="0.2.5"||runtime=="0.2.6"||runtime=="0.2.7"||runtime=="0.2.8"||runtime=="0.2.9"||runtime=="0.2.10"||runtime=="0.2.11"||runtime=="0.2.12"||runtime=="0.2.13"||runtime=="0.2.14"||runtime=="0.2.15"||runtime=="0.2.16"||runtime=="0.2.17")return true;
    static constexpr std::string_view prefix="0.1.";
    if(runtime.size()<=prefix.size()||runtime.size()>prefix.size()+3||runtime.compare(0,prefix.size(),prefix)!=0||runtime[prefix.size()]=='0')return false;
    int patch=0;
    for(std::size_t i=prefix.size();i<runtime.size();++i){
        if(runtime[i]<'0'||runtime[i]>'9')return false;
        patch=patch*10+(runtime[i]-'0');
    }
    return patch>=checkpointFirstArchivedPatch&&patch<=checkpointLastArchivedPatch&&patch!=checkpointAbsentPatch;
}
StoryCheckpoint readStoryCheckpoint(const std::filesystem::path& path) {
    const auto payload=readCheckedPayload(path);
    std::string extra;
    std::istringstream data(payload);std::string magic;unsigned format=0,count=0;StoryCheckpoint c;
    require(bool(data>>magic>>format>>std::quoted(c.runtime)) && magic=="FFSERAPH_CHECKPOINT" && (format==1 || format==2),"Save format is not supported");
    require(storyCheckpointRuntimeSupported(c.runtime),"Save belongs to a different FFSeraph version");
    require(bool(data>>c.assets>>c.layout>>c.state>>c.savedAt>>c.seed>>c.frame>>c.map>>c.generation>>std::quoted(c.boundary)>>count),"Save file is incomplete");
    if(format==2) {
        std::uint64_t replayData=0;
        require(bool(data>>replayData),"Save replay data fingerprint is incomplete");
        c.replayData=replayData;
    }
    require(c.boundary.size()<=2048,"Save file has invalid metadata");
    c.journal=readInputs(data,count,maxTicks);
    require(!(data>>extra),"Unexpected data in save");return c;
}
void writeStoryCheckpoint(const std::filesystem::path& path,const StoryCheckpoint& c) {
    // Replay States are exact regression evidence of original play.
    require(std::none_of(c.journal.inputs.begin(),c.journal.inputs.end(),[](const StoryInput& a){return a.kind==StoryInput::Kind::assists||a.kind==StoryInput::Kind::boost;}),
        "Replay States record only original play; this session uses gameplay assists.");
    std::ostringstream data;data<<"FFSERAPH_CHECKPOINT "<<(c.replayData?2:1)<<' '<<std::quoted(c.runtime)<<'\n'<<c.assets<<' '<<c.layout<<' '<<c.state<<' '<<c.savedAt<<' '<<c.seed<<' '<<c.frame<<' '<<c.map<<' '<<c.generation<<' '<<std::quoted(c.boundary)<<' '<<c.journal.inputs.size();
    if(c.replayData)data<<' '<<*c.replayData;
    data<<'\n';
    writeInputs(data,c.journal);
    writeCheckedPayload(path,data.str());
}
StorySuspend readStorySuspend(const std::filesystem::path& path) {
    {std::ifstream file(path,std::ios::binary);char magic[4]{};file.read(magic,4);
        if(file.gcount()==4&&std::memcmp(magic,"FFSV",4)==0)return storySuspendFromNativeSave(readNativeSave(path));}
    std::istringstream data(readCheckedPayload(path));
    std::string magic,anchor,extra;unsigned version=0,count=0;
    StorySuspend s;
    require(bool(data>>magic>>version)&&magic=="FFSERAPH_SUSPEND"&&(version==1||version==2),"Unsupported suspend format");
    if(version==1)s.runtime="0.1.250";
    else require(bool(data>>std::quoted(s.runtime))&&storyCheckpointRuntimeSupported(s.runtime),"Unsupported suspend runtime");
    require(bool(data>>s.layout>>s.state>>s.frame>>s.map>>s.formation>>s.background>>count>>anchor)
        && anchor.size()%2==0,"Suspend metadata is incomplete");
    const auto digit=[](char c){
        if(c>='0'&&c<='9')return c-'0';
        require(c>='a'&&c<='f',"Suspend has an invalid native anchor");
        return c-'a'+10;
    };
    std::vector<std::uint8_t> bytes;
    bytes.reserve(anchor.size()/2);
    for(std::size_t i=0;i<anchor.size();i+=2)bytes.push_back(std::uint8_t(digit(anchor[i])*16+digit(anchor[i+1])));
    s.anchor=decodeNativeSave(bytes);
    s.journal=readInputs(data,count,s.maxInputs);
    require(!(data>>extra),"Unexpected data in suspend");
    validateSuspend(s);
    return s;
}
StorySuspend storySuspendFromNativeSave(NativeSaveState anchor) {
    require(anchor.suspend.has_value(),"This game file has no suspended session");
    std::istringstream data(*anchor.suspend);std::string magic,extra;unsigned version=0,count=0;
    StorySuspend s;
    require(bool(data>>magic>>version>>std::quoted(s.runtime))&&magic=="FFSERAPH_SESSION"&&version==1,"Unsupported native session continuation");
    require(bool(data>>s.layout>>s.state>>s.frame>>s.map>>s.formation>>s.background>>count),"Session metadata is incomplete");
    s.journal=readInputs(data,count,s.maxInputs);require(!(data>>extra),"Unexpected data in session");
    anchor.suspend.reset();s.anchor=std::move(anchor);validateSuspend(s);return s;
}
void writeNativeStorySuspend(const std::filesystem::path& path,const StorySuspend& s) {
    validateSuspend(s);std::ostringstream data;
    data<<"FFSERAPH_SESSION 1 "<<std::quoted(s.runtime)<<'\n'<<s.layout<<' '<<s.state<<' '<<s.frame<<' '<<s.map<<' '
        <<s.formation<<' '<<s.background<<' '<<s.journal.inputs.size()<<'\n';
    writeInputs(data,s.journal);auto file=s.anchor;file.suspend=data.str();writeNativeSave(path,file);
}
void writeStorySuspend(const std::filesystem::path& path,const StorySuspend& s) {
    validateSuspend(s);
    std::ostringstream data;
    data<<"FFSERAPH_SUSPEND 2 "<<std::quoted(s.runtime)<<'\n'<<s.layout<<' '<<s.state<<' '<<s.frame<<' '<<s.map<<' '
        <<s.formation<<' '<<s.background<<' '<<s.journal.inputs.size()<<'\n';
    const auto bytes=encodeNativeSave(s.anchor);
    decodeNativeSave(bytes);
    static constexpr char hex[]="0123456789abcdef";
    for(const auto b:bytes)data<<hex[b>>4]<<hex[b&15];
    data<<'\n';
    writeInputs(data,s.journal);
    writeCheckedPayload(path,data.str());
}
std::unique_ptr<FieldStoryRuntime> loadStorySuspendAnchor(const StorySuspend& s,const std::filesystem::path& root,
    const std::function<void(FieldStoryRuntime&)>& configure,const GameDataIdentity& gameData) {
    require(!s.anchor.game||nativeSaveSameGameData(s.anchor,gameData),"This session was made with another version of the game.");
    auto candidate=loadNativeSave(s.anchor,root,configure,gameData);
    const int patch=checkpointCompatibilityPatch(s.runtime);
    candidate->battlePersistent.legacyWeaponPriceFlags=patch<251;
    candidate->useLegacyActorLongWaits(patch<293);
    candidate->scene.view.useLegacyMapFlags(patch<mapFlagsAdoptedPatch);
    if(s.formation>=0){
        for(int tick=0;tick<180&&!candidate->canOpenFieldMenu();++tick)
            require(!candidate->tick().service,"The scenario map has a pending field request.");
        candidate->startDebugEncounter(s.formation,s.background);
    }
    return candidate;
}
StorySuspendReplay::StorySuspendReplay(StorySuspend s,const std::filesystem::path& root,const GameDataIdentity& data)
    :StorySuspendReplay(std::move(s),root,
        s.layout==storyWindows16Layout?configureStoryWindows16:configureStoryFixedWidth10,
        data,s.layout==storyWindows16Layout?storyWindows16Layout:storyFixedWidth10Layout){}
StorySuspendReplay::StorySuspendReplay(StorySuspend s,const std::filesystem::path& root,
    const std::function<void(FieldStoryRuntime&)>& configure,const GameDataIdentity& gameData,std::uint64_t layout):save_(std::move(s)) {
    validateSuspend(save_);
    require(save_.layout==layout,"Suspend needs compatible text layout.");
    candidate_=loadStorySuspendAnchor(save_,root,configure,gameData);
}
bool StorySuspendReplay::step(unsigned budget) {
    const auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(12);
    while(index_<save_.journal.inputs.size()&&budget--){
        const auto& input=save_.journal.inputs[index_];
        require(!applyStoryInput(*candidate_,input).service,"Suspend reached an unfinished field request.");
        if(++repetition_==input.repeat){++index_;repetition_=0;}
        if(std::chrono::steady_clock::now()>=until)break;
    }
    return index_==save_.journal.inputs.size();
}
std::unique_ptr<FieldStoryRuntime> StorySuspendReplay::take(bool verify) {
    require(candidate_&&index_==save_.journal.inputs.size(),"Suspend replay is incomplete.");
    if(verify)require(candidate_->frame==save_.frame&&candidate_->mapId==save_.map&&
        storyStateFingerprint(*candidate_)==save_.state,"Suspend could not reproduce its saved state.");
    if(candidate_->battlePersistent.legacyWeaponPriceFlags){
        if(candidate_->battlePersistent.legacyWeaponPriceFlagsEncountered){
            StoryInput old;old.kind=StoryInput::Kind::weaponFlagsProfile;old.amount=1;
            save_.journal.inputs.insert(save_.journal.inputs.begin(),old);
            StoryInput adopt;adopt.kind=StoryInput::Kind::weaponFlagsProfile;
            save_.journal.append(adopt);
        }
        candidate_->battlePersistent.legacyWeaponPriceFlags=false;
    }
    if(checkpointCompatibilityPatch(save_.runtime)<293) {
        if(candidate_->legacyActorLongWaitsEncountered()) {
            StoryInput old;old.kind=StoryInput::Kind::actorLongWaitProfile;old.amount=1;
            save_.journal.inputs.insert(save_.journal.inputs.begin(),old);
            StoryInput adopt;adopt.kind=StoryInput::Kind::actorLongWaitProfile;
            save_.journal.append(adopt);
        }
        candidate_->useLegacyActorLongWaits(false);
    }
    if(checkpointCompatibilityPatch(save_.runtime)<mapFlagsAdoptedPatch) {
        if(candidate_->scene.view.legacyMapFlagsEncountered) {
            StoryInput old;old.kind=StoryInput::Kind::mapFlagsProfile;old.amount=1;
            save_.journal.inputs.insert(save_.journal.inputs.begin(),old);
            StoryInput adopt;adopt.kind=StoryInput::Kind::mapFlagsProfile;
            save_.journal.append(adopt);
        }
        candidate_->scene.view.useLegacyMapFlags(false);
        save_.state=storyStateFingerprint(*candidate_);
    }
    save_.runtime=checkpointRuntime;
    return std::move(candidate_);
}
StoryReplay::StoryReplay(StoryCheckpoint c,std::uint64_t assets,std::uint64_t layout,const std::filesystem::path& root,
    const std::function<void(FieldStoryRuntime&)>& configure,std::optional<std::uint64_t> replayData)
    :checkpoint_(std::move(c)),selectedAssets_(assets),selectedReplayData_(replayData),root_(root),configure_(configure) {
    legacy_=checkpoint_.runtime=="0.1.97";versionUpgrade_=checkpoint_.runtime!=checkpointRuntime;
    if(versionUpgrade_&&checkpoint_.boundary.rfind(battleFormationInitLegacyPrefix,0)==0){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy formation hook has no failed tick");
        legacyInputBoundary_=true;
    }
    require(storyCheckpointRuntimeSupported(checkpoint_.runtime) && storyReplayAssetsMatch(checkpoint_,selectedAssets_,selectedReplayData_) && checkpoint_.layout==layout,"Save needs compatible game data and text layout");
    if(legacy_ && checkpoint_.boundary=="Live player input movement is not integrated") {
        require(!checkpoint_.journal.inputs.empty(),"Legacy input boundary has no input");
        const auto& last=checkpoint_.journal.inputs.back();
        require(last.kind==StoryInput::Kind::tick && last.repeat==1 && !last.confirm && (last.keys&0xf0000U) &&
            checkpoint_.map==1 && checkpoint_.generation==12 && (checkpoint_.frame==7866 || checkpoint_.frame==8226),"Legacy walking boundary cannot be upgraded");
        // Verify the exact old failed tick, including its event-loop mutations,
        // before rebuilding the prefix without that failed input.
        legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.98" && (checkpoint_.boundary=="StartSelectCommand requires StartBattleMenuSkill" ||
        checkpoint_.boundary=="Field reference target 15 requires an unimplemented service at event 262 block 34 offset 3920")) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Item boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.99" && checkpoint_.boundary=="Field reference target 18 requires an unimplemented service at event 262 block 68 offset 4469") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy encounter boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.100" && checkpoint_.boundary=="BattleScene retained Native battle action requires static enemy attack palette: formation 4 from Map 1") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy attack boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.101" && checkpoint_.boundary=="BattleScene retained ReflectionDamage requires DeadBtlCharacter: formation 4 from Map 1") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy death boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.102" && checkpoint_.boundary.rfind("BattleScene retained ChrActionExec action 24 step 0 requires its native handler: formation ",0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy disappearance boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.103" && checkpoint_.boundary.rfind("BattleScene retained SetAtkTargetBuf requires original enemy fallback selection: formation ",0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy target fallback boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.104" && checkpoint_.boundary.rfind("BattleScene retained ReflectionDamage requires AddStatus: formation ",0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy status boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.105" && checkpoint_.boundary=="BattleScene retained CheckBattleEnd retained before EndBattleMenu victory/defeat ownership: formation 4 from Map 1") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy victory boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.106" && checkpoint_.boundary=="BattleScene retained BattleScaduleWin phase 1 requires victory-pose and reward ownership: formation 4 from Map 1") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy reward boundary has no input");legacyInputBoundary_=true;
    }
    if(checkpoint_.runtime=="0.1.107" && checkpoint_.boundary=="BattleScene retained BattleScaduleWin phase 2 requires EXP/AP distribution and result ownership: formation 4 from Map 1") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy EXP boundary has no input");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (checkpoint_.boundary.rfind("BattleScene retained ChrActionExec action 4 step ",0)==0 ||
        checkpoint_.boundary.rfind("BattleScene retained ChrActionExec action 13 step 0 requires its native handler: formation ",0)==0 ||
        checkpoint_.boundary.rfind("BattleScene retained ChrActionExec action 27 step 0 requires its native handler: formation ",0)==0 ||
        (checkpoint_.boundary.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0 && checkpoint_.boundary.find(" opcode=21 ")!=std::string::npos))){
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy command/animation boundary has no failed tick");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (checkpoint_.boundary=="Battle item Equip header requires equipment-change ownership" || checkpoint_.boundary=="Remembered battle item requires equipment-change ownership")) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy equipment boundary has no failed input");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary=="Battle spell/category lists are not integrated") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy spell boundary has no failed input");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind("Field event reference requires owned actor/root state: target=",0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy event query has no failed input");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary=="Live walking poison damage is not integrated") {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Poison boundary has no failed input");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary==fieldStoryLoadLegacyBoundary) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy story change has no failed input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary==fieldDamageFloorLegacyBoundary) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy damage floor boundary has no failed input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.map==905 && checkpoint_.boundary==fieldWrapLegacyBoundary) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Northern Cave wrapping boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(fieldScreenFilterLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy screen filter boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(sentenceAsciiLegacyBoundary,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy non-ASCII sentence boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(battleSpellRandomFallbackLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy spell random target boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(fieldSharedMagicLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy shared magic query boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary==fieldRandomShakeLegacyBoundary) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy random shake boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(battleDefeatLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy battle defeat has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&battleFusionLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Fusion failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.map==900 && checkpoint_.boundary==fieldLayerLegacyBoundary) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Northern Cave stair boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(fieldActorParametersLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy actor parameters boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(battleBossDeathLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy boss death boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0 &&
        checkpoint_.boundary.find(battleScriptOtherValueLegacyReason)!=std::string::npos) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC value-bank boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptEffectRoleLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy battle effect role boundary has no failed input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && fieldLegacyUnsupportedOpcode(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy field command has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind("Unimplemented field opcode 90 at event ",0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy appearance boundary has no failed input");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(battleEnemyStatusLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy enemy start status boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind(battleAppearanceStatusLegacyPrefix,0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy battle start status boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (battleScriptMoveLegacyBoundary(checkpoint_.boundary)||battleScriptEnemyModelLegacyBoundary(checkpoint_.boundary)||
        battleScriptPositionLegacyBoundary(checkpoint_.boundary)||battleScriptJoinLegacyBoundary(checkpoint_.boundary)||
        battleScriptImpactLegacyBoundary(checkpoint_.boundary)||battleScriptDeathEndLegacyBoundary(checkpoint_.boundary))) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC presentation or damage boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (checkpoint_.boundary==fieldHeldKeyReferenceLegacyBoundary||checkpoint_.boundary.rfind(fieldEtcReferenceLegacyPrefix,0)==0)) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy field held-key reference has no failed tick");
        legacyInputBoundary_=true;
    }
    // 0.1.208 owns the lowered factors (timed statuses 7, 9 and 11); older stops there stay replayable.
    if(versionUpgrade_ && checkpoint_.boundary.rfind("BattleScene retained ReflectionDamage SetMagicStatus requires its native non-Float status owner: formation ",0)==0) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy timed status boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.find(": Battle effect requires additional layer ownership: 5/")!=std::string::npos) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy summon effect boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (battleScriptEventStartLegacyBoundary(checkpoint_.boundary)||battleScriptEventReviveLegacyBoundary(checkpoint_.boundary))) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC event-start boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptStatusBitsLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC status-bits boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptStatusConditionLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC status-condition boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptHitConditionLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC hit-condition boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (battleScriptBottomWaitLegacyBoundary(checkpoint_.boundary) ||
        battleScriptBottomMessageLegacyBoundary(checkpoint_.boundary))) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC bottom-message wait boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptClearCommandLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC clear-command boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptStartFlagsLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC start-flag boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleVictoryApLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy AP reward boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptActorVariableLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC actor variable boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptItemValueLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC item value boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptLearnedLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC learned condition has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptNormalMagicLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy scripted magic attack boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (battleScriptCastLegacyBoundary(checkpoint_.boundary)||battleScriptSceneCastLegacyBoundary(checkpoint_.boundary)||battleScriptSceneModifierLegacyBoundary(checkpoint_.boundary))) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy scripted cast payload boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    bool sharedScriptBoundary=false;
    for(int id:{47,49,50,51,52,53,54,55,56,57,58,59,60,61,62,71,72,83,84,85,86,87,91,97,98,99,100,105,106,108,109,110,111,112,113,114,116,117,121,122,125,127,128,129,131,133,134,135,136,137,138,139,140,141,142,143,144,145,146,148,149,150,151,152,153,165,168,169,171,172,175,176,177,178,180,181,183,184,185,186,188,192,193,194,195,196,197,198,200,203,213,220,221,222,223,224,229,231,233,385,412,413,414,415,416,417,418,419})sharedScriptBoundary|=checkpoint_.boundary.rfind(
        "BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained DamageActionExec requires PlayStanEfc: formation ",0)==0){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy stun effect boundary has no failed tick");legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&sharedScriptBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy scripted ability has no failed tick");legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&(battleScriptPlayerModelLegacyBoundary(checkpoint_.boundary)||
        checkpoint_.boundary.find("Party BSC attack requires its existing parent action")!=std::string::npos||
        checkpoint_.boundary.find("Party BSC action requires its existing parent action")!=std::string::npos||
        checkpoint_.boundary=="ReleaseEffectWork requires the object animation owner finalizer"||
        checkpoint_.boundary==battleEffectTeardownLegacyBoundary)) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy Asmodai boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && (battleScriptMusicLegacyBoundary(checkpoint_.boundary)||battleScriptMessageLegacyBoundary(checkpoint_.boundary))) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC message or sound boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && battleScriptStealLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy BSC steal parameter boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    battleScriptScalarCompatibility_=versionUpgrade_&&battleScriptScalarLegacyBoundary(checkpoint_.boundary);
    if(battleScriptScalarCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy BSC scalar failure has no failed tick");
    battleScriptFormulaCompatibility_=versionUpgrade_&&battleScriptFormulaLegacyBoundary(checkpoint_.boundary);
    if(battleScriptFormulaCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy BSC formula failure has no failed tick");
    battleScriptEscapeCompatibility_=versionUpgrade_&&battleScriptEscapeLegacyBoundary(checkpoint_.boundary);
    if(battleScriptEscapeCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy BSC escape failure has no failed tick");
    if(versionUpgrade_ && (checkpoint_.boundary=="Jump destination needs native moving/turning queue evaluation"||
        checkpoint_.boundary==fieldStationaryJumpLegacyBoundary||fieldPassiveHitLegacyBoundary(checkpoint_.boundary))) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy actor movement boundary has no failed input");legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0 &&
        checkpoint_.boundary.find("Native BSC_SetAction requires an implemented enemy command branch")!=std::string::npos){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy enemy request has no failed tick");legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&checkpoint_.boundary.find("pc=142862 opcode=104 ")!=std::string::npos){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Dragoon transfer has no failed tick");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary=="EndBattleMenu Memorandom memory source/model discrepancy"){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Memorandom failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&(checkpoint_.boundary.rfind("Unimplemented field opcode 48 at event ",0)==0||checkpoint_.boundary.rfind("Unimplemented field opcode 49 at event ",0)==0)){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy dialogue-control failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind("Unspecified field special-variable read at event ",0)==0){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy special-variable failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind("Unimplemented field opcode 43 at event ",0)==0){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy flash failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind(fieldYesNoLegacyPrefix,0)==0){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy yes/no failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&checkpoint_.boundary.rfind(fieldFillRectLegacyPrefix,0)==0){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy map rectangle failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&checkpoint_.boundary.rfind(fieldShopLegacyPrefix,0)==0){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy shop failure has no input");
        legacyInputBoundary_=true;
    }
    mapOverheadCompatibility_=versionUpgrade_&&checkpoint_.boundary==fieldMapFlagsLegacyBoundary;
    if(mapOverheadCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy map flag failure has no input");
    staticCursePaletteCompatibility_=versionUpgrade_&&checkpoint_.boundary.rfind(battleStaticEnemyStatusLegacyPrefix,0)==0;
    if(staticCursePaletteCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy enemy status palette has no failed tick");
    battleVariableTextCompatibility_=versionUpgrade_&&
        checkpoint_.boundary.rfind("BattleScene retained Text needs original regular-name provider: blv",0)==0;
    if(battleVariableTextCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy battle text failure has no input");
    if(versionUpgrade_&&checkpoint_.boundary==fieldAttachedEffectLegacyBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy attached effect failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&(checkpoint_.boundary==fieldBoundObjectImageLegacyBoundary||checkpoint_.boundary==fieldBoundObjectUpdateLegacyBoundary||
        checkpoint_.boundary==fieldNestedEffectLegacyBoundary||checkpoint_.boundary==fieldEffectPaletteLegacyBoundary)){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy bound-object effect failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&checkpoint_.boundary==fieldAttachedAnimationLegacyBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy attached animation failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&fieldTitleCardLegacyBoundary(checkpoint_.boundary)){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy title card failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&checkpoint_.boundary==fieldItemAppearanceLegacyBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy item appearance failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&(fieldScreenLogoLegacyBoundary(checkpoint_.boundary)||fieldScreenRectLegacyBoundary(checkpoint_.boundary)||
                        fieldCoordinateAnimationLegacyBoundary(checkpoint_.boundary))){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy screen effect failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&fieldActorFrequencyLegacyBoundary(checkpoint_.boundary)){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy actor frequency failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&fieldActorOpacityLegacyBoundary(checkpoint_.boundary)){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy actor opacity failure has no input");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&fieldActorRelativeLegacyBoundary(checkpoint_.boundary)){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy relative actor failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind("Timed oblique changes require frame and wait ownership at event ",0)==0){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy timed oblique failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.find("BattleMenuMain requires queued actor switching")!=std::string::npos){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy actor switch has no failed tick");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.find("Native BSC_SetAction default target selection is not integrated")!=std::string::npos){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy default target has no failed tick");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained Spell action target mode 6 requires its native owner: formation ",0)==0){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy spell target mode 6 has no failed tick");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind(battleSpellRandomAllyLegacyPrefix,0)==0){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy random ally spell has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&checkpoint_.boundary==fieldItemBagLegacyBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy item bag stop has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&(fieldActorRandomTurnLegacyBoundary(checkpoint_.boundary)||fieldActorSideTurnLegacyBoundary(checkpoint_.boundary))){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy random turn failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&fieldActorFlyLegacyBoundary(checkpoint_.boundary)){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy fly actor failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&fieldActorDiagonalLegacyBoundary(checkpoint_.boundary)){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy diagonal actor failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind("Unimplemented field opcode 2 at event ",0)==0){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy map-name failure has no input");legacyInputBoundary_=true;}
    if(versionUpgrade_ && (fieldTemporaryTextLegacyBoundary(checkpoint_.boundary)||fieldItemTextLegacyBoundary(checkpoint_.boundary))) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,
            "Legacy field text boundary has no failed tick");
        legacyInputBoundary_=true;
    }
    if(versionUpgrade_ && checkpoint_.boundary==fieldAutoLegacyBoundary) {
        require(!checkpoint_.journal.inputs.empty() && checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy automatic-actor failure has no input");
        legacyInputBoundary_=true;
    }
    bool newHPBoundary=false;
    for(int id:{7,12,13,19,25,26,27,31,32,33,46,67,68,69,70,101,102,103,104,107,157,226,227,228,230,
        118,119,120,123,124,126,130,132,234,235,236,237,238,239,240,241,243,244,245,246,247,248,249,250,256,257,258,259,260,261,262,263,264,265,266,267,
        323,332,333,362,363,370,388,394,421,452,484,508})newHPBoundary|=checkpoint_.boundary.rfind(
        "BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_ && newHPBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy spell family has no failed tick");legacyInputBoundary_=true;
    }
    bool newBlackFadeBoundary=false;
    for(int id:{23,40,41,42,272,273,274})newBlackFadeBoundary|=checkpoint_.boundary.rfind(
        "BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&newBlackFadeBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy black-fade spell has no failed tick");legacyInputBoundary_=true;
    }
    bool newStatusBoundary=false;
    for(int id:{4,8,15,18})newStatusBoundary|=checkpoint_.boundary.rfind(
        "BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&newStatusBoundary){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy status spell has no failed tick");legacyInputBoundary_=true;
    }
    if(versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained Spell 17 execution requires its native family owner: formation ",0)==0){
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy Regen spell has no failed tick");legacyInputBoundary_=true;
    }
    bool controlBoundary=false;
    for(int id:{36,38,334,400,426,485,492})controlBoundary|=checkpoint_.boundary.rfind("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&controlBoundary){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy control spell has no failed tick");legacyInputBoundary_=true;}
    bool sharedBoundary=false;
    for(int id:{43,45,252,317,320,324,325,328,329,399,402,405,409,420,430,439,440,443,445,456,459,469,470,487,489,490,502,503})sharedBoundary|=checkpoint_.boundary.rfind("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&sharedBoundary){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy shared spell has no failed tick");legacyInputBoundary_=true;}
    bool ailmentBoundary=false;
    for(int id:{5,20,28,44,48,95,96,115,147,225,232,350,374,429,474})ailmentBoundary|=checkpoint_.boundary.rfind("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&ailmentBoundary){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy ailment spell has no failed tick");legacyInputBoundary_=true;}
    weaponStatusCompatibility_=checkpoint_.runtime=="0.1.166"&&checkpoint_.boundary.rfind("BattleScene retained Spell ",0)==0&&
        checkpoint_.boundary.find(" execution requires its native family owner: formation ")!=std::string::npos;
    if(weaponStatusCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy weapon status spell has no failed tick");
    consumableCompatibility_=versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained Item-borne magic requires its native consumption owner: formation ",0)==0;
    for(int id:{420,421,422,423,424,425,426,427,428,429,430,431,432,433,434,504})consumableCompatibility_|=versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(consumableCompatibility_)require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy consumable has no failed tick");
    bool revivalBoundary=false;
    for(int id:{9,24})revivalBoundary|=checkpoint_.boundary.rfind("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&revivalBoundary){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy revival spell has no failed tick");legacyInputBoundary_=true;}
    if(versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained ReflectionDamage requires SetEnemyTransformStatus: formation ",0)==0){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy enemy form has no failed tick");legacyInputBoundary_=true;}
    bool shapeBoundary=false;
    for(int id:{6,11,14,16,21,22,30,34,35,37,39,155,156,160,163,170,173,174,187,189,199,166,167,179,182,190,191,201,202,158,159,161,164,162,359,365,393})shapeBoundary|=checkpoint_.boundary.rfind("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&shapeBoundary){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy shape spell has no failed tick");legacyInputBoundary_=true;}
    bool incapacitationBoundary=false;
    for(int id:{10,29,343,356,373})incapacitationBoundary|=checkpoint_.boundary.rfind("BattleScene retained Spell "+std::to_string(id)+" execution requires its native family owner: formation ",0)==0;
    if(versionUpgrade_&&incapacitationBoundary){require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy incapacitation spell has no failed tick");legacyInputBoundary_=true;}
    autoTargetCompatibility_=versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained Native SetAtkTargetBuf mode 0 is not integrated: formation ",0)==0;
    autoCommandCompatibility_=versionUpgrade_&&(checkpoint_.boundary.find("before CheckPlayerAutoCommand confused/berserk ownership")!=std::string::npos||checkpoint_.boundary.find("before CheckEnemyAutoAction confused/berserk ownership")!=std::string::npos);
    if(autoTargetCompatibility_||autoCommandCompatibility_)require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy automatic-command stop has no failed tick");
    sleepIntervalCompatibility_=versionUpgrade_&&checkpoint_.boundary.rfind("BattleScene retained before CheckChrStatusInterval ailment work: formation ",0)==0;
    if(sleepIntervalCompatibility_)require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy incapacitation interval has no failed tick");
    basicStatusCompatibility_=versionUpgrade_&&(checkpoint_.boundary.rfind("BattleScene retained AddStatus requires the original non-poison status owner: formation ",0)==0||checkpoint_.boundary.rfind("BattleScene retained ClsStatus requires its native non-poison owner: formation ",0)==0);
    if(basicStatusCompatibility_)require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy ailment status stop has no failed tick");
    if(versionUpgrade_&&battleItemResultLegacyBoundary(checkpoint_.boundary)) {
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy item result has no failed tick");legacyInputBoundary_=true;
    }
    systemMessageCompatibility_=checkpoint_.runtime=="0.1.161"&&checkpoint_.boundary==fieldSystemMessageLegacyBoundary;
    if(systemMessageCompatibility_)
        require(!checkpoint_.journal.inputs.empty()&&checkpoint_.journal.inputs.back().kind==StoryInput::Kind::tick,"Legacy message stop has no failed tick");
    const int version=checkpointCompatibilityPatch(checkpoint_.runtime);
    legacyFrequencyJournal_=version<155;
    legacyRelativeJournal_=version<161;
    legacyTeleportJournal_=version<190;
    // Destination anchors: 0.1.217 and 0.1.220 onward. Other older journals replay their history
    // with the drawn-position anchors, then adopt at the save point (docs/BATTLE_RENDER.md).
    legacyAnchorJournal_=version<220&&version!=217;
    legacyChapterGateJournal_=version<225;
    legacyWeaponFlagsJournal_=version<251;
    legacyActorLongWaitJournal_=version<293;
    legacyMapFlagsJournal_=version<mapFlagsAdoptedPatch;
    candidate_=std::make_unique<FieldStoryRuntime>(root,checkpoint_.seed);
    candidate_->useLegacyActorFrequencyWaits(legacyFrequencyJournal_);
    candidate_->useLegacyActorRelativeWaits(legacyRelativeJournal_);
    candidate_->useLegacyActorLongWaits(legacyActorLongWaitJournal_);
    candidate_->scene.view.useLegacyMapFlags(legacyMapFlagsJournal_);
    candidate_->useLegacyFieldTeleport(legacyTeleportJournal_);
    candidate_->useLegacyEffectAnchors(legacyAnchorJournal_);
    candidate_->useLegacyChapterGate(legacyChapterGateJournal_);
    candidate_->battlePersistent.legacyWeaponPriceFlags=legacyWeaponFlagsJournal_;
    configure(*candidate_);
}
bool StoryReplay::step(unsigned budget) {
    if(ready_)return true;const auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(8);
    while(index_<checkpoint_.journal.inputs.size() && budget--) {
        const auto& a=checkpoint_.journal.inputs[index_];require(boundary_.empty(),"Save continues past an unfinished gameplay step");
        const bool finalLegacyInput=(legacyInputBoundary_||basicStatusCompatibility_||sleepIntervalCompatibility_||consumableCompatibility_||autoTargetCompatibility_||autoCommandCompatibility_||systemMessageCompatibility_||weaponStatusCompatibility_||mapOverheadCompatibility_||battleVariableTextCompatibility_||staticCursePaletteCompatibility_||battleScriptScalarCompatibility_||battleScriptFormulaCompatibility_||battleScriptEscapeCompatibility_) && index_+1==checkpoint_.journal.inputs.size() && repetition_+1==a.repeat;
        candidate_->legacyWalkingValidation_=legacy_ && finalLegacyInput;
        candidate_->legacyBoundaryValidation_=finalLegacyInput?checkpoint_.boundary:std::string{};
        candidate_->battleEffects.retainLegacyLayerBoundary=finalLegacyInput&&checkpoint_.boundary.find(": Battle effect requires additional layer ownership: 5/")!=std::string::npos;
        try{const auto result=applyStoryInput(*candidate_,a);if(result.service)throw std::runtime_error("Save reached an unhandled field service");}
        catch(const Unsupported& e){boundary_=e.what();}
        if(a.kind==StoryInput::Kind::tick)++completed_;
        if(++repetition_==a.repeat){++index_;repetition_=0;}
        if(std::chrono::steady_clock::now()>=until)break;
    }
    if(index_!=checkpoint_.journal.inputs.size())return false;
    require(candidate_->frame==checkpoint_.frame && candidate_->mapId==checkpoint_.map && candidate_->mapGeneration==checkpoint_.generation,"Save could not reproduce its location");
    if(!rebuildingPrefix_)
        require(boundary_==checkpoint_.boundary && stateFingerprint(*candidate_,legacy_)==checkpoint_.state,"Save could not reproduce its checkpoint");
    else require(boundary_.empty(),"Verified legacy prefix reached an unfinished step");
    if(legacyMapFlagsJournal_&&boundary_==fieldMissingPositionActorBoundary&&candidate_->loop&&candidate_->banks.map&&
       candidate_->map.scriptCameraClampChanged&&!candidate_->map.optionDc31&&candidate_->banks.map->flags[0]) {
        // A camera write used to enter the common vehicle-position script on an ordinary map.
        const auto& trace=candidate_->loop->trace();
        legacyInputBoundary_|=!trace.empty()&&trace.back().event==269&&trace.back().block==11;
    }
    if(systemMessageCompatibility_) {
        legacyInputBoundary_=candidate_->legacySystemMessageBoundaryEncountered_;
        systemMessageCompatibility_=false;
    }
    if(versionUpgrade_&&checkpoint_.boundary=="Jump continuation needs the next command's original action kind"&&candidate_->legacyActorFrequencyBoundaryEncountered())legacyInputBoundary_=true;
    if(consumableCompatibility_){legacyInputBoundary_=battleConsumableLegacyOwned(candidate_->battle,candidate_->battlePersistent);consumableCompatibility_=false;}
    if(basicStatusCompatibility_){
        const bool clearing=checkpoint_.boundary.rfind("BattleScene retained ClsStatus ",0)==0;
        legacyInputBoundary_=basicAilmentLegacyStepOwned(candidate_->battle,clearing)||incapacitationLegacyStepOwned(candidate_->battle,clearing)||(clearing&&cureAilmentLegacyStepOwned(candidate_->battle))||shapeStatusLegacyStepOwned(candidate_->battle,clearing)||autoStatusLegacyStepOwned(candidate_->battle,clearing)||(!clearing&&petrificationLegacyStepOwned(candidate_->battle,false));basicStatusCompatibility_=false;
    }
    if(autoTargetCompatibility_){const auto slot=battleActorSlot(candidate_->battle.view().u64(0x6d70));
        if(slot&&*slot>=0&&*slot<13){const auto a=candidate_->battle.actor(unsigned(*slot));const int depth=a.i32(0x608),pass=a.i32(0x41c);
            if(depth>=0&&depth<25&&pass>=0&&pass<2){const auto off=0x508+32*unsigned(depth);legacyInputBoundary_=a.i32(off)==1&&a.i32(off+8)<=1&&a.u32(0x434+4*unsigned(pass))==0;}}
        autoTargetCompatibility_=false;
    }
    if(autoCommandCompatibility_){const auto& work=candidate_->battleSchedulerMain;const unsigned k=work.stage==23?work.nextActor:work.queuedActor;
        legacyInputBoundary_=(work.stage==23||work.stage==17)&&k<13&&(candidate_->battle.actor(k).u32(0xb4)&0x600U);autoCommandCompatibility_=false;}
    if(sleepIntervalCompatibility_){legacyInputBoundary_=incapacitationLegacyIntervalOwned(candidate_->battle)||petrificationLegacyStepOwned(candidate_->battle,true);sleepIntervalCompatibility_=false;}
    if(weaponStatusCompatibility_) {
        const auto slot=battleActorSlot(candidate_->battle.view().u64(0x6d70));
        if(slot&&*slot>=0&&*slot<13) {
            const auto magic=candidate_->battlePersistent.magic.find(candidate_->battle.actor(unsigned(*slot)).i32(0x46c));
            legacyInputBoundary_|=magic!=candidate_->battlePersistent.magic.end()&&battleWeaponStatusMagicFamily(magic->second.view());
        }
        weaponStatusCompatibility_=false;
    }
    if(mapOverheadCompatibility_) {
        legacyInputBoundary_|=candidate_->scene.view.legacyOverheadBoundaryEncountered;
        mapOverheadCompatibility_=false;
    }
    if(staticCursePaletteCompatibility_) {
        legacyInputBoundary_|=candidate_->legacyStaticCursePaletteEncountered_;
        staticCursePaletteCompatibility_=false;
    }
    if(battleScriptScalarCompatibility_){
        const auto& trace=candidate_->battleScriptRuntime.trace;
        if(!trace.empty()){
            const auto slot=unsigned(trace.back().selected);
            legacyInputBoundary_|=slot<13&&candidate_->battle.actor(slot).u8(0);
        }
        battleScriptScalarCompatibility_=false;
    }
    if(battleScriptFormulaCompatibility_){
        const auto& trace=candidate_->battleScriptRuntime.trace;
        const auto& bytes=candidate_->battleScene.script.bytes;
        if(!trace.empty()&&trace.back().opcode==0x6e&&trace.back().pc+1<bytes.data.size())
            legacyInputBoundary_|=bytes.u8(trace.back().pc+1)==4;
        battleScriptFormulaCompatibility_=false;
    }
    if(battleScriptEscapeCompatibility_){
        legacyInputBoundary_|=battleScriptEscapeFrame(candidate_->battle,candidate_->battleScene.script);
        battleScriptEscapeCompatibility_=false;
    }
    if(battleVariableTextCompatibility_) {
        legacyInputBoundary_|=candidate_->legacyBattleVariableTextEncountered_;
        battleVariableTextCompatibility_=false;
    }
    if(legacyInputBoundary_) {
        // The complete archived fingerprint matched. Resume from its independently
        // replayed successful prefix, never from a partially executed old tick.
        if(--checkpoint_.journal.inputs.back().repeat==0)checkpoint_.journal.inputs.pop_back();--checkpoint_.journal.ticks;
        legacyInputBoundary_=false;rebuildingPrefix_=true;boundary_.clear();index_=0;repetition_=completed_=0;
        candidate_=std::make_unique<FieldStoryRuntime>(root_,checkpoint_.seed);
        candidate_->useLegacyActorFrequencyWaits(legacyFrequencyJournal_);
        candidate_->useLegacyActorRelativeWaits(legacyRelativeJournal_);
        candidate_->useLegacyActorLongWaits(legacyActorLongWaitJournal_);
        candidate_->scene.view.useLegacyMapFlags(legacyMapFlagsJournal_);
        candidate_->useLegacyFieldTeleport(legacyTeleportJournal_);
        candidate_->useLegacyEffectAnchors(legacyAnchorJournal_);
        candidate_->useLegacyChapterGate(legacyChapterGateJournal_);
        candidate_->battlePersistent.legacyWeaponPriceFlags=legacyWeaponFlagsJournal_;
        configure_(*candidate_);return false;
    }
    // Record a profile epoch only when the old successful prefix used this seam.
    // The prefix marker precedes all game inputs, so terminal journals still end
    // with their actual failed tick and remain upgradeable by future owners.
    if(legacyFrequencyJournal_&&candidate_->legacyActorFrequencyWaitsEncountered()){
        StoryInput old;old.kind=StoryInput::Kind::actorFrequencyWaitProfile;old.amount=1;
        checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
    }
    if(boundary_.empty()&&candidate_->legacyActorFrequencyWaits()){
        if(candidate_->legacyActorFrequencyWaitsEncountered()){
            StoryInput adopt;adopt.kind=StoryInput::Kind::actorFrequencyWaitProfile;
            checkpoint_.journal.append(adopt);applyStoryInput(*candidate_,adopt);
        }else candidate_->useLegacyActorFrequencyWaits(false);
    }
    if(legacyRelativeJournal_&&candidate_->legacyActorRelativeWaitsEncountered()){
        StoryInput old;old.kind=StoryInput::Kind::actorRelativeWaitProfile;old.amount=1;
        checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
    }
    if(boundary_.empty()&&candidate_->legacyActorRelativeWaits()){
        if(candidate_->legacyActorRelativeWaitsEncountered()){
            StoryInput adopt;adopt.kind=StoryInput::Kind::actorRelativeWaitProfile;
            checkpoint_.journal.append(adopt);applyStoryInput(*candidate_,adopt);
        }else candidate_->useLegacyActorRelativeWaits(false);
    }
    if(legacyTeleportJournal_&&candidate_->legacyFieldTeleportEncountered()){
        StoryInput old;old.kind=StoryInput::Kind::fieldTeleportProfile;old.amount=1;
        checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
    }
    if(boundary_.empty()&&candidate_->legacyFieldTeleport()){
        if(candidate_->legacyFieldTeleportEncountered()){
            StoryInput adopt;adopt.kind=StoryInput::Kind::fieldTeleportProfile;
            checkpoint_.journal.append(adopt);applyStoryInput(*candidate_,adopt);
        }else candidate_->useLegacyFieldTeleport(false);
    }
    // A journal with drawn-position history marks it at its start and adopts the destination
    // anchors at the save point, when the two ever differed during its replay.
    if(legacyAnchorJournal_&&candidate_->legacyEffectAnchorsEncountered()){
        StoryInput old;old.kind=StoryInput::Kind::battleEffectAnchorProfile;old.amount=1;
        checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
    }
    if(boundary_.empty()&&candidate_->legacyEffectAnchors()){
        if(candidate_->legacyEffectAnchorsEncountered()){
            StoryInput adopt;adopt.kind=StoryInput::Kind::battleEffectAnchorProfile;
            checkpoint_.journal.append(adopt);applyStoryInput(*candidate_,adopt);
        }else candidate_->useLegacyEffectAnchors(false);
    }
    if(legacyChapterGateJournal_&&candidate_->legacyChapterGateEncountered()){
        StoryInput old;old.kind=StoryInput::Kind::chapterGateProfile;old.amount=1;
        checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
    }
    if(boundary_.empty()&&candidate_->legacyChapterGate()){
        if(candidate_->legacyChapterGateEncountered()){
            StoryInput adopt;adopt.kind=StoryInput::Kind::chapterGateProfile;
            checkpoint_.journal.append(adopt);applyStoryInput(*candidate_,adopt);
        }else candidate_->useLegacyChapterGate(false);
    }
    if(legacyWeaponFlagsJournal_&&candidate_->battlePersistent.legacyWeaponPriceFlagsEncountered){
        StoryInput old;old.kind=StoryInput::Kind::weaponFlagsProfile;old.amount=1;
        checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
    }
    if(boundary_.empty()&&candidate_->battlePersistent.legacyWeaponPriceFlags){
        if(candidate_->battlePersistent.legacyWeaponPriceFlagsEncountered){
            StoryInput adopt;adopt.kind=StoryInput::Kind::weaponFlagsProfile;
            checkpoint_.journal.append(adopt);applyStoryInput(*candidate_,adopt);
        }else candidate_->battlePersistent.legacyWeaponPriceFlags=false;
    }
    if(legacyActorLongWaitJournal_) {
        if(candidate_->legacyActorLongWaitsEncountered()) {
            StoryInput old;old.kind=StoryInput::Kind::actorLongWaitProfile;old.amount=1;
            checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
            if(boundary_.empty()) {
                StoryInput adopt;adopt.kind=StoryInput::Kind::actorLongWaitProfile;
                checkpoint_.journal.append(adopt);
            }
        }
        if(boundary_.empty())candidate_->useLegacyActorLongWaits(false);
    }
    if(legacyMapFlagsJournal_) {
        if(candidate_->scene.view.legacyMapFlagsEncountered) {
            StoryInput old;old.kind=StoryInput::Kind::mapFlagsProfile;old.amount=1;
            checkpoint_.journal.inputs.insert(checkpoint_.journal.inputs.begin(),old);
            if(boundary_.empty()) {
                StoryInput adopt;adopt.kind=StoryInput::Kind::mapFlagsProfile;
                checkpoint_.journal.append(adopt);
            }
        }
        if(boundary_.empty())candidate_->scene.view.useLegacyMapFlags(false);
    }
    if(versionUpgrade_){checkpoint_.runtime=checkpointRuntime;checkpoint_.boundary=boundary_;checkpoint_.state=storyStateFingerprint(*candidate_);}
    checkpoint_.assets=selectedAssets_;
    if(selectedReplayData_)checkpoint_.replayData=selectedReplayData_;
    ready_=true;return true;
}
std::unique_ptr<FieldStoryRuntime> StoryReplay::take(){require(ready_,"Save is still loading");return std::move(candidate_);}
}
