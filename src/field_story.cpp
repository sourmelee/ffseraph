#include "battle_ailments.h"
#include "battle_shapes.h"
#include "battle_auto_command.h"
#include "battle_petrification.h"
#include "battle_enemy_transform.h"
#include "battle_utility.h"
#include "battle_incapacitation.h"
#include "battle_revival.h"
#include "battle_spells.h"
#include "battle_magic_visual.h"
#include "field_poison.h"
#include "field_magic.h"
#include "field_map_name.h"
#include "field_dialog_control.h"
#include "field_auto.h"
#include "field_actor_appearance.h"
#include "battle_victory.h"
#include "battle_item_result.h"
#include "battle_poison.h"
#include "battle_magic_factors.h"
#include "battle_attack_factor.h"
#include "battle_regen.h"
#include "battle_target_order.h"
#include "battle_disappearance.h"
#include "field_story.h"
#include "debug_profile.h"
#include "battle_script_visual.h"
#include "battle_script_revival.h"
#include "battle_script_physical.h"
#include "battle_tables.h"
#include "battle_actors.h"
#include "battle_initiative.h"
#include "battle_field_param.h"
#include "battle_damage.h"
#include "battle_damage_apply.h"
#include "battle_death.h"
#include "battle_counter.h"
#include "battle_menu.h"
#include "battle_equipment.h"
#include "field_equipment.h"
#include "field_job.h"
#include "battle_command_commit.h"
#include "battle_commands.h"
#include "battle_physical.h"
#include "field_story_render.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace seraph {
namespace {
// Runs `check` when the menu step that follows is over (every return path).
struct MenuMoveSound {
    bool armed;std::function<void()> check;
    ~MenuMoveSound(){if(armed)try{check();}catch(...){}}
};
}
bool* FieldStoryRuntime::retainStaticCursePalette() {
    return legacyBoundaryValidation_.rfind(battleStaticEnemyStatusLegacyPrefix,0)==0?
        &legacyStaticCursePaletteEncountered_:nullptr;
}
void FieldStoryRuntime::useLegacyActorFrequencyWaits(bool value){actorCommands_->retainLegacyFrequencyWaits=value;}
bool FieldStoryRuntime::legacyActorFrequencyWaits() const {return actorCommands_->retainLegacyFrequencyWaits;}
bool FieldStoryRuntime::legacyActorFrequencyWaitsEncountered() const {return actorCommands_->legacyFrequencyWaitsEncountered;}
void FieldStoryRuntime::useLegacyActorRelativeWaits(bool value){actorCommands_->retainLegacyRelativeWaits=value;}
bool FieldStoryRuntime::legacyActorRelativeWaits() const {return actorCommands_->retainLegacyRelativeWaits;}
void FieldStoryRuntime::useLegacyActorLongWaits(bool value){actorCommands_->retainLegacyLongWaits=value;}
bool FieldStoryRuntime::legacyActorLongWaitsEncountered() const {return actorCommands_->legacyLongWaitsEncountered;}
bool FieldStoryRuntime::legacyActorRelativeWaitsEncountered() const {return actorCommands_->legacyRelativeWaitsEncountered;}
bool FieldStoryRuntime::legacyActorFrequencyBoundaryEncountered() const {return actorCommands_->legacyFrequencyBoundaryEncountered;}
void FieldStoryRuntime::setFieldTextLayout(SentenceMeasure measure) {
    fieldStringWidth=std::move(measure);
    scene.choiceMeasure=[this](const std::string& text){return fieldStringWidth(text);};
    scene.sentenceLayout=[this](int id,int width) {
        if(id<0||std::size_t(id)>=storyMessages_.records.size())throw Unsupported("Story message outside loaded table");
        return sentenceLines(parseStoryText(storyMessages_.records[std::size_t(id)].text,names),width,fieldStringWidth,retainAsciiSentences());
    };
    scene.messageLayout=[this](int bank,int id,int width){return layoutFieldMessage(bank,id,width);};
}
bool FieldStoryRuntime::retainAsciiSentences() const {return legacyBoundaryValidation_.rfind(sentenceAsciiLegacyBoundary,0)==0;}
std::string FieldStoryRuntime::parseStoryText(const std::string& text,const FieldNames& owner) {
    if(fieldTemporaryTextLegacyBoundary(legacyBoundaryValidation_))return fieldNameText(text,owner);
    const FieldTemporaryText temporary=[this](int index){return banks.variable(2,index);};
    if(fieldItemTextLegacyBoundary(legacyBoundaryValidation_))return fieldNameText(text,owner,temporary);
    return fieldNameText(text,owner,temporary,[this](int index){return fieldItemName(index);});
}
FieldMessageContent FieldStoryRuntime::layoutFieldMessage(int bank,int id,int width) {
    if(bank==0) {
        if(id<0||std::size_t(id)>=storyMessages_.records.size())throw Unsupported(fieldSystemMessageLegacyBoundary);
        const auto& record=storyMessages_.records[std::size_t(id)];
        return {sentenceLines(parseStoryText(record.text,names),width,fieldStringWidth,retainAsciiSentences()),parseStoryText(record.speaker,names)};
    }
    if(legacyBoundaryValidation_==fieldSystemMessageLegacyBoundary) {
        legacySystemMessageBoundaryEncountered_=true;
        throw Unsupported(fieldSystemMessageLegacyBoundary);
    }
    const auto& text=fieldSystemMessage(id);
    const FieldSystemTextReferences refs{
        [this](int index){return banks.variable(2,index);},
        [this](int index){return fieldItemName(index);}
    };
    return {sentenceLines(fieldSystemText(text,names,refs),width,fieldStringWidth,retainAsciiSentences()),{}};
}
void FieldStoryRuntime::loadFieldTextTables() {
    if(!banks.language)throw Unsupported("Field system message needs the persistent language selector");
    if(systemTextLanguage_!=*banks.language) {
        const auto data=Bytes::shared(root_/"system_message.msd");
        fieldSystemMessages_=battleSystemMessages(*data,*banks.language);
        fieldItemText_=battleLocalizedSection(*data,0x1c,2,*banks.language);
        systemTextLanguage_=*banks.language;
    }
}
std::string FieldStoryRuntime::fieldItemName(int index) {
    loadFieldTextTables();
    if(index<0||std::size_t(index)>=fieldItemText_.size())throw Unsupported("Field item text ID outside the localized table");
    return fieldItemText_[std::size_t(index)].front();
}
const std::string& FieldStoryRuntime::fieldSystemMessage(int id) {
    loadFieldTextTables();
    if(id<0||std::size_t(id)>=fieldSystemMessages_.size())throw Unsupported("Field system message ID outside the localized table");
    return fieldSystemMessages_[std::size_t(id)];
}
std::string FieldStoryRuntime::fieldCurrencyText() const {
    if(!banks.language)throw Unsupported("Field currency needs its persistent language selector");
    return battleSystemMessages(*Bytes::shared(root_/"system_message.msd"),*banks.language).at(0xcb);
}
const std::vector<std::string>& FieldStoryRuntime::battleMessages() const {
    if(!banks.language)throw Unsupported("System messages need the persistent language selector");
    if(battleMessagesLanguage_!=*banks.language) {
        battleMessages_=battleSystemMessages(*Bytes::shared(root_/"system_message.msd"),*banks.language);
        battleMessagesLanguage_=*banks.language;
    }
    return battleMessages_;
}
std::string FieldStoryRuntime::battleMessageText(int id) {
    return parseBattleMessage(battleMessages().at(std::size_t(id)));
}
std::string FieldStoryRuntime::battleScriptMessageText(int id) {
    if(id<0||std::size_t(id)>=battleScriptMessages_.size())throw Unsupported("BSC message ID outside the localized table");
    const BattleResultTextReferences result{
        [this](int key){return battleScriptOtherValue(battle,battlePartySlotCount,scene.money?&*scene.money:nullptr,key);},
        [this](int item){
            if(item<0||std::size_t(item)>=battleControls.items.size())
                throw Unsupported("BSC result item ID outside the localized table");
            return battleControls.items[std::size_t(item)][0];
        }
    };
    return parseBattleMessage(battleScriptMessages_[std::size_t(id)],result);
}
std::string FieldStoryRuntime::parseBattleMessage(const std::string& text,const BattleResultTextReferences& result) {
    return fieldBattleText(text,names,[this](int variable) {
        const auto value=battleScriptVariable(battle,variable);
        if(!legacyBoundaryValidation_.empty()) {
            const auto reason="Text needs original regular-name provider: blv"+std::to_string(variable);
            if(legacyBoundaryValidation_.rfind("BattleScene retained "+reason+": formation ",0)==0) {
                legacyBattleVariableTextEncountered_=true;
                throw Unsupported(reason);
            }
        }
        return value;
    },result);
}
std::array<std::string,3> FieldStoryRuntime::battleResultMemberText(unsigned slot) const {
    const auto a=battle.actor(slot);const auto h=a.u64(8);
    if(!h || !battlePersistent.members.count(int(h-1)))throw Unsupported("Victory result drawing requires its persistent member");
    const auto m=battlePersistent.members.at(int(h-1)).view();std::string name;
    for(unsigned i=0;i<48 && m.u8(i);++i)name.push_back(char(m.u8(i)));
    const int level=m.i8(0x114);std::string nextExp=level>=98?battleSystemMessage(0x77):
        std::to_string(fieldCalculate(memberTables.initial.levels.at(std::size_t(std::clamp(level+1,0,98))).experience,2,m.i32(0x38)));
    std::string nextAp="----";const unsigned job=m.u8(0x34);const int jl=m.i8(0xc4+job);
    if(job>=memberTables.jobs.size())throw Unsupported("Victory result drawing requires its job record");
    if((memberTables.jobs[job].flags&1U) && jl<20 && jl<m.i8(0xd8+job)) {
        if(jl<0)throw Unsupported("Victory result negative job-level alias requires native ownership");
        nextAp=std::to_string(memberTables.jobs[job].learn[unsigned(jl)].threshold-m.i16(0xec+2*job));
    }
    return {name,nextExp,nextAp};
}
namespace {
bool modelPayload(const BattlePlayerModel& m){return m.singleImage?!m.textures.empty():bool(m.data);}
using A=FieldActor;
ScenarioStart start(const std::filesystem::path& root) {return scenarioStarts(*Bytes::shared(root/"boot_data.dat")).at(0);}
void bindAnimation(FieldAnimationBinding& b,std::shared_ptr<const BattleAnimation> data,std::vector<int> textures,int sequence,unsigned rate=16) {
    // SetAnimeID stores the requested ID even when the parent has no such
    // sequence. MtxAnmData::Draw then draws nothing; retained hidden map actors
    // can carry precisely this state across an ordinary battle return.
    b.release();b.data=std::move(data);b.textures=std::move(textures);b.clock.select(sequence,rate);
}
std::array<int,4> animeRect(const BattleAnimation& data) {
    // GetAnimeRect scans every key/part; flips and rotations do not alter its box.
    int x=INT32_MAX,y=INT32_MAX,right=INT32_MIN,bottom=INT32_MIN;
    for(const auto& k:data.sequences.at(0).keys) for(const auto& p:k.parts) {
        if(p.sprite<0 || std::size_t(p.sprite)>=data.frames.size()) continue;
        const auto& f=data.frames[std::size_t(p.sprite)];if(f.texture>data.imageReferences.size()) continue;
        x=std::min(x,p.x);y=std::min(y,p.y);right=std::max(right,p.x+int(f.width));bottom=std::max(bottom,p.y+int(f.height));
    }
    if(x==INT32_MAX) throw Unsupported("Far animation has no rectangle");
    return {x,y,right-x,bottom-y};
}
}
FieldStoryRuntime::FieldStoryRuntime(const std::filesystem::path& root,std::uint32_t seed)
    :banks(scenarioFieldBanks(start(root),0)),scene(Bytes::load(root/"field_constant.dat")),
     resources([root](const std::string& prefix,int id,int palette){return loadFieldImage(root,prefix,id,palette,prefix=="fldchr");}),
     effectPlayer(root,1),root_(root),constants_(Bytes::load(root/"field_constant.dat")),
     characterData_(Bytes::load(root/"field_anm.dat")),resourceData_(Bytes::load(root/"feanm.dat")),
     starting_(startingData(Bytes::load(root/"chara_set.dat"))),party_(scenarioInitialParty(start(root),starting_.characters.size())),
     index_(mapPackIndex(Bytes::load(root/"mpkh0.dat"))),random_(seed) {
    const auto bootData=Bytes::shared(root/"boot_data.dat");const auto& boot=*bootData;
    resources.loadSystemNumberImage();
    loadBattleTables(battlePersistent,boot);
    battleFusions=decodeBattleFusions(boot);
    const auto begin=boot.le32(0x38),end=boot.le32(0x3c);
    if(end<begin) throw std::runtime_error("Invalid animation-type section");boot.require(begin,end-begin);
    types_={{boot.data.begin()+begin,boot.data.begin()+end}};
    banks.language=1;banks.story=0;scene.effects=effectPlayer.runtime;effectPlayer.palettes=&resources.palette.controllers;scene.actorPalette=&resources.palette;
    banks.inventory=std::make_shared<FieldItemInventory>(newGameFieldItems(start(root),boot));
    scene.money=FieldMoney{{},banks.inventory->activeBag};
    battlePersistent.bagSide=banks.inventory->activeBag;
    scene.addItem=[this](int item,int amount) {
        if(!banks.inventory)throw Unsupported("Field AddItem needs the persistent bag");
        addEquipmentInventoryItem(*banks.inventory,battlePersistent,item,amount);
    };
    scene.equipItem=[this](bool force,int slot,int member,int id) {
        // Event op 0x09 (libjniproxy.so_new.c MoveScript case 9; FFOracle events.md "Equipping").
        if(member<0 || member>=24) return; // The original only prints.
        const auto found=battlePersistent.members.find(member);
        if(!banks.inventory || found==battlePersistent.members.end()) throw Unsupported("EquipItem requires the member and bag owners");
        if(slot<0 || slot>=5 || id<0 || id>=640) throw Unsupported("EquipItem slot or item outside the original tables");
        auto& image=found->second;auto m=image.view();auto& bag=*banks.inventory;
        const auto unequip=[&](int part){return removeFieldEquipment(bag,battlePersistent,image,part).changed;};
        const auto twoHanded=[&](int item) {
            if(item==0 && !battlePersistent.items.count(0)) return false;
            if(item<0 || item>=640 || !battlePersistent.items.count(item)) throw Unsupported("EquipItem hand item lacks its original record");
            return (battlePersistent.items.at(item).view().u16(0x26)&1U)!=0;
        };
        if(id==0) {if(!unequip(slot) && force) m.put16(0x4e +2*unsigned(slot),0);return;}
        if(!battlePersistent.items.count(id)) throw Unsupported("EquipItem item lacks its original record");
        const unsigned jobClass=memberTables.jobs.at(m.u8(0x34)).equipClass;
        if(equipMemberItem(bag,battlePersistent,image,jobClass,id,slot).changed || !force) return;
        addEquipmentInventoryItem(bag,battlePersistent,id,-1);
        m.put16(0x4e +2*unsigned(slot),std::uint16_t(id));
        if(!twoHanded(id)) {
            if(slot==0) {if(twoHanded(m.i16(0x50)) && !unequip(1)) m.put16(0x50,0);return;}
            if(slot!=1 || !twoHanded(m.i16(0x4e))) return;
        } else if(slot!=1) {
            if(slot==0 && !unequip(1)) m.put16(0x50,0);
            return;
        }
        if(!unequip(0)) m.put16(0x4e,0); // A two-handed item in slot 1 empties slot 0.
    };
    scene.prepareShop=[this](FieldShopDefinition definition) {
        if(fieldShop||!banks.language||!scene.money||!banks.inventory)
            throw Unsupported("Shop requires the active field, wallet and bag");
        const int title=definition.title;
        if(title<0||std::size_t(title)>=storyMessages_.records.size())
            throw Unsupported("Shop title is outside the chapter message table");
        FieldShop next;
        next.definition=std::move(definition);
        next.title=parseStoryText(storyMessages_.records[title].text,names);
        const auto strings=Bytes::shared(root_/"system_message.msd");
        next.currency=battleSystemMessages(*strings,*banks.language).at(0xcb);
        next.itemNames=battleLocalizedSection(*strings,0x1c,2,*banks.language);
        if(next.definition.magic)next.magicNames=battleLocalizedSection(*strings,0x24,2,*banks.language);
        for(int id:next.definition.ids) {
            const auto& table=next.definition.magic?next.magicNames:next.itemNames;
            if(id<=0||std::size_t(id)>=table.size()||table[id].empty())
                throw Unsupported("Shop offer is outside its localized catalog");
            if(next.definition.magic) {
                if(id>=256||!battlePersistent.magic.count(id)||battlePersistent.magic.at(id).view().i32(0x14)<0)
                    throw Unsupported("Shop offer requires an original shared spell");
            } else if(!battlePersistent.items.count(id)||battlePersistent.items.at(id).view().u8(0x10)==25||
                battlePersistent.items.at(id).view().i32(0x14)<0) {
                throw Unsupported("Shop offer requires an original bag item");
            }
        }
        fieldShop=std::move(next);
    };
    names.defaults=fieldMemberNames(*Bytes::shared(root/"system_message.msd"),1);names.members=names.defaults;scene.names=&names;
    scene.helpCatalog=fieldHelpCatalog(*Bytes::shared(root/"system_message.msd"),1);
    mapNames=fieldMapNames(*Bytes::shared(root/"system_message.msd"),1);
    scene.showMapName=[this](bool replace,int id){fieldShowMapName(work.mapNameEnabled,work.mapNameId,replace,id);work.mapNameScripted=true;};
    scene.dialogueControl=[this](unsigned opcode,int operand){
        if(opcode==0x30)fieldSetMessageSkipMode(work.messageSkipMode,unsigned(operand));
        else fieldResetMessageMode(work.messageSkipMode,work.mapNameEnabled,scene.message);
        work.dialogueControlsScripted=true;
    };
    if(names.members.size()!=starting_.characters.size()) throw Unsupported("Localized member-name/start-data inventory mismatch");
    memberTables=battleMemberTables(boot);
    initializeNewGameMembers(battlePersistent,memberTables,starting_,start(root),names.members);
    banks.memberReferences=std::make_shared<FieldMemberReferences>();
    banks.memberReferences->member=[this](int id)->const MemberStatusImage& {
        const auto m=battlePersistent.members.find(id);
        if(m==battlePersistent.members.end()) throw Unsupported("Member reference lacks initialized persistent status");
        return m->second;
    };
    banks.memberReferences->party=[this]{return party_.groups.at(party_.active);};
    banks.memberReferences->sharedAbilities=[this]()->const std::array<std::uint8_t,16>& {
        if(battlePersistent.bagSide>=battlePersistent.sharedAbilities.size()) throw Unsupported("Member reference lacks active ability bag");
        return battlePersistent.sharedAbilities[battlePersistent.bagSide];
    };
    banks.itemReferences=std::make_shared<FieldItemReferences>();
    banks.itemReferences->item=[this](int id)->const BattleItemImage& {
        const auto item=battlePersistent.items.find(id);
        if(item==battlePersistent.items.end()) throw Unsupported("Item reference lacks loaded persistent record");
        return item->second;
    };
    scene.partyMembers=FieldPartyMembers{
        [this]{return party_.groups.at(party_.active);},
        [this](unsigned slot)->MemberStatusImage* {
            const auto id=party_.groups.at(party_.active).at(slot);if(id==-1) return nullptr;
            const auto member=battlePersistent.members.find(id);
            if(member==battlePersistent.members.end()) throw Unsupported("Active party member lacks persistent status ownership");
            return &member->second;
        }};
    scene.partyTable=FieldPartyTable{
        [this]()->std::array<int,8>& {return party_.groups.at(party_.active);},
        [this](int id)->MemberStatusImage* {
            const auto member=battlePersistent.members.find(id);
            if(member==battlePersistent.members.end()) throw Unsupported("Party mutation lacks persistent member ownership");
            return &member->second;
        },[this](int position){setControlMember(position);}};
    scene.partyMemory=[this](unsigned flags,int stat,int value) {
        auto& memory=battlePersistent.recollect;
        if(unsigned(stat)>=memory.size())throw Unsupported("Party Memory index outside the five owned counters");
        const auto set=[&](unsigned index) {
            const auto next=flags&2U?value:fieldCalculate(memory[index],1,value);
            memory[index]=std::clamp(next,10,255);
            // SetPartyMemoryParam refreshes the eight member records in ID
            // order after each counter, including when setting all five.
            for(int id=0;id<8;++id)
                refreshBattleMemberEquipment(battlePersistent,battlePersistent.members.at(id),memberTables);
        };
        if(flags&1U)for(unsigned i=0;i<memory.size();++i)set(i);
        else set(unsigned(stat));
    };
    battlePersistent.experienceRate=battlePersistent.gilRate=battlePersistent.apRate=100;
    battlePersistent.random.source([this]{++randomDraws;return random_();});
    scene.shakeHelpers.random=[this](int bound) {
        if(legacyBoundaryValidation_==fieldRandomShakeLegacyBoundary)throw Unsupported(fieldRandomShakeLegacyBoundary);
        return drawGameRandom(bound);
    };
    banks.randomReference=[this](std::int32_t bound) {
        if(legacyBoundaryValidation_=="Field reference target 15 requires an unimplemented service at event 262 block 34 offset 3920")
            throw Unsupported("Field reference target 15 requires an unimplemented service");
        if(bound<0)throw Unsupported("Field random reference requires a nonnegative scaled range");
        return drawGameRandom(bound);
    };
    banks.encounterRatioReference=[this](std::int32_t ratio) {
        if(assists.encounters==2||ratio<=0)return assists.encounters==2?0:ratio;
        return assists.encounters==1?std::max<std::int32_t>(1,ratio/2):ratio;
    };
    banks.encounterReference=[this](int area,int element) {
        if(legacyBoundaryValidation_=="Field reference target 18 requires an unimplemented service at event 262 block 68 offset 4469")
            throw Unsupported("Field reference target 18 requires an unimplemented service");
        if(!banks.map)throw Unsupported("Encounter reference requires loaded map metadata");
        return fieldEncounterReference(*banks.map,area,element);
    };
    banks.mapPositionReference=[this](int type,std::uint32_t packed) {
        if(type==1) {
            const auto event=fieldAppearingEventAt(local,actors->collision(map,chipAttributes),
                {int((packed>>20)&15),int(packed&255),int((packed>>8)&255)},[this](const FieldEvent& e){return fieldEventAppears(e,banks);});
            return event?event->id:-1;
        }
        return int(fieldMapPositionReference(map,chipAttributes,type,packed));
    };
    names.memberChanged=[this](int id,const std::string& value){setBattleMemberName(battlePersistent.members.at(id),value);};
    storyMessages_=storyMessages(Bytes::load(root/"msg0.msd"),1);
    scene.nameText=[this](int id,const FieldNames& owner) {
        if(id<0 || std::size_t(id)>=storyMessages_.records.size()) throw Unsupported("Name text outside original story messages");
        return parseStoryText(storyMessages_.records[std::size_t(id)].text,owner);
    };
    scene.messageConstants=&constants_;scene.shake=&work.shake;
    scene.battle=&battle;banks.battleReferences=&battle;banks.battleConstants=&constants_;
    scene.progression=&battlePersistent;
    scene.setMemberLevel=[this](MemberStatusImage& member,int level,bool absolute){
        setBattleMemberLevel(member,memberTables.initial.levels,level,absolute,
            [this](MemberStatusImage& m){refreshBattleMember(battlePersistent,m,memberTables);});
    };
    scene.changeMemberJob=[this](MemberStatusImage& member,int job){
        if(!banks.inventory)throw Unsupported("Field ChangeJob requires the persistent bag");
        changeFieldJob(member,*banks.inventory,battlePersistent,memberTables,job);
    };
    scene.refreshLearnedAbility=[this](MemberStatusImage& member,bool slots){
        // InitMemberAbilitySlot(member, false) then SetJobStatus(member, false), as AddAp's learning path.
        if(slots)initMemberAbilitySlots(member,memberTables,battlePersistent.sharedAbilities.at(battlePersistent.bagSide),false);
        refreshBattleMember(battlePersistent,member,memberTables);
    };
    scene.mergePartyData=[this]{
        if(!banks.inventory||!scene.money)throw Unsupported("MargePartyData requires the persistent bags and wallets");
        fieldMargePartyData(*banks.inventory,*scene.money,battlePersistent);record("MargePartyData");
    };
    scene.memberAppearance=[this](int member,int animation,int image){
        const auto found=battlePersistent.members.find(member);
        if(found==battlePersistent.members.end())throw Unsupported("SetCharaAppearance requires the member record");
        auto v=found->second.view();
        v.put8(0xb9,std::uint8_t(animation));v.put16(0xb6,std::uint16_t(std::int16_t(std::int8_t(std::uint8_t(image)))));
        // GetMemberNo(member) is a party slot (or -1); the original compares it with the controlled
        // member's character ID, then runs InitControlMember = SetControlMember(GetControlMemberPos()).
        const auto& group=party_.groups.at(party_.active);
        int slot=-1;for(int i=0;i<8;++i)if(group[unsigned(i)]==member){slot=i;break;}
        const auto first=std::find_if(group.begin(),group.end(),[](int id){return id!=-1;});
        const int position=first==group.end()?0:int(first-group.begin());
        if(slot==group[unsigned(position)])setControlMember(position);
        record("SetCharaAppearance");
    };
    scene.moveTimer=[this]{fieldMoveTimer(banks.timer,std::int32_t(constants_.be32(0x5f)));};
    scene.movePlayer=[this](int map,int layer,int x,int y,int dir){
        if(!actors)throw Unsupported("MovePlayer requires the field actors");
        actors->setCharaPosition(0,layer,x,y,dir); // FC+0x9a68 is the player record, slot 0.
        mapId=map;record("MovePlayer");
    };
    scene.formationSource.load=[this]{formationBytes_=Bytes::load(root_/"form.bin");};
    scene.formationSource.get=[this]()->const Bytes&{return formationBytes_;};
    scene.formationSource.release=[this]{formationBytes_.data.clear();};
    scene.heldKeys=0;scene.eventMode=FieldEventMode{0x20000,0x20000};scene.mapChange=FieldMapChange{true};
    banks.heldKeyReference=[this] {
        if(legacyBoundaryValidation_==fieldHeldKeyReferenceLegacyBoundary)
            throw Unsupported(fieldHeldKeyReferenceBoundary);
        return scene.heldKeys.value();
    };
    banks.scriptKeyReference=[this](int index) {
        if(legacyBoundaryValidation_.rfind(fieldEtcReferenceLegacyPrefix,0)==0)
            throw Unsupported(fieldHeldKeyReferenceBoundary);
        return index==1?scriptKeys_.trigger:scriptKeys_.repeat;
    };
    scene.scriptButtons.emplace();scene.bgmFade.emplace();
    scene.observeMusic=[this](int bank,int id,bool restart){musicClock.reserve(bank,id,frame,restart);};
    scene.observeMusicFade=[this](const FieldBgmFade& fade){musicClock.fade(fade,frame);};
    scene.musicPlaying=[this]{return musicClock.playing(root_,frame);};
    scene.resetTextboxClock=[this]{modeWork.textboxFrames=0;};
    FieldActorServices services;
    services.command=[this](FieldActor& a,int command) {
        if(command==0x90) fieldActorKeyboardCommand(a,characterAnimations.at(std::size_t(a[A::slot])).clock,command,constants_,types_);
        else fieldAppearanceCommand(a,command,constants_,types_,[this](unsigned slot,int seq,unsigned rate,bool preserve) {
            characterAnimations.at(slot).clock.select(seq,rate,preserve);
        });
    };
    services.random=[this](int bound) {
        if(bound<0) throw Unsupported("Negative appearance RNG bound");
        if(!bound) return 0; // GameClass::Rand(0) does not call GetRand.
        ++randomDraws;return int((random_()&0x7fffffffU)%unsigned(bound));
    };
    actors=std::make_unique<FieldActors>(constants_,resources,std::move(services));
    scene.effects->field.emplace(EffectFieldScene{*actors,map,scroll,work.shake});
    banks.partyReferences=std::make_shared<FieldPartyReferences>();
    banks.partyReferences->player=&actors->at(0);banks.partyReferences->map=&mapId;
    banks.partyReferences->dungeon=&scene.dungeon;
    banks.partyReferences->game=[this](const std::string& name,int arg) {
        const auto& group=party_.groups.at(party_.active);
        if(name=="GameClass::GetPartyMemberID") {
            if(arg<0 || std::size_t(arg)>=group.size()) throw Unsupported("Party position outside actual active group");
            return group[std::size_t(arg)];
        }
        if(name=="GameClass::GetControlMemberPos") {
            const auto found=std::find(group.begin(),group.end(),controlMember);
            if(found!=group.end())return int(found-group.begin());
            const auto first=std::find_if(group.begin(),group.end(),[](int id){return id!=-1;});
            return first==group.end()?0:int(first-group.begin());
        }
        if(name=="GameClass::GetMemberNum") return int(std::count_if(group.begin(),group.end(),[](int id){return id!=-1;}));
        if(name=="GameClass::IsLearnJob")return unsigned(arg)<20?int((battlePersistent.learnedJobs>>unsigned(arg))&1U):0;
        if(name=="GameClass::GetMemory") {
            const auto& memory=battlePersistent.recollect;
            if(unsigned(arg)>=memory.size())throw Unsupported("Party Memory index outside the five owned counters");
            return memory[unsigned(arg)];
        }
        if(name=="GameClass::IsLearnMagicGlobal") {
            if(legacyBoundaryValidation_.rfind(fieldSharedMagicLegacyPrefix,0)==0)throw Unsupported(fieldSharedMagicLegacyPrefix);
            return int(fieldSharedMagicLearned(battlePersistent.sharedMagic.at(battlePersistent.bagSide),arg));
        }
        if(name=="GameClass::GetMoney") {
            if(!scene.money || scene.money->side>=scene.money->wallets.size()) throw Unsupported("Party money requires actual wallet owner");
            return int(scene.money->wallets[scene.money->side]);
        }
        throw Unsupported("Live party reference requires "+name+" owner");
    };
    scene.view={actors.get(),&map,&lookActorSlot,&work.selection,&constants_,&work.miniMapMode,&work.nextMiniMapMode};
    scene.view.mapReferences=&banks.map;
    banks.sceneEffectReference=[this]{return scene.sceneEffectActive();};
    // GetPushScriptButtonID (libjniproxy_c.c 123000): the selected widget item's id & 0xffff when the
    // widget is in its selected state and the id carries bit 16, else -1. Only AddScriptButton creates
    // items with bit 16 (id | 0x10000): the button released on this frame (pressScriptButton), else -1.
    banks.scriptButtonReference=[this]()->std::int32_t {
        if(legacyBoundaryValidation_.rfind(fieldEtcReferenceLegacyPrefix,0)==0&&legacyBoundaryValidation_!=fieldHeldKeyReferenceLegacyBoundary)
            throw Unsupported(fieldHeldKeyReferenceBoundary);
        if(!scene.scriptButtons)throw Unsupported("Script button reference requires InitScriptButton ownership");
        return scene.pushedScriptButton.value_or(-1);
    };
    // GameClass::GetSaveSceneResultCode (libjniproxy_c.c 146166) returns GameClass+0x4e100: InitSaveScene
    // sets 0 and SaveSceneExec sets 1 only on its cancel path (c:130970). The host save page has no
    // cancel result, so the word stays 0 (the field continues as after a save). Map 1201 event 0
    // re-asks "Save your progress?" on 1.
    banks.saveSceneResultReference=[this]()->std::int32_t {
        if(legacyBoundaryValidation_.rfind(fieldEtcReferenceLegacyPrefix,0)==0&&legacyBoundaryValidation_!=fieldHeldKeyReferenceLegacyBoundary)
            throw Unsupported(fieldHeldKeyReferenceBoundary);
        return 0;
    };
    banks.eventActiveReference=[this](const FieldBanks& read,int id) {
        if(!loop) throw Unsupported("Event-state query requires the current field loop");
        return loop->eventActiveState(read,id,scene.controlEventId);
    };
    banks.passFlagsReference=[this](std::size_t slot,int layer,int x,int y)->std::uint32_t {
        // GetPassFlags from an explicit cell: CheckMovePass per direction from (layer, x, y), the
        // actor's own event rectangle bounding pattern-2 actors (decompile c:117339, MEDIUM).
        if(!actors||slot>=actors->slots().size())throw Unsupported("Pass-flag reference requires its actor");
        const auto& a=actors->slots()[slot];
        std::optional<FieldActorRect> rectangle;
        if(a[A::pattern]==2) {
            if(a[A::eventIndex]<0 || std::size_t(a[A::eventIndex])>=local.size()) throw Unsupported("Pass-flag reference has no event-index rectangle");
            const auto& h=local[std::size_t(a[A::eventIndex])].header;rectangle=FieldActorRect{h[2],h[3],h[4],h[5]};
        }
        auto snapshot=actors->collision(map,chipAttributes);snapshot.at(slot).cell={layer,x,y};
        const auto events=[&](FieldCell cell){return fieldAppearingEventAt(local,snapshot,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});};
        return fieldActorPassFlags(map,a,{layer,x,y},15,rectangle,[&](unsigned d){return fieldMovePass(map,chipAttributes,snapshot,slot,0,d,events);});
    };
    banks.eventReference=[this](const FieldBanks& read,int id,int type,int index) {
        if(!legacyBoundaryValidation_.empty() && legacyBoundaryValidation_.rfind("Field event reference requires owned actor/root state: target=",0)==0)
            throw Unsupported("Field event reference requires owned actor/root state: target="+std::to_string(id)+" type="+std::to_string(type)+" index="+std::to_string(index));
        if(!loop)throw Unsupported("Event query requires the current field loop");
        return loop->eventReference(read,id,type,index,scene.controlEventId,&resources);
    };
    actorCommands_=std::make_unique<FieldActorCommands>(FieldActorCommands{*actors,constants_,types_,map,chipAttributes,
        [this](std::size_t i)->FieldActorAnimationState& {return characterAnimations.at(i).clock;},
        [this](FieldCell cell) {return fieldAppearingEventAt(local,actors->collision(map,chipAttributes),cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});},
        [this](int bound) {if(bound<0) throw Unsupported("Negative actor RNG bound");if(!bound) return 0;++randomDraws;return int((random_()&0x7fffffffU)%unsigned(bound));}});
    actorCommands_->passiveContacts=&scene.nextFrameTriggers;
    scene.actorCommands=actorCommands_.get();
    scene.actorAppearance=[this](const FieldService& service){
        if(legacyBoundaryValidation_.rfind("Unimplemented field opcode 90 at event ",0)==0)throw Unsupported(legacyBoundaryValidation_);
        const auto& args=service.arguments;FieldActorAppearanceServices owner;
        const auto memberAppearance=[](const MemberStatusImage& m){const auto v=m.view();return FieldActorAppearance{v.u8(0xb9),v.i16(0xb6),v.u8(0xb8),0};};
        owner.member=[this,memberAppearance](int id){if(id<0||id>=24)throw Unsupported("Appearance member source outside original records");return memberAppearance(battlePersistent.members.at(id));};
        owner.partyMember=[this,memberAppearance](int slot){if(slot<0||slot>=8||!scene.partyMembers)throw Unsupported("Appearance party source outside current party");const auto* m=scene.partyMembers->member(unsigned(slot));if(!m)throw Unsupported("Appearance party source is empty");return memberAppearance(*m);};
        owner.loadImage=[this](unsigned slot,int id,int palette){actors->setAppearanceImage(slot,id,palette);};
        owner.resetCommand=[this](unsigned slot){fieldActorKeyboardCommand(actors->at(slot),characterAnimations.at(slot).clock,0x90,constants_,types_);};
        owner.bindAnimation=[this](unsigned slot){if(actors->at(slot)[A::header40]<0)throw Unsupported("Appearance animation parent aliases unowned data");battleAllocationTags.set(1);try{bindCharacter(slot);}catch(...){battleAllocationTags.restore();throw;}battleAllocationTags.restore();};
        owner.defaultImage=[this](unsigned slot){
            if(slot==0){if(!scene.partyMembers)throw Unsupported("Appearance player default requires party ownership");for(unsigned i=0;i<8;i++)if(const auto* m=scene.partyMembers->member(i)){const auto v=m->view();return std::array<int,2>{v.i16(0xb6),v.u8(0xb8)};}throw Unsupported("Appearance player has no control member");}
            const auto id=actors->at(slot)[A::id];const auto e=std::find_if(local.begin(),local.end(),[&](const auto& e){return e.id()==id;});if(e==local.end())throw Unsupported("Appearance actor default requires loaded event header");
            // Original UpdateCharaAnimeChanged compares byte43, not its BE16 image pair.
            return std::array<int,2>{e->header[43],e->header[45]};
        };
        changeFieldActorAppearance(*actors,resources,unsigned(args.at(0)),unsigned(args.at(1)),{args.at(2),args.at(3),args.at(4),args.at(5),args.at(6)},owner);
        record("Field.ChangeNPCSprite");
    };
    loadCommonEvents();
    initInit();const auto scenario=start(root);
    // Startup's map header spawn is the existing scenario0 inspection contract.
    loadMap({scenario.map,-1,0,0,0,0});lifecycle.clear();
}
int FieldStoryRuntime::drawGameRandom(int bound) {
    if(!bound)return 0; // Original Rand(0) consumes no GetRand draw.
    ++randomDraws;
    return int(random_()&0x7fffffffU)%bound;
}
Bytes FieldStoryRuntime::readMap(int id) const {
    const auto e=std::find_if(index_.begin(),index_.end(),[&](const auto& row){return row.mapId==id;});
    if(e==index_.end()) throw Unsupported("Requested map is absent from map pack index");
    return mapPackChunk(Bytes::load(root_/("mpk"+std::to_string(loadedStoryBank_)+"_"+std::to_string(e->pack)+".dat")),*e);
}
void FieldStoryRuntime::loadStoryData(int scenario,int destination) {
    if(scenario==loadedStoryBank_)return;
    const auto descriptors=scenarioStarts(*Bytes::shared(root_/"boot_data.dat"));
    if(scenario<0||std::size_t(scenario)>=descriptors.size()||!banks.language)
        throw Unsupported("Story change has invalid scenario or language");
    const auto bank=std::to_string(scenario);
    const auto indexPath=root_/("mpkh"+bank+".dat");
    const auto textPath=root_/("msg"+bank+".msd");
    if(!std::filesystem::is_regular_file(indexPath)||!std::filesystem::is_regular_file(textPath))
        throw Unsupported("Story change needs map and message archives for scenario "+bank);
    auto nextIndex=mapPackIndex(Bytes::load(indexPath));
    if(std::none_of(nextIndex.begin(),nextIndex.end(),[=](const auto& row){return row.mapId==destination;}))
        throw Unsupported("Requested map is absent from scenario "+bank);
    auto nextText=storyMessages(Bytes::load(textPath),*banks.language);
    banks.resetForStoryLoad(descriptors[std::size_t(scenario)].metadata[7]);
    banks.messageBank=scenario;
    index_=std::move(nextIndex);
    storyMessages_=std::move(nextText);
    loadedStoryBank_=scenario;
}
void FieldStoryRuntime::loadCommonEvents() {
    if(commonStoryBank_==loadedStoryBank_)return;
    common_=fieldEvents(readMap(constants_.sbe16(0x8d)));
    commonStoryBank_=loadedStoryBank_;
}
void FieldStoryRuntime::record(const char* phase) {
    lifecycle.push_back({frame,phase,loop?loop->rootCount():0,loop?loop->eventCount():0,map.layers.size(),
        std::size_t(std::count_if(characterAnimations.begin(),characterAnimations.end(),[](const auto& a){return bool(a.data);})),
        scene.effects->textureReferences.size()});
}
void FieldStoryRuntime::releaseProcess() {
    record("ReleaseProcess.begin");
    // The opening never constructs script widgets; their services stop before
    // allocation. Refuse an externally injected widget before releasing anything.
    if(!scene.scriptButtons)throw Unsupported("ReleaseScriptButton needs widget ownership");
    scene.scriptButtons->fill({});record("ReleaseScriptButton");
    map.layers.clear();for(auto& c:chipAttributes) c.clear();mapBytes_.data.clear();
    work.miniMapMode=work.nextMiniMapMode=0;record("ReleaseMap");
    if(loop) {appearanceObservers|=loop->appearanceObservers();loop->release();}local.clear();record("ReleaseEvent");
    for(auto& a:characterAnimations) a.release();record("ReleaseCharacterAnimations");
    for(auto& f:farAnimations) f.reset();record("ReleaseFar");
    background.reset();record("ReleaseBGLayerAnime");
    if(scene.screenFilter)scene.screenFilter->kind=0;record("ReleaseScreenFilter");
    work.dialogueLines.clear();work.dialogueWidths.clear();work.dialogue.fill(0);work.dialogue[3]=6;record("ReleaseMessage");
    scene.message={};scene.message.words[FieldMessage::flags]=6;
    scene.yesNo={};
    scene.sentences={};record("ReleaseSentence");
    scroll.clear();
    // List4 also owns the scroll array; immutable common definitions,
    // chip textures, actors and global resource parents survive this release.
    record("ReleaseMemoryList4");
}
void FieldStoryRuntime::endFieldScene() {
    if(fieldSceneReleased) throw Unsupported("FieldSceneEnd repeated without field reinitialization");
    record("FieldSceneEnd.begin");
    if(!scene.scriptButtons)throw Unsupported("FieldSceneEnd requires script button ownership");
    scene.scriptButtons->fill({});record("FieldSceneEnd.ReleaseScriptButton");
    if(fieldScene.secondaryWidget && !fieldScene.secondaryWidget->items.empty())
        throw Unsupported("FieldSceneEnd requires attached script menu owners");
    fieldScene.secondaryWidget.reset();fieldScene.fc00=0;
    if(fieldScene.mainWidget) {
        const std::vector<std::uint64_t> expected{FieldSceneOwnership::slidePadHandle,FieldSceneOwnership::system20Handle,FieldSceneOwnership::system443Handle};
        if(fieldScene.mainWidget->items!=expected) throw Unsupported("FieldSceneEnd has unknown main widget attachments");
        fieldScene.slidePad.reset();fieldScene.system20.reset();fieldScene.system443.reset();fieldScene.mainWidget.reset();
    }
    fieldScene.fbd8=0;record("FieldSceneEnd.FinalizeWidgets");
    // ReleaseOfEnd: buffers, ReleaseProcess, ReleaseEffect, FieldImageDispose.
    if(fieldScene.primitives) for(auto& primitive:*fieldScene.primitives) {
        primitive.vertices.reset();primitive.normals.reset();primitive.uv.reset();primitive.colors.reset();
    }
    fieldScene.primitives.reset();fieldScene.dbb0=0;fieldScene.initialized=false;record("FieldSceneEnd.ReleasePrimitives");
    releaseProcess();
    // Complete or release scene-owned effects before returning the shared pools.
    effectPlayer.releaseSceneResources();
    if(legacyBoundaryValidation_=="ReleaseEffectWork requires the object animation owner finalizer") {
        scene.effects->releaseBattleManagers();
        scene.effects->records={};
        for(int i=0;i<13;++i) scene.effects->records[i].index=i;
    } else scene.effects->releaseFieldManagers();
    record("FieldSceneEnd.ReleaseEffect");
    resources.disposeFieldSceneImages();
    for(unsigned i=0;i<64;++i) {auto& a=actors->at(i);a[A::image]=-1;a[A::flags]&=~0x8000;}
    record("FieldSceneEnd.FieldImageDispose");fieldSceneReleased=true;
}
void FieldStoryRuntime::enterBattleScene() {
        if(battleSceneEnd.completed) {
            if(!battleEnd.completed || battleScene.initialized || battleScene.widget || battleScene.list || battleScene.autoMode ||
                battleScene.script.references || !battleEffects.bindings.empty() ||
                std::any_of(battleScene.subLists.begin(),battleScene.subLists.end(),[](const auto& p){return bool(p);}) ||
                std::any_of(battleScene.subWidgets.begin(),battleScene.subWidgets.end(),[](const auto& p){return bool(p);}) ||
                std::any_of(battleModels.begin(),battleModels.end(),[](const auto& m){return bool(m.data);}))
                throw Unsupported("Next battle requires completed release of the preceding battle owners");
            // Scene-local continuation cursors are host adapters. Their original
            // payloads were finalized by EndBtl/BattleSceneEnd; persistent game
            // records, RNG, encounter words and field actors survive this reset.
            battleScene=BattleSceneWork{};battleControls=BattleControls{};
            battleInit={};battleModels={};battleEnemies={};battleAppearance={};battleEnemyRowsChecked=false;
            battleStartATB={};battleInitTail={};battleEnd={};battleSceneEnd={};battleFade={};battleMain={};
            battleEffects={};battleSchedulerStart={};battleSchedulerMain={};battleScriptRuntime=BattleScriptRuntimeWork{};
            battleSceneActorPrefixApplied=false;previousBattleKeys_=0;battlePointer_.reset();
            record("BattleScene.nextLifecycle");
        }
        if(!battleSceneActorPrefixApplied) {
            // Dimensions retains five battle party slots. This is scene entry,
            // before InitBtl creates present party/enemy actors from their records.
            initBattleSceneActorPrefix(battle,battleGame.returnMode,battlePartySlotCount);
            battleSceneActorPrefixApplied=true;record("BattleSceneInit.actorPrefix");
        }
        if(!battleScene.initialized) {
            battleAllocationTags.set(5);
            if(!battleOpeningStage) throw Unsupported("Battle entry requires the actual retained field raster");
            if(!banks.language) throw Unsupported("Battle scene needs the persistent language selector");
            const auto messages=Bytes::shared(root_/"system_message.msd");
            battleScriptMessages_=battleScriptMessages(*messages,*banks.language);
            loadBattleControlMessages(battleControls,*messages,*banks.language);
            BattleSceneServices services;
            services.loadScript=[this]{return *Bytes::shared(root_/"bsc.dat");};
            services.rawSystemMessage=[this](int id){return battleMessages().at(std::size_t(id));};
            services.parsedSystemMessage=[&](int id){
                const auto& text=battleMessages().at(std::size_t(id));
                // These live system labels have no formatting tags. Stop before
                // constructing an incorrect button if another locale needs them.
                if(text.find('<')!=std::string::npos) throw Unsupported("Battle menu label requires parsed system-message tags");
                return text;
            };
            initBattleSceneAfterActorPrefix(battleScene,battle,battlePersistent,resources,*scene.effects,services);
            battleAllocationTags.restore();
            for(const auto& phase:battleScene.phases) record(phase.c_str());
        }
}
void FieldStoryRuntime::leaveBattleScene() {
    if(battleGame.current!=4 || (battleGame.requested!=3 && battleGame.requested!=1) || battleGame.requestFlag)
        throw Unsupported("ChangeMainFunc requires the reached original battle return mode request");
    scene.soundEffectReservation=FieldSoundEffectReservation{0,2,true,false};record("ChangeMainFunc.ReserveSE0");
    scene.secondarySoundEffectReservation=FieldSoundEffectReservation{0,2,true,false};record("ChangeMainFunc.ReserveSE2_0");
    BattleSceneEndServices services;
    services.record=[this](const char* phase){record(phase);};
    services.endBottomMessage=[this]{endBattleBottomMessage(battle,battleScene.bottomMessageLines);};
    services.releaseEffects=[this] {
        if(!battleEffects.bindings.empty()) {
            // Retired boundary (0.1.307 Shango's duel): kept so the stopped session reproduces.
            if(legacyBoundaryValidation_==battleEffectTeardownLegacyBoundary)throw Unsupported(battleEffectTeardownLegacyBoundary);
            battleEffects.releaseRemainingBindings(*scene.effects,resources);
        }
        scene.effects->releaseBattleManagers([this](int object) {
            for(unsigned i=0;i<13;++i) if(battle.actor(i).u64(0x648)==std::uint64_t(object+1)) {
                releaseBattleModelAnimation(battleModels[i]);return;
            }
            throw Unsupported("BattleSceneEnd object has no native model owner");
        });
        // These adapters retain execution counters for diagnostics; their model
        // payloads above and pool membership are the released original owners.
    };
    endBattleScene(battleSceneEnd,battle,battleScene,battleControls,services);
    battle.party.reset();
    if(battleGame.requested==3) {
        FieldSceneInitServices init;
        init.systemMessage=[this](int id){return battleMessages().at(std::size_t(id));};
        init.stringWidth=fieldStringWidth;
        initFieldSceneOwnership(fieldScene,battleAllocationTags,init);
        loadCommonEvents();
        for(const auto& phase:fieldScene.phases) record(("FieldSceneInit."+phase).c_str());
        record("FieldSceneInit.complete");
    }
    battleGame.previous=battleGame.current;battleGame.current=battleGame.requested;battleGame.requestFlag=0;
    record("ChangeMainFunc.complete");
}
void FieldStoryRuntime::initInit() {
    releaseProcess();
    actors->disposeImagesForMapInit();record("DisposeCharacterImages");
    resources.disposeResourceImages();record("DisposeResourceImages");
    work.messageY=work.previousMessageY=386;work.messageMotion={};work.selection={};
    work.selection[0]=(unsigned(constants_.u8(0xa5))<<24)|(unsigned(constants_.u8(0xa6))<<16)|(unsigned(constants_.u8(0xa7))<<8)|255U;
    work.selection[12]=constants_.u8(0x9c);work.selection[17]=std::uint32_t(constants_.sbe16(0xa3));
    record("InitMessageSelectionWork");
    work.miniMap[0]=62;work.miniMap[1]=0;std::fill(work.miniMap.begin()+5,work.miniMap.end(),0);record("InitMiniMap");
    for(auto& f:farAnimations) f=std::make_unique<FieldAnimationBinding>();work.farWork={};record("InitFar");
    background=std::make_unique<FieldAnimationBinding>();work.background={};record("InitBGLayerAnime");
    // InitScrollInfo iterates the released layer count (zero). InitScroll
    // allocates the destination's array later during LoadMap.
    if(!map.layers.empty()) throw std::logic_error("InitScrollInfo after ReleaseMap");record("InitScrollInfo");
    if(scene.screenFilter)scene.screenFilter->kind=0;record("InitScreenFilter");
    work.messageSkipMode=false;work.dialogue.fill(0);work.dialogue[3]=6;
    work.select={};record("InitSelectInfo");
    scene.sentences={};record("InitSentence");record("InitSentenceInfo");
    scene.effects->resetForFieldInit();record("InitEffect");
    work.shake={};work.shake[0]=-1;record("InitShakeInfo");
    loadShadow();record("LoadShadow");
}
std::shared_ptr<const BattleAnimation> FieldStoryRuntime::resourceParent(unsigned entry) {
    if(entry>=resourceData_.le32(0)) throw Unsupported("Field resource animation outside parent table");
    if(resourceParents_.empty()) resourceParents_.resize(resourceData_.le32(0));
    auto& parent=resourceParents_.at(entry);
    if(!parent) parent=std::make_shared<BattleAnimation>(fieldAnimation(resourceData_,entry));
    return parent;
}
void FieldStoryRuntime::loadShadow() {
    auto parent=resourceParent(constants_.u8(9));
    const int first=resources.loadResourceImage(constants_.u8(7),0);
    if(first<0) throw Unsupported("Shadow resource image registry exhausted");
    for(unsigned i=0;i<64;++i) bindAnimation(shadows[i],parent,{111+first},1);
    const int player=resources.loadResourceImage(constants_.u8(8),0);
    if(player<0) throw Unsupported("Player shadow resource registry exhausted");
    bindAnimation(shadows[64],parent,{111+player},2);
}
std::vector<int> FieldStoryRuntime::bindFieldResourceImages(const BattleAnimation& parent,int palette) {
    std::vector<int> textures;
    for(const auto& ref:parent.imageReferences) {
        const int image=resources.loadResourceImage(ref[1],palette);
        if(image<0) throw Unsupported("Field backdrop resource image registry exhausted");
        textures.push_back(111+image);
    }
    return textures;
}
void FieldStoryRuntime::loadFar(int entry,int palette) {
    auto parent=resourceParent(unsigned(entry));
    if(parent->sequences.size()>farAnimations.size()) throw Unsupported("Far animation exceeds original three controllers");
    const auto textures=bindFieldResourceImages(*parent,palette);
    for(unsigned i=0;i<parent->sequences.size();++i) bindAnimation(*farAnimations[i],parent,textures,int(i));
    const auto rect=animeRect(*parent);std::copy(rect.begin(),rect.end(),work.farWork.begin()+2);
}
void FieldStoryRuntime::loadBackground(int entry,int palette,int speedX,int speedY) {
    auto parent=resourceParent(unsigned(entry));
    const auto rect=animeRect(*parent);
    if(rect[2]<=0||rect[3]<=0)throw Unsupported("Field background animation has an empty rectangle");
    bindAnimation(*background,parent,bindFieldResourceImages(*parent,palette),0);
    work.background={speedX,speedY,rect[0],rect[1],rect[2],rect[3],0,0};
}
void FieldStoryRuntime::bindCharacter(unsigned i) {
    const auto& a=actors->at(i);int entry=a[A::header40];if(entry>=int(characterData_.le32(0))) entry=1;
    auto parent=std::make_shared<BattleAnimation>(fieldAnimation(characterData_,unsigned(entry)));
    bindAnimation(characterAnimations[i],std::move(parent),{44+a[A::image]},a[A::anime],constants_.u8(0x4a+std::size_t(a.words[11])));
}
void FieldStoryRuntime::setControlMember(int position) {
    const auto& group=party_.groups.at(party_.active);
    if(position<0 || position>=8 || group[unsigned(position)]==-1) return;
    controlMember=group[unsigned(position)];
    const auto found=battlePersistent.members.find(controlMember);
    if(found==battlePersistent.members.end()) throw Unsupported("Control member lacks persistent status ownership");
    // Original guards both the image and animation refresh, not just texture load.
    if(!actors || actors->at(0)[A::id]==-1 || characterData_.data.empty() || (actors->at(0)[A::flags]&0x8000)) return;
    const auto appearance=found->second.view();
    actors->setControlImage(appearance.i16(0xb6),appearance.u8(0xb8),appearance.u8(0xb9));
    battleAllocationTags.set(1);bindCharacter(0);battleAllocationTags.restore();
}
void FieldStoryRuntime::initScroll() {
    if(lookActorSlot<0 || lookActorSlot>=64) throw Unsupported("InitScroll requires retained look actor");
    const auto& look=actors->at(unsigned(lookActorSlot));
    scroll.assign(map.layers.size(),{});
    for(std::size_t i=0;i<scroll.size();++i) {
        const auto& l=map.layers[i];
        const std::array<int,2> base{fieldCameraPosition(map.start.width,640,look[A::pixelX],look[A::offsetX],l.scrollX,map.clampCamera,map.optionDc34),
            fieldCameraPosition(map.start.height,384,look[A::pixelY],look[A::offsetY],l.scrollY,map.clampCamera,map.optionDc34)};
        fieldScrollStep(scroll[i],base,{map.start.width,map.start.height},false,{});scroll[i].previousPresented=scroll[i].presented;
    }
}
void FieldStoryRuntime::loadMap(const std::array<std::int32_t,6>& request) {
    const bool reload=request[5]==1;
    if(request[5]!=0 && !reload) throw Unsupported("Invalid original map reload flag");
    if(!banks.story)throw Unsupported("Map load needs the requested story bank");
    if(*banks.story!=0&&legacyBoundaryValidation_==fieldStoryLoadLegacyBoundary)
        throw Unsupported(fieldStoryLoadLegacyBoundary);
    if(request[0]<constants_.sbe16(0x89) || request[0]>constants_.sbe16(0x8b)) throw Unsupported("Map outside original field range");
    loadStoryData(*banks.story,request[0]);
    const auto previousReferences=banks.map;
    if(reload && !previousReferences) throw Unsupported("Reload requires retained map reference owners");
    record("LoadMap.begin");mapBytes_=readMap(request[0]);map=fieldTileMap(mapBytes_);banks.map=fieldMapReferences(mapBytes_);
    scene.view.legacyCameraClamp.reset();
    map.retainLegacyWrapBoundary=legacyBoundaryValidation_==fieldWrapLegacyBoundary;
    map.retainLegacyLayerBoundary=legacyBoundaryValidation_==fieldLayerLegacyBoundary;
    work.headerMapNameEnabled=mapBytes_.u8(5)!=0;work.mapNameId=fieldMapHeaderName(mapBytes_);
    if(!reload) work.mapNameEnabled=work.headerMapNameEnabled;
    if(reload) {
        for(unsigned i:{0U,4U,5U}) banks.map->values[i]=previousReferences->values[i];
        banks.map->scriptEnvironment=previousReferences->scriptEnvironment;
    }
    for(int i=0;i<2;++i) resources.setChipImage(i,map.images.ids[std::size_t(i)],map.images.palettes[std::size_t(i)]);
    const auto at=map.start.afterSpawn;
    if(map.images.farEnabled) loadFar(mapBytes_.u8(at+5),mapBytes_.u8(at+6));
    if(map.images.backgroundAnimationEnabled) {
        mapBytes_.require(at,14);
        loadBackground(mapBytes_.u8(at+8),mapBytes_.u8(at+9),mapBytes_.sbe16(at+10),mapBytes_.sbe16(at+12));
    }
    scene.currentMapBgm=banks.map->values[4];
    if(!reload) {
    actors->resetForLoadMap(constants_);record("InitChara");
    const bool defaults=request[1]==-1;
    actors->initializePlayer(constants_,defaults?int(map.start.layer):request[1],defaults?map.start.x:request[2],defaults?map.start.y:request[3],defaults?int(map.start.direction):request[4]);
    const auto& player=actors->at(0);banks.controlMotion=FieldControlMotion{player[A::id],player[A::elapsed],player[A::duration],false};
    scene.controlEventId=player[A::id];scene.controlVisible=(player[A::flags]&0x400)!=0;record("InitPlayer");
    lookActorSlot=player[A::slot];record("InitLookActor");
    }
    initScroll();
    record("InitScroll");const auto attributes=Bytes::shared(root_/"capk.dat");
    for(unsigned i=0;i<2;++i) if(map.images.ids[i]>=0) chipAttributes[i]=fieldChipAttributes(*attributes,unsigned(map.images.ids[i]));
    local=fieldEvents(mapBytes_);
    for(std::size_t i=0;i<local.size();++i) if(local[i].header[7]==0) {
        if(reload) actors->reloadImage(local[i]);
        else if(!actors->initialize(local[i],int(i))) throw Unsupported("Destination actor registry exhausted");
    }
    record("InitEventData");
    const auto& group=party_.groups.at(party_.active);const auto member=std::find_if(group.begin(),group.end(),[](int id){return id!=-1;});
    if(member!=group.end()) setControlMember(int(member-group.begin()));
    record("SetControlMember");
    for(unsigned i=0;i<64;++i) if(actors->at(i)[A::id]!=-1) bindCharacter(i);
    record("BindCharacterAnimations");
    fieldPaletteChange(resources.palette.controllers,resources.palette.targets,0,{0,0,0,255},0,1,0,7);
    scene.nextFrameTriggers.clear();auto all=local;all.insert(all.end(),common_.begin(),common_.end());
    loop=std::make_unique<FieldEventLoop>(std::move(all),actors.get(),&map,appearanceObservers);record("InitEventInfoAndObservers");
    appearanceObservers=loop->appearanceObservers();fieldScene.fbd0=0;work.autoSavePending=false;
    if(reload) {battleOpeningStage.reset();fieldSceneReleased=false;}
    banks.system5=0;banks.system6=1;banks.system7=0;mapId=request[0];lastLoad=request;++mapGeneration;record("LoadMap.complete");
}
void FieldStoryRuntime::enterLoadedGame(const std::array<std::int32_t,6>& request,bool resumeActors) {
    if(request[5]!=0) throw Unsupported("A saved game loads its map without the reload flag");
    if(!scene.eventMode || !scene.mapChange || !scene.scriptButtons || fieldMenu.active() || fieldShop || pendingService || retainedBoundary)
        throw Unsupported("Saved-game load requires an idle field runtime");
    // UpdateMode's family change runs InitInit; ModeInit 0x10001 then clears the
    // scratch banks, loads the saved map and sets variable 0:[0x27] to 1.
    scene.mapChange->load=request;
    auto& mode=*scene.eventMode;mode.next=resumeActors?0x10002:0x10001;mode.nextParameter=0;
    const auto old=mode.current;fieldUpdateMode(mode,modeWork,banks,constants_);
    if((std::uint32_t(old)^std::uint32_t(mode.current))>65535) {record("UpdateMode.InitInit");initInit();}
    loadingSavedGame_=true;
    try {transition();} catch(...) {loadingSavedGame_=false;throw;}
    loadingSavedGame_=false;resources.palette.controllers.sync();
}
void FieldStoryRuntime::transition() {
    if(!scene.eventMode || (scene.eventMode->next!=0x10000 && scene.eventMode->next!=0x10003 &&
        !(loadingSavedGame_ && (scene.eventMode->next==0x10001||scene.eventMode->next==0x10002))) || !scene.mapChange || !scene.mapChange->load)
        throw Unsupported("Unowned field scene transition");
    const auto request=*scene.mapChange->load;
    auto& mode=*scene.eventMode;
    scene.scriptButtons->fill({});record("ModeInit.ReleaseScriptButton");
    if(mode.current==0x10003) {banks.resetForReload();record("MapReloadReset");}
    else if(mode.current==0x10001||mode.current==0x10002) {banks.resetForLoad();record("MapLoadReset");}
    else {banks.resetForMapSelect();record("MapSelectReset");}
    battleAllocationTags.set(4);loadMap(request);battleAllocationTags.restore();
    if(mode.current==0x10002)scene.nextFrameTriggers.push_back({0x1f,0}); // Original ModeInit continue.
    scene.mapChange->continuePending=false;work.noEventStart=false;banks.setVariable(0,constants_.u8(0x27),mode.current&65535);
    scene.fade={};scene.bgmFade=FieldBgmFade{};work.previousMap=-1;
    if(fieldScene.mainWidget) {
        fieldScene.mainWidget->active=false;
        fieldScene.mainWidget->resultType=fieldScene.mainWidget->resultItem=fieldScene.mainWidget->resultParam=0;
        fieldScene.slidePad->workA2[0]=fieldScene.slidePad->workA2[2]=0;
        fieldScene.system20->active=fieldScene.system20->visible=false;fieldScene.system20->alpha=0;
        fieldScene.system443->active=fieldScene.system443->visible=false;fieldScene.system443->alpha=0;
        fieldScene.fc10=10;record("ResetSystemMenuButtonState5");
    }
    mode.next=0x20000;mode.nextParameter=0;scene.mapChange->load.reset();record("ModeInit.complete");
}
void FieldStoryRuntime::movePlayer(unsigned slot,bool dash,bool safeShortWalk) {
    auto& a=actors->at(slot);auto& animation=characterAnimations[slot].clock;
    const auto read=[&]{return FieldControlActor{a[A::elapsed],a[A::duration],a[A::action],a[A::speed],a[A::normalSpeed],unsigned(a[A::facing])};};
    auto control=read();FieldControlContext context;
    context.foregroundEvents=banks.system5.value_or(0);context.mapAge=std::int32_t(fieldScene.fbd0);
    context.syncEvent=loop->synchronousActive();context.eventFlags=std::uint32_t(scene.eventMode->current);
    context.previousEventFlags=std::uint32_t(scene.eventMode->next);context.keys=scene.heldKeys.value_or(0);
    if(fieldScene.slidePad && (banks.system5.value_or(0)>0 || banks.system7.value_or(0)>0))fieldScene.slidePad->workA2[0]=fieldScene.slidePad->workA2[2]=0;
    const auto events=[this](FieldCell cell){return fieldAppearingEventAt(local,actors->collision(map,chipAttributes),cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});};
    const auto trigger=[this](const FieldTrigger& t){if(scene.nextFrameTriggers.size()<32)scene.nextFrameTriggers.push_back(t);};
    FieldControlServices services;
    services.passFlags=[&](unsigned directions) {
        unsigned raw=directions;const auto collision=actors->collision(map,chipAttributes);
        for(unsigned direction=0;direction<4;++direction)if(directions&(1U<<direction))
            if(fieldMovePass(map,chipAttributes,collision,slot,0,direction,events)!=FieldPass::open)raw|=16U<<direction;
        const auto allowed=loop->commonResult(constants_.sbe16(0x0c)|constants_.u8(0x1c),banks,scene);
        return fieldControlPassFlags(raw,unsigned(allowed));
    };
    services.random=[this](unsigned count){if(!count)throw Unsupported("Player direction selection requires a nonzero RNG bound");++randomDraws;return int((random_()&0x7fffffffU)%count);};
    services.command=[&](int command) {
        a[A::speed]=control.speed;a[A::normalSpeed]=control.normalSpeed;
        fieldActorKeyboardCommand(a,animation,command,constants_,types_);
        if(command>=0 && command<4) {
            // Decide the speed when a tile is accepted. Keep the motor, its
            // collision checks and the move-end event on their normal paths.
            if(dash)a[A::duration]=(a[A::duration]+1)/2;
            if(fieldScene.slidePad)fieldScene.slidePad->workA2[2]=1;
        }
        control=read();
    };
    services.activeHit=[&]{if(const auto hit=fieldActiveHit(map,chipAttributes,actors->collision(map,chipAttributes),slot,0,events))trigger(*hit);};
    services.moveAction=[&]{a[A::speed]=control.speed;a[A::normalSpeed]=control.normalSpeed;fieldActorMotor(a,animation,map,chipAttributes,types_,safeShortWalk);control=read();};
    services.moveEnd=[&]{trigger({0x13,0});if(scene.mapChange)scene.mapChange->continueSource=true;};
    fieldKeyboardStep(control,playerControl,context,services);
}
FieldEventSelection FieldStoryRuntime::playerSelection()const {
    const auto& player=actors->at(0);
    const auto collision=actors->collision(map,chipAttributes);
    return fieldSelectEvent(map,chipAttributes,collision,0,unsigned(player[A::moveDirection]),
        [&](FieldCell cell){return fieldAppearingEventAt(local,collision,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});});
}
bool FieldStoryRuntime::fieldInteractionAvailable()const {
    if(!canOpenFieldMenu())return false;
    const auto& player=actors->at(0);
    auto triggers=fieldRangeTriggers(local,banks,player[A::layer],player[A::x],player[A::y],false,true);
    triggers.erase(std::remove_if(triggers.begin(),triggers.end(),[](const auto& t){return t.type!=0x1d;}),triggers.end());
    if(player[A::action]==1){
        const auto hit=playerSelection();
        if(hit.trigger)triggers.push_back(*hit.trigger);
    }
    for(std::size_t i=0;i<local.size();++i){
        const auto& event=local[i];
        if((event.header[8]==1||event.header[8]==8)&&fieldEventStarts(local,i,banks,triggers,loop->eventActive(event.id())))
            return true;
    }
    return false;
}
void FieldStoryRuntime::finishPlayerInput(bool selectPressed) {
    auto& player=actors->at(0);
    const auto moving=player[A::action]>=0 && player[A::action]<9 && ((1U<<player[A::action])&0x196)!=0;
    if(scene.eventMode->current!=0x20000 || scene.eventMode->current!=scene.eventMode->next ||
        player[A::state]==4 || (moving && player[A::elapsed]<player[A::duration]) || loop->synchronousActive())return;
    if(playerControl.moveEnded) {
        if(player[A::flags]&0x40){
            const auto cell=fieldCellCollision(map,chipAttributes,unsigned(player[A::layer]),player[A::x],player[A::y]);
            if(fieldFloorDamageDue(player[A::flags],cell.effects,*scene.partyMembers)){
                if(legacyBoundaryValidation_==fieldDamageFloorLegacyBoundary)throw Unsupported(fieldDamageFloorLegacyBoundary);
                damageFieldFloor(*scene.partyMembers,constants_.u8(0x84),[this](int id){
                    scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};
                });
                record("MovePlayer.DamagedFloor");
            }
        }
        const bool disease=loop->commonResult(constants_.sbe16(0x0c)|constants_.u8(0x21),banks,scene)==1;
        const int steps=banks.variable(0,constants_.u8(0x2f)),period=constants_.u8(0x85);
        if(disease){
            if(!scene.partyMembers)throw Unsupported("Walking Poison requires persistent party ownership");
            if(fieldPoisonDue(steps,std::uint8_t(period),*scene.partyMembers)){
                if(legacyBoundaryValidation_=="Live walking poison damage is not integrated")throw Unsupported(legacyBoundaryValidation_);
                damageFieldPoison(*scene.partyMembers,constants_.u8(0x83),[this](int id){scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};});
                // Original GameClass+169c8 requests a draw; PC already paints every tick.
                record("MovePlayer.DamagedPoison");
            }
        }
    }
    if(player[A::action]==1 && selectPressed) {
        const auto hit=playerSelection();
        if(hit.trigger && scene.nextFrameTriggers.size()<32)scene.nextFrameTriggers.push_back(*hit.trigger);
        if(hit.look){auto& actor=actors->at(hit.look->actor);actor[A::previousLook]=int(hit.look->previous);actor[A::look]=int(hit.look->direction);}
    }
}
void FieldStoryRuntime::moveAutomatic(unsigned slot) {
    auto& owner=actors->at(slot);auto a=owner;auto clock=characterAnimations.at(slot).clock;
    const int maximumFrequency=int(constants_.u8(0x40))-1;
    if(legacyBoundaryValidation_==fieldAutoLegacyBoundary && !loop->eventActive(a[A::id]) && fieldAutoSelectsDirection(a,maximumFrequency))
        throw Unsupported(fieldAutoLegacyBoundary);
    const auto collision=[&] {
        auto snapshot=actors->collision(map,chipAttributes);auto& current=snapshot.at(slot);
        current.cell={a[A::layer],a[A::x],a[A::y]};current.flags=std::uint32_t(a[A::flags]);
        current.action=a[A::action];current.elapsed=a[A::elapsed];current.duration=a[A::duration];
        current.facing=unsigned(a[A::facing]);current.lookDirection=unsigned(a[A::look]);
        current.after=fieldActorDestination(a,map,chipAttributes);return snapshot;
    };
    FieldAutoServices services;
    services.eventActive=[this](int id){return loop->eventActive(id);};
    services.passFlags=[&] {
        std::optional<FieldActorRect> rectangle;
        if(a[A::pattern]==2) {
            if(a[A::eventIndex]<0 || std::size_t(a[A::eventIndex])>=local.size()) throw Unsupported("Automatic actor has no event-index rectangle");
            const auto& h=local[std::size_t(a[A::eventIndex])].header;
            rectangle=FieldActorRect{h[2],h[3],h[4],h[5]};
        }
        const auto snapshot=collision();
        const auto events=[&](FieldCell cell){return fieldAppearingEventAt(local,snapshot,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});};
        return fieldActorPassFlags(map,a,{a[A::layer],a[A::x],a[A::y]},15,rectangle,[&](unsigned d){return fieldMovePass(map,chipAttributes,snapshot,slot,0,d,events);});
    };
    services.random=[this](unsigned bound){if(!bound)throw Unsupported("Automatic actor requires nonzero RNG bound");++randomDraws;return int((random_()&0x7fffffffU)%bound);};
    services.command=[&](int command){fieldAutoActorCommand(a,clock,command,constants_,types_);};
    services.passiveHit=[&](unsigned direction) {
        const auto snapshot=collision();
        const auto events=[&](FieldCell cell){return fieldAppearingEventAt(local,snapshot,cell,[this](const FieldEvent& e){return fieldEventAppears(e,banks);});};
        if(const auto hit=fieldPassiveHit(map,chipAttributes,snapshot,slot,0,direction,events)) {
            if(scene.nextFrameTriggers.size()<32)scene.nextFrameTriggers.push_back(*hit);
            else record("SetTriggerPassiveHit.full");
        }
    };
    services.motor=[&]{fieldActorMotor(a,clock,map,chipAttributes,types_);};
    fieldAutoStep(a,maximumFrequency,services);
    owner=a;characterAnimations[slot].clock=clock;
}
void FieldStoryRuntime::moveActors(bool dash,bool safeShortWalk) {
    playerControl.moveEnded=false;if(scene.mapChange)scene.mapChange->continueSource=false;
    const auto command=[&](A& a,FieldActorAnimationState& clock,int cmd) {
        if(cmd==0x90) fieldActorKeyboardCommand(a,clock,cmd,constants_,types_);
        else fieldAppearanceCommand(a,cmd,constants_,types_,[&](unsigned,int seq,unsigned rate,bool preserve){clock.select(seq,rate,preserve);});
    };
    for(unsigned i=0;i<64;++i) {
        auto& owner=actors->at(i);if(!(owner[A::flags]&0x800)) continue;
        if(owner[A::state]==4) {
            const auto trigger=actorCommands_->tick(i);
            if(trigger && scene.nextFrameTriggers.size()<32) scene.nextFrameTriggers.push_back(*trigger);
            continue;
        }
        if(owner[A::state]==3){
            if(legacyWalkingValidation_ && owner[A::elapsed]>=owner[A::duration] && banks.system5.value_or(0)<=0 &&
                !loop->synchronousActive() && scene.eventMode->current==scene.eventMode->next && (scene.heldKeys.value_or(0)&0xf0000))
                throw Unsupported("Live player input movement is not integrated");
            movePlayer(i,dash,safeShortWalk);continue;
        }
        if(owner[A::state]==2 && (owner[A::pattern]&~1)==2) {moveAutomatic(i);continue;}
        auto a=owner;auto clock=characterAnimations[i].clock;
        switch(a[A::state]) {
        case 1:
            if(a[A::elapsed]>=a[A::duration]) throw Unsupported("Actor wait-state return requires full state service");
            break;
        case 2: {
            const bool active=loop->eventActive(a[A::id]);
            const bool moving=a[A::action]>=0 && a[A::action]<9 && ((1U<<a[A::action])&0x196)!=0;
            if(active) {if(!(moving && a[A::elapsed]<a[A::duration])) command(a,clock,0x90);}
            else if(a[A::elapsed]>=a[A::duration]) {
                command(a,clock,a[A::pattern]==1?0x45:0xb);
            }
            break;
        }
        case 5:break;
        default:continue; // Original switch has no action for other state values.
        }
        fieldActorMotor(a,clock,map,chipAttributes,types_);
        owner=a;characterAnimations[i].clock=clock;
        if(a[A::state]==3 && a[A::action]==2 && a[A::elapsed]==a[A::duration] && scene.nextFrameTriggers.size()<32)
            scene.nextFrameTriggers.push_back({0x13,0});
    }
    const auto& player=actors->at(0);
    banks.controlMotion=FieldControlMotion{player[A::id],player[A::elapsed],player[A::duration],false};
}
void FieldStoryRuntime::moveView() {
    if(lookActorSlot<0 || lookActorSlot>=64) throw Unsupported("Look actor slot outside registry");
    const auto& look=actors->at(std::size_t(lookActorSlot));
    for(std::size_t i=0;i<scroll.size();++i) {
        const auto& layer=map.layers.at(i);
        const std::array<int,2> base{
            fieldCameraPosition(map.start.width,640,look[A::pixelX],look[A::offsetX],layer.scrollX,map.clampCamera,map.optionDc34),
            fieldCameraPosition(map.start.height,384,look[A::pixelY],look[A::offsetY],layer.scrollY,map.clampCamera,map.optionDc34)};
        fieldScrollStep(scroll[i],base,{map.start.width,map.start.height},(work.shake[2]&1)!=0,{work.shake[6],work.shake[7]});
    }
    if(farAnimations[0] && farAnimations[0]->data)
        fieldFarScroll(work.farWork,int(farAnimations[0]->data->sequences.size()),constants_.u8(0x98),
            {map.start.width,map.start.height},scroll.at(0).base,scroll.at(0).previousPresented);
    // A bound far animation remains the same controller allocated at InitFar.
    for(auto& far:farAnimations) if(far && far->data) far->clock.advance();
    if(background && background->data) {
        auto& bg=work.background;
        const int width=map.start.width*32,height=map.start.height*32;
        bg[6]=(bg[6]+width-bg[0])%width;
        bg[7]=(bg[7]+height-bg[1])%height;
        background->clock.advance();
    }
}
bool FieldStoryRuntime::canOpenFieldMenu()const {
    if(!(scene.appFlags&1U) || retainedBoundary || pendingService || battleGame.current!=3 || !actors || !loop || !scene.eventMode || fieldMenu.active() || fieldShop)return false;
    const auto& mode=*scene.eventMode;const auto& player=actors->at(0);
    const bool moving=player[A::action]>=0 && player[A::action]<9 && ((1U<<player[A::action])&0x196)!=0;
    return mode.current==0x20000 && mode.next==mode.current && player[A::state]!=4 &&
        (!moving || player[A::elapsed]>=player[A::duration]) && !loop->synchronousActive() &&
        !scene.message.active() && !scene.nameInput.active && !scene.helpInput.active && !scene.fade.state &&
        banks.system5.value_or(0)<=0;
}
bool FieldStoryRuntime::canUseFieldTeleport()const {
    if(battleGame.current!=3||!banks.map||!banks.map->flags[1]||!scene.dungeon)return false;
    const int destination=scene.dungeon->at(0);
    return destination>=0&&std::any_of(index_.begin(),index_.end(),[&](const auto& entry){return entry.mapId==destination;});
}
void FieldStoryRuntime::setAssists(int encounters,int text) {
    if(encounters<0||encounters>2||text<0||text>2)throw Unsupported("Invalid assist setting");
    assists.encounters=encounters;assists.text=text;
    if(encounters||text)assists.used=true;
}
bool FieldStoryRuntime::fieldSavePoint() {
    return loop->commonResult(constants_.sbe16(0x0c)|constants_.u8(0x1d),banks,scene)==1;
}
void FieldStoryRuntime::allowFieldSave() {
    const bool here=fieldSavePoint();
    fieldMenu.saveBoost=!here&&battlePersistent.boosts.on(StoryBoosts::saveAnywhere);
    fieldMenu.saveAllowed=here||fieldMenu.saveBoost;
}
bool FieldStoryRuntime::canGiveBoostGift()const {
    return battleGame.current==3&&scene.partyMembers&&banks.inventory&&scene.money&&(canOpenFieldMenu()||fieldMenu.active());
}
void FieldStoryRuntime::setBoost(int id,int value) {
    if(!StoryBoosts::valid(id,value))throw Unsupported("Invalid boost setting");
    auto& game=battlePersistent;
    if(id<StoryBoosts::settingCount) {
        game.boosts.values[std::size_t(id)]=value;
        if(!game.boosts.original())assists.used=true;
        if(id==StoryBoosts::saveAnywhere&&fieldMenu.active())allowFieldSave();
        return;
    }
    if(!canGiveBoostGift())throw Unsupported("A gift needs the field or its menu.");
    assists.used=true;
    if(id==StoryBoosts::giftRestore)restoreParty();
    else if(id==StoryBoosts::giftItems) {
        // What the party uses up: medicine, tents and throwing weapons.
        for(const auto& [item,record]:game.items) {
            const auto v=record.view();const auto use=v.u16(0x20);const auto type=v.u8(0x10);
            if(item>=635)continue; // the game's own debug items
            if(type==15||(type==0&&((use&0x14U)==0x14U||use==0x838U)))
                addEquipmentInventoryItem(*banks.inventory,game,item,99);
        }
    }else if(id==StoryBoosts::giftGil)scene.money->add(99999999);
    else if(id==StoryBoosts::giftJobs)game.learnedJobs|=0x7fffeU; // Jobless to Magus; a side's own jobs still show only for it.
    else if(id==StoryBoosts::giftJobPoints) {
        for(const int member:scene.partyMembers->ids())if(member>=0) {
            auto m=game.members.at(member).view();if(m.u8(0xbc)&1U)m.put32(0xc0,std::uint32_t(std::max(99,m.i32(0xc0))));
        }
    }
}
void FieldStoryRuntime::restoreParty() {
    for(const int member:scene.partyMembers->ids())if(member>=0) {
        auto m=battlePersistent.members.at(member).view();
        m.put32(0x118,m.u32(0x1f0));m.put32(0x11c,m.u32(0x1f4));m.put32(0x120,0);
    }
    if(fieldMenu.active())fieldMenu.reloadModels(root_,scene.partyMembers->ids(),battlePersistent,memberTables);
}
void FieldStoryRuntime::shareBoostRewards() {
    // Reserve members get what one active member gets.
    const auto v=battle.view();const int exp=v.i32(0x7e04),ap=v.i32(0x7e0c);
    for(int slot=int(battlePartySlotCount);slot<8;++slot) {
        const int id=party_.groups.at(party_.active).at(std::size_t(slot));
        if(id<0||!battlePersistent.members.count(id)||(battlePersistent.members.at(id).view().u32(0x120)&0xc0U))continue;
        if(exp>0) {
            addBattleMemberExp(battlePersistent,party_,memberTables,slot,exp);
            levelUpBattleMember(battlePersistent,party_,memberTables,slot,[this](auto& m){refreshBattleMember(battlePersistent,m,memberTables);});
        }
        if(ap>0&&canBattleMemberReceiveAp(battlePersistent.members.at(id).view(),memberTables))
            addBattleMemberAp(battlePersistent,party_,memberTables,slot,ap);
    }
    battlePersistent.learnedEntryCount=0;battlePersistent.learnedEntries.clear();
}
void FieldStoryRuntime::startDebugEncounter(int formationId,int backgroundId) {
    if(!debugProfile||!canOpenFieldMenu())
        throw Unsupported("An encounter needs an idle debug field.");
    const int bank=banks.variable(5,0);
    if(formationId<0||backgroundId<0||bank<0)throw Unsupported("Invalid encounter selection.");
    const auto record=formation(*Bytes::shared(root_/"form.bin"),unsigned(bank),unsigned(formationId));
    if(!record.found||record.enemyIds.empty())
        throw Unsupported("This formation has no enemy records in the current bank.");
    std::array<std::int32_t,10> work{};
    const auto fieldBgm=scene.currentMapBgm.value_or(17);
    fieldScriptEncounter(battle,{formationId,backgroundId,0,0,31,fieldBgm,1},banks,constants_,bank,
        battlePartySlotCount,scene.formationSource,work);
    scene.eventMode->next=0x40000;scene.eventMode->nextParameter=0;
}
void FieldStoryRuntime::requestFieldMenu(bool items,bool magic,bool equipment,bool automatic) {
    if(!canOpenFieldMenu())throw Unsupported("Field menu requires an idle controllable field");
    fieldItemsRequested_=items;fieldMagicRequested_=magic;fieldEquipmentRequested_=equipment;fieldEquipmentAutoRequested_=automatic;
    scene.eventMode->next=0x30000;scene.eventMode->nextParameter=0;
}
void FieldStoryRuntime::requestFieldSystemMenu(int soundtrack) {
    if(soundtrack<0||soundtrack>1)throw Unsupported("Unknown menu soundtrack preference");
    requestFieldMenu();systemMenusAdopted=true;fieldSystemRequested_=true;fieldSystemSoundtrack_=soundtrack;
}
void FieldStoryRuntime::requestFieldFormationMenu(int soundtrack) {
    requestFieldSystemMenu(soundtrack);formationMenusAdopted=true;fieldFormationRequested_=true;
}
void FieldStoryRuntime::requestFieldAbilityMenu(int soundtrack) {
    requestFieldFormationMenu(soundtrack);abilityMenuAdopted=true;fieldAbilityRequested_=true;
}
void FieldStoryRuntime::requestFieldJobMenu(int soundtrack) {
    requestFieldAbilityMenu(soundtrack);jobMenuAdopted=true;fieldJobRequested_=true;
}
void FieldStoryRuntime::requestFieldRestMenu(int soundtrack) {
    requestFieldJobMenu(soundtrack);fieldRestRequested_=true;
}
bool FieldStoryRuntime::chapterGateVisible()const {
    return !legacyChapterGate_&&mapId==9&&scene.connect&&scene.connect->scenario==0&&scene.connect->type==0&&
        scene.eventMode&&scene.eventMode->current==0x50001&&
        ((scene.connect->current==2&&scene.connect->next!=0xb)||scene.connect->current==7);
}
bool FieldStoryRuntime::chapterGateSaving()const {
    return chapterGateVisible()&&scene.connect->current==7&&scene.connect->next==2;
}
std::string FieldStoryRuntime::chapterGateSaveNotice() {
    auto text=fieldSystemMessage(0x213);
    if(const auto p=text.find("%s");p!=std::string::npos)text.replace(p,2,fieldSystemMessage(0x219+scene.connect->scenario));
    return text;
}
void FieldStoryRuntime::enterTitleScene() {
    // ChangeMainFunc to TitleScene after a wipe to main function 1: the field scene ends here and
    // the host shows its title (the session's state is discarded, as when the original returns).
    resources.palette.controllers.sync();record("FieldScene.PaletteSync");
    scene.soundEffectReservation=FieldSoundEffectReservation{0,2,true,false};record("ChangeMainFunc.ReserveSE0");
    scene.secondarySoundEffectReservation=FieldSoundEffectReservation{0,2,true,false};record("ChangeMainFunc.ReserveSE2_0");
    endFieldScene();
    battleGame.previous=battleGame.current;battleGame.current=1;battleGame.requested=1;battleGame.requestFlag=0;
    record("ChangeMainFunc.Title");
}
std::string FieldStoryRuntime::clearSavePrompt() {
    if(!clearSave||clearSave->state==1)return {};
    if(clearSave->state==0x34)return fieldSystemMessage(0x1a4);
    // 0x1a3 names the cleared story through user message 0 (CreateStoryTitleAll of the current
    // story); the chapter name of system message 0x219 + story stands in for it here.
    auto text=fieldSystemMessage(0x1a3);
    const std::string title=banks.story?fieldSystemMessage(0x219+*banks.story):std::string();
    if(const auto p=text.find("<usm0>");p!=std::string::npos)text.replace(p,6,title);
    return text;
}
void FieldStoryRuntime::advanceClearSave(std::uint32_t pressed) {
    auto& c=*clearSave;
    if(c.state==1)return; // The host save page and its result own this state.
    if(pressed&0xa0000U)c.selection=1-c.selection;
    const bool yes=(pressed&0x100000U)&&c.selection==0,no=((pressed&0x100000U)&&c.selection==1)||(pressed&0x400000U);
    if(!yes&&!no)return;
    scene.soundEffectReservation=FieldSoundEffectReservation{1,2,true,false};
    if(c.state==0) {
        // State 0x32: yes opens the slot list (state 1), no asks 0x1a4 (state 0x34).
        if(yes){c.state=1;c.selection=0;saveSceneOpen_=true;menuHostAction=FieldMenuHostAction::save;record("ClearSave.slots");}
        else {c.state=0x34;c.selection=0;record("ClearSave.titlePrompt");}
        return;
    }
    // State 0x34: yes wipes to TitleScene (GameClass+0x17630 = 1); no asks 0x1a3 again.
    if(yes){clearSave.reset();record("ClearSave.title");enterTitleScene();}
    else {c.state=0;c.selection=0;record("ClearSave.prompt");}
}
// DrawWorldMap's actor icons: the player (icon 0xa5) and vehicles 1 and 2 (icons 167 and 166,
// DAT_0041a0a0) whose enable byte (0x128+i), flag (0x126+i) and shown character (event 0x127+i) hold.
FieldWorldMap FieldStoryRuntime::makeWorldMap()const {
    if(!actors)throw Unsupported("World map requires field actors");
    auto view=fieldWorldMap(local,[this](const FieldEvent& e){return fieldEventAppears(e,banks);},
        [this](const FieldEvent& e)->std::optional<std::array<int,2>>{
            const auto slot=actors->find(e.id());if(!slot)return std::nullopt;
            const auto cell=fieldActorDestination(actors->at(*slot),map,chipAttributes);
            return std::array<int,2>{cell.x,cell.y};
        },{map.start.width,map.start.height},loadFieldImage(root_,"sys_etc_img",0,0).pixels);
    view.frames=unsigned(modeWork.fieldFrames);
    refreshWorldMapIcons(view);
    return view;
}
void FieldStoryRuntime::refreshWorldMapIcons(FieldWorldMap& m)const {
    using A=FieldActor;
    const auto& player=actors->at(0);m.player={player[A::x],player[A::y]};
    m.vehicles.clear();
    static constexpr std::array<int,5> icons{-1,167,166,-1,-1};
    for(int i=1;i<=2;++i) {
        if(!constants_.u8(0x128+unsigned(i))||!banks.flag(0,constants_.u8(0x126)+i))continue;
        const auto slot=actors->find(constants_.u8(0x127)+i);if(!slot)continue;
        const auto& a=actors->at(*slot);if((a[A::flags]&0xc00)!=0xc00)continue;
        m.vehicles.push_back({icons[std::size_t(i)],a[A::x],a[A::y]});
    }
}
std::string FieldStoryRuntime::worldMapText(int message) {
    if(message<0||std::size_t(message)>=storyMessages_.records.size())throw Unsupported("World map place name outside the story messages");
    return parseStoryText(storyMessages_.records[std::size_t(message)].text,names);
}
std::string FieldStoryRuntime::worldMapLabel(int id) {return fieldSystemMessage(id);}
void FieldStoryRuntime::clearSaveResult(bool saved) {
    if(!clearSaveAwaitingResult())throw Unsupported("Clear-save result without an open clear-save page");
    // Saved: "Save complete." then EndSaveScene; the field resumes at mode 0x31000.
    // Cancelled: SaveSceneExec asks 0x1a4 (state 0x34).
    if(saved){clearSave.reset();record("ClearSave.end");}
    else {clearSave->state=0x34;clearSave->selection=0;clearSave->awaitingResult=false;record("ClearSave.titlePrompt");}
}
bool FieldStoryRuntime::menuHostReady()const {
    if(menuHostAction==FieldMenuHostAction::save)return saveSceneOpen_||chapterGateSaving()||(fieldMenu.active()&&fieldMenu.state.view().i32(0x10)==10);
    return menuHostAction==FieldMenuHostAction::quickSave&&canOpenFieldMenu();
}
bool FieldStoryRuntime::battleMenuPointable()const {
    if(battleGame.current!=4||!battleInitTail.completed)return false;
    const auto v=battle.view();return v.i32(0x6de8)==2&&v.i32(0x6dfc)==2&&v.u8(0x6e0d);
}
void FieldStoryRuntime::pointBattleMenu(int list,int row,bool pick) {
    if(!battleMenuPointable())throw Unsupported("Battle pointer has no open command menu");
    if(list<0||list>8||row<0)throw Unsupported("Battle pointer row");
    if(battlePointer_&&battlePointer_->pick&&!pick)return; // A lift waiting for its frame outlasts a later hover.
    battlePointer_=BattlePointer{list,row,pick};
}
void FieldStoryRuntime::acknowledgeMenuHostAction(FieldMenuHostAction action) {
    if(action==FieldMenuHostAction::none||action!=menuHostAction||!menuHostReady())throw Unsupported("Menu host acknowledgement has no matching request");
    menuHostAction=FieldMenuHostAction::none;saveSceneOpen_=false;
    if(clearSave&&clearSave->state==1)clearSave->awaitingResult=true;
}
void FieldStoryRuntime::releaseBattleActorWaitEffect(unsigned slot) {
    auto actor=battle.actor(slot);
    const auto handle=actor.u64(0x188);
    if(!handle)return;
    auto& effects=*scene.effects;
    if(handle>effects.controllers.size())throw Unsupported("Invalid battle wait-effect controller");
    const int id=int(handle-1);
    const auto& controller=effects.controllers.at(id);
    if(!battleEffects.bindings.count(id)||!controller.releaseProtected||
       std::uint64_t(controller.base+1)!=actor.u64(0x648))
        throw Unsupported("Battle wait effect requires its original actor owner");
    battleEffects.release(id,effects,resources);actor.put64(0x188,0);
}
// BattleClass::SetBtlBgEffect / FreeBtlBgEffect (libjniproxy.so_new.c:85324): slot k is BC+0x28+8k.
// BattleMain runs slots 0 and 1 itself and BattleSceneInit clears them; later slots are refused.
void FieldStoryRuntime::freeBattleBackgroundEffect(unsigned slot) {
    if(slot>1)throw Unsupported("Battle background effect slot beyond the two BattleMain runs");
    auto v=battle.view();const auto handle=v.u64(0x28+8*slot);
    if(!handle)return;
    auto& effects=*scene.effects;
    if(handle>effects.controllers.size())throw Unsupported("Invalid battle background effect controller");
    const int id=int(handle-1);
    // Byte 0x1c is cleared; the controller is finalized only while still in use.
    const auto& used=effects.controllerPool.used;
    if(std::find(used.begin(),used.end(),id)!=used.end()) {
        if(!battleEffects.bindings.count(id))throw Unsupported("Battle background effect has no effect owner");
        battleEffects.release(id,effects,resources);
    }
    v.put64(0x28+8*slot,0);
}
void FieldStoryRuntime::setBattleBackgroundEffect(unsigned slot,unsigned bank,int entry,unsigned variant) {
    freeBattleBackgroundEffect(slot);
    auto& effects=*scene.effects;
    // EffectPlay(bank, entry, no base, no target, variant, draw order 0 for slot 0 else 7, no weapon).
    const int id=battleEffects.play(root_,effects,resources,battle,battlePersistent,battleModels,
        int(bank),entry,-1,-1,int(variant),slot?7:0,-1);
    if(id<0)return;
    battleEffects.bindings.at(id).managerExec=false; // byte 0x19 = 0
    effects.controllers.at(id).releaseProtected=true; // byte 0x1c = 1
    battle.view().put64(0x28+8*slot,std::uint64_t(id)+1);
}
void FieldStoryRuntime::clearBattleActorWaitEffect(unsigned slot) {
    releaseBattleActorWaitEffect(slot);
    auto actor=battle.actor(slot);
    actor.put64(0x190,0);actor.put32(0x198,0);
}
void FieldStoryRuntime::hideBattleActorStatus(unsigned slot) {
    releaseBattleActorWaitEffect(slot);hideBattleStatusDisplay(battle.actor(slot));
}
bool FieldStoryRuntime::executeBattleScript() {
    BattleScriptVisualServices visuals;visuals.actorFields=true;visuals.scriptedRevival=isMegaRaiseScriptFrame(battle,battleScene.script);visuals.scriptedPhysical=battlePhysicalScriptFrame(battle,battleScene.script);visuals.scriptedStrikes=battleStrikeScriptFrame(battle,battleScene.script);visuals.boostJump=battleBoostJumpScriptFrame(battle,battleScene.script);
    if(!battleScriptClearCommandLegacyBoundary(legacyBoundaryValidation_))
        visuals.clearWaitEffect=[this](unsigned slot){clearBattleActorWaitEffect(slot);};
    visuals.dragoonJump=battleDragoonJumpScriptFrame(battle,battleScene.script);
    visuals.sharedAction=battleSharedActionScriptFrame(battle,battleScene.script);
    visuals.shake=!battleScriptMoveLegacyBoundary(legacyBoundaryValidation_);
    visuals.impact=!battleScriptImpactLegacyBoundary(legacyBoundaryValidation_);
    if(!battleScriptDeathEndLegacyBoundary(legacyBoundaryValidation_))
        visuals.finishScriptedDeath=[this](unsigned slot){killBattleActor(slot,false);};
    visuals.castPayloads=!battleScriptCastLegacyBoundary(legacyBoundaryValidation_);
    visuals.sceneCast=!battleScriptSceneCastLegacyBoundary(legacyBoundaryValidation_);
    visuals.normalMagic=!battleScriptNormalMagicLegacyBoundary(legacyBoundaryValidation_);
    visuals.scenePhysical=visuals.normalMagic; // Same archived stop text.
    visuals.sceneModifiers=!battleScriptSceneModifierLegacyBoundary(legacyBoundaryValidation_);
    visuals.actorVariables=!battleScriptActorVariableLegacyBoundary(legacyBoundaryValidation_);
    visuals.bottomMessageWait=!battleScriptBottomWaitLegacyBoundary(legacyBoundaryValidation_);
    if(!battleScriptBottomMessageLegacyBoundary(legacyBoundaryValidation_)) {
        visuals.bottomMessage=[this](int id){
            startBattleBottomMessage(battle,battleScene.bottomMessageLines,battleScriptMessageText(id));
        };
        visuals.closeBottomMessage=[this]{endBattleBottomMessage(battle,battleScene.bottomMessageLines);};
    }
    visuals.statusBits=!battleScriptStatusBitsLegacyBoundary(legacyBoundaryValidation_);
    if(!battleScriptEventStartLegacyBoundary(legacyBoundaryValidation_)) {
        visuals.showActors=[this](int selected,unsigned selector,bool shown){setBattleScriptActorsShown(battle,selected,selector,shown,battleModels);};
        visuals.eventStart=[this](int selected,unsigned selector,bool on){
            setBattleScriptEventStart(battle,selected,selector,on,false,{[this](unsigned slot){setBattleActorWaitAnimation(slot);}});};
    }
    if(!battleScriptEventReviveLegacyBoundary(legacyBoundaryValidation_)) {
        visuals.eventStartRevive=[this](int selected,unsigned selector){
            setBattleScriptEventStart(battle,selected,selector,true,true,{
                [this](unsigned slot){setBattleActorWaitAnimation(slot);},
                [this](unsigned slot){refreshBattlePlayerModel(slot);},
                [this](unsigned slot){setBattleStatusPalette(battleModels.at(slot),battle.actor(slot),resources.palette.controllers,retainStaticCursePalette());}});
        };
    }
    visuals.genericTargets=legacyBoundaryValidation_.find("Native BSC_SetTarget mode ")==std::string::npos;
    visuals.cursorEnemyTarget=[this]()->std::optional<unsigned>{const auto ids=battleTargetIDs(battle,battlePartySlotCount,4,4,battleModels);return !ids.empty()&&ids.front()>=0?std::optional<unsigned>(unsigned(ids.front())):std::nullopt;};
    if(legacyBoundaryValidation_.find("pc=142862 opcode=104 ")!=std::string::npos)visuals.dragoonJump=0;
    visuals.backgroundFade=[this](int color,unsigned strength,unsigned frames,bool reverse){
        setBattleScriptBackgroundFade(battle,resources.palette.controllers,color,strength,frames,reverse);
    };
    visuals.commandChange=[this,dragoon=visuals.dragoonJump,boost=visuals.boostJump](int k,unsigned command){BattleCommandCommitServices commit;
        commit.clearWaitEffect=[this](unsigned slot){clearBattleActorWaitEffect(slot);};
        commit.waitAnimation=[this](unsigned slot){setBattleActorWaitAnimation(slot);};
        if(dragoon)return transferBattleDragoonJumpCommand(battle,battlePersistent,k,command,commit);
        if(boost)return transferBattleBoostJumpCommand(battle,battlePersistent,k,command,commit);
        return transferBattleScriptCommand(battle,battlePersistent,k,command,commit);};
    visuals.actorOrder=[this](int k,unsigned order){setBattleScriptActorOrder(battle,k,order,battlePartySlotCount,battleModels,*scene.effects);};
    if(!battleScriptMoveLegacyBoundary(legacyBoundaryValidation_))
        visuals.move=[this](int k,unsigned mode,int x,int y,unsigned frames){moveBattleActorScript(battle,unsigned(k),battleModels.at(unsigned(k)),*scene.effects,mode,x,y,int(frames));};
    if(!battleScriptPositionLegacyBoundary(legacyBoundaryValidation_))
        visuals.position=[this](int k,unsigned mode,int x,int y){
            const auto slot=unsigned(k);
            setBattleScriptActorPosition(battle.actor(slot),battleModels.at(slot),*scene.effects,mode,x,y,0);
        };
    if(!battleScriptJoinLegacyBoundary(legacyBoundaryValidation_)) {
        visuals.join.setPartyMember=[this](int slot,int character){setBattleJoinPartyMember(slot,character);};
        visuals.join.setPlayerParam=[this](unsigned slot,int character){setBattleJoinPlayer(slot,character);};
        visuals.join.waitAnimation=[this](unsigned slot){setBattleActorWaitAnimation(slot);};
        visuals.join.hideStatus=[this](unsigned slot){hideBattleActorStatus(slot);};
        visuals.join.enter=[this](unsigned slot){enterBattleJoinActor(slot);};
    }
    if(!battleScriptEnemyModelLegacyBoundary(legacyBoundaryValidation_))
        visuals.enemyModel=[this](int slot,int image,int palette,bool animate){
            BattleEnemyTransformServices transform;transform.model=[this](unsigned k,int model,int variant){loadEnemyTransformModel(k,model,variant);};
            BattleActionServices action;action.hideStatus=[this](unsigned k){hideBattleActorStatus(k);};
            return setBattleScriptEnemyModel(battle,battlePersistent,slot,image,palette,animate,action,transform);
        };
    if(!battleScriptPlayerModelLegacyBoundary(legacyBoundaryValidation_))
        visuals.playerModel=[this](int slot,unsigned image,unsigned palette,unsigned animation){
            setBattleScriptPlayerModel(battle,battlePersistent,slot,image,palette,animation,
                [this](unsigned k){refreshBattlePlayerModel(k);},
                [this](unsigned k){setBattleActorWaitAnimation(k);});
        };
    visuals.paletteEffect=[this](int k,unsigned who,unsigned kind,unsigned color){setBattleScriptPaletteEffect(battle,k,who,kind,color,battleModels,*scene.effects,resources.palette.controllers);};
    visuals.waitAnimation=[this](unsigned slot){setBattleActorWaitAnimation(slot);};
    visuals.money=scene.money?&*scene.money:nullptr;
    visuals.steal=!battleScriptStealLegacyBoundary(legacyBoundaryValidation_);
    visuals.retainScalarBoundary=battleScriptScalarLegacyBoundary(legacyBoundaryValidation_);
    visuals.formulaAttack=!visuals.retainScalarBoundary&&!battleScriptFormulaLegacyBoundary(legacyBoundaryValidation_);
    visuals.formulaRecovery=visuals.formulaAttack&&battleScriptRecoveryFrame(battle,battleScene.script);
    visuals.disableBattleAuto=[this]{
        if(!battleScene.list||battleScene.list->buttons.size()<2||!battleScene.list->buttons[1])
            throw Unsupported("AUTO_OFF requires the battle Auto button");
        battleScene.list->buttons[1]->selected=false;
    };
    visuals.scriptEscape=!battleScriptEscapeLegacyBoundary(legacyBoundaryValidation_)&&battleScriptEscapeFrame(battle,battleScene.script);
    visuals.startFlags=!battleScriptEscapeLegacyBoundary(legacyBoundaryValidation_)&&
        !battleScriptStartFlagsLegacyBoundary(legacyBoundaryValidation_);
    if(banks.inventory)visuals.addItem=scene.addItem;
    if(!battleScriptItemValueLegacyBoundary(legacyBoundaryValidation_))visuals.inventory=banks.inventory.get();
    if(!battleScriptLearnedLegacyBoundary(legacyBoundaryValidation_))visuals.learned=[this](int member,unsigned kind,int id){
        if(unsigned(id)>=(kind?256U:128U))return false;
        if(kind){
            const auto knowledge=fieldMagicKnowledge(battlePersistent,memberTables,member);
            return unsigned(id)<knowledge.size()&&knowledge[id];
        }
        const auto m=battlePersistent.members.at(member).view();
        const auto owner=battlePersistent.members.at(m.i8(0x30)).view();
        const auto& shared=battlePersistent.sharedAbilities.at(battlePersistent.bagSide);
        return ((owner.u8(0x9c+id/8)|shared[id/8])&(1U<<(id&7)))!=0;
    };
    if(!battleScriptMusicLegacyBoundary(legacyBoundaryValidation_))
        visuals.reserveBgm=[this](unsigned id){scene.reserveBgm(int(id),false);};
    if(!battleScriptMessageLegacyBoundary(legacyBoundaryValidation_)){
        visuals.topMessageText=[this](int id){return battleScriptMessageText(id);};
        visuals.secondarySound=[this](unsigned id){scene.secondarySoundEffectReservation=FieldSoundEffectReservation{int(id),2,true,false};};
    }
    visuals.retainOtherValueBoundary=legacyBoundaryValidation_.find(battleScriptOtherValueLegacyReason)!=std::string::npos;
    visuals.retainEffectRoleBoundary=battleScriptEffectRoleLegacyBoundary(legacyBoundaryValidation_);
    visuals.partyAttack=true;
    if(legacyBoundaryValidation_.find("Party BSC attack requires its existing parent action")==std::string::npos&&
       legacyBoundaryValidation_.find("Party BSC action requires its existing parent action")==std::string::npos)
        visuals.partyActionHideStatus=[this](unsigned slot){hideBattleActorStatus(slot);};
    visuals.retainEnemyMagicRequestBoundary=legacyBoundaryValidation_.find("Native BSC_SetAction requires an implemented enemy command branch")!=std::string::npos;
    visuals.retainDefaultTargetBoundary=legacyBoundaryValidation_.find("Native BSC_SetAction default target selection is not integrated")!=std::string::npos;
    visuals.retainStatusConditionBoundary=battleScriptStatusConditionLegacyBoundary(legacyBoundaryValidation_);
    visuals.retainHitConditionBoundary=battleScriptHitConditionLegacyBoundary(legacyBoundaryValidation_);
    visuals.animation=[this](int slot,unsigned sequence,bool reverse){
        if(legacyBoundaryValidation_.find(" opcode=21 ")!=std::string::npos)
            throw Unsupported("Opcode 21 has not been reconstructed");
        setBattleScriptAnimation(battle,unsigned(slot),sequence,reverse,battleModels.at(slot),*scene.effects,resources.palette.controllers);
    };
    visuals.paletteFade=[this](int slot,unsigned mode,unsigned color,unsigned strength,unsigned duration,bool reverse){
        setBattleScriptPaletteFade(battle,slot,mode,color,strength,duration,reverse,battlePartySlotCount,battleModels,*scene.effects,resources.palette.controllers);
    };
    visuals.paletteNormal=[this](int slot,unsigned mode){setBattleScriptPaletteNormal(battle,slot,mode,battlePartySlotCount,battleModels,*scene.effects,resources.palette.controllers);};
    visuals.loadBackground=[this](unsigned image,unsigned variant){resources.loadBattleBackgroundImage(int(image),int(variant),true);};
    visuals.backgroundEffect=[this](unsigned slot,unsigned bank,int entry,unsigned variant){setBattleBackgroundEffect(slot,bank,entry,variant);};
    visuals.stopBackgroundEffect=[this](unsigned slot){freeBattleBackgroundEffect(slot);};
    visuals.effect=[this](int base,int target,unsigned mode,bool hitOnly,unsigned kind,int entry,unsigned variant,unsigned priority){
        dispatchBattleScriptEffect(battle,battlePersistent,base,target,mode,hitOnly,kind,entry,variant,priority,
            [this](unsigned bank,int entry,int base,int target,unsigned variant,unsigned priority,int weapon,bool flip){
                const int id=battleEffects.play(root_,*scene.effects,resources,battle,battlePersistent,battleModels,
                    int(bank),entry,base,target,int(variant),int(priority),weapon);
                if(id>=0&&flip)battleEffects.bindings.at(id).flip=1;
                return id>=0;
            });
    };
    return execNativeBattleScript(battleScriptRuntime,battle,battleScene.script,
        battlePersistent,battlePartySlotCount,[this](const char* phase) {record(phase);},[this] {
            checkBattleEnemyPosition(battle,[this](unsigned slot) {
                const auto handle=battle.actor(slot).u64(0x648);
                if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                    std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                    throw Unsupported("CheckEnemyPosition requires the live enemy object/model owner");
                return battleModels[slot].box;
            });
        },[this](unsigned slot) {
            BattleATBServices atb;atb.startAction=[this](unsigned k,int id,bool keep){BattleActionServices action;action.hideStatus=[this](unsigned n){hideBattleActorStatus(n);};setBattleStartAction(battle,battlePersistent,k,id,action,keep);};
        BattleATBWaitWork work;initBattleATBWait(work,battle,slot,atb);
        },visuals);
}
void FieldStoryRuntime::setBattleActorWaitAnimation(unsigned slot) {
    auto actor=battle.actor(slot);
    setBattleWaitAnimation(battle,actor,battleModels.at(slot),resources.palette.controllers,retainStaticCursePalette(),
        [this,slot,actor](bool create) {
            if(!create){releaseBattleActorWaitEffect(slot);return;}
            auto& effects=*scene.effects;
            const int id=battleEffects.play(root_,effects,resources,battle,battlePersistent,battleModels,
                actor.i32(0x190),actor.i32(0x194),int(slot),-1,actor.i32(0x198),7,actor.i32(0x17c));
            if(id<0)return;
            if(actor.u8(0x83c))battleEffects.bindings.at(id).flip=1;
            auto& controller=effects.controllers.at(id);
            controller.autoRelease=0;controller.releaseProtected=true;
            battle.actor(slot).put64(0x188,std::uint64_t(id)+1);
        });
}
// FieldClass::SetPartyMember(int, int) (libjniproxy_c.c 107978): an occupied slot keeps its
// member's row for the newcomer, an empty slot uses row 0.
void FieldStoryRuntime::setBattleJoinPartyMember(int slot,int character) {
    if(!scene.partyTable)throw Unsupported("JOIN_PARTY requires actual party table ownership");
    auto& party=*scene.partyTable;
    if(slot<0||slot>=8)return;
    const int current=party.slots()[unsigned(slot)];
    fieldSetPartyMember(party,slot,character,current==-1?0:party.member(current)->view().i32(0x134));
}
// SetBtlPlayerParam on a live battle: the InitBtlPlayerParam member sequence for one slot.
void FieldStoryRuntime::setBattleJoinPlayer(unsigned slot,int character) {
    if(slot>=battlePartySlotCount)throw Unsupported("JOIN_PARTY actor outside the original party slots");
    if(!battlePersistent.members.count(character))throw Unsupported("JOIN_PARTY lacks persistent member ownership");
    const auto animation=[this](unsigned entry){return std::make_shared<const BattleAnimation>(battleAnimation(*Bytes::shared(root_/"btlanm_sp.dat"),0,entry));};
    const auto object=setBattlePlayerBeforeModel(battle,slot,character,0,battlePartySlotCount,battlePersistent,memberTables,*scene.effects);
    battleInit.object(slot)=BattlePlayerObject{object,int(slot),character,true,true,false};
    auto& model=battleModels[slot];
    setBattlePlayerModel(model,battle.actor(slot),battlePersistent.members.at(character),memberTables,battlePartySlotCount,*scene.effects,resources,animation);
    setBattleStatusPalette(model,battle.actor(slot),resources.palette.controllers,retainStaticCursePalette());
    finishBattlePlayer(model,*battleInit.object(slot),battle,battlePersistent);
}
void FieldStoryRuntime::enterBattleJoinActor(unsigned slot) {
    auto actor=battle.actor(slot);auto& model=battleModels.at(slot);
    const auto handle=actor.u64(0x648);
    if(!handle||handle>scene.effects->objects.size())throw Unsupported("JOIN_PARTY lacks its original actor object");
    const int x=actor.i32(0x63c),y=actor.i32(0x640);
    model.placement.home={float(x),float(y),0};
    model.placement.current={float(std::int32_t(std::uint32_t(x)+0x110U)),float(y),0};
    moveBattleActorHome(battle,slot,model,*scene.effects,false,12);
}
void FieldStoryRuntime::refreshBattlePlayerModel(unsigned slot) {
    const auto actor=battle.actor(slot);
    const auto animation=[this](unsigned entry){return std::make_shared<const BattleAnimation>(battleAnimation(*Bytes::shared(root_/"btlanm_sp.dat"),0,entry));};
    setBattlePlayerModel(battleModels[slot],actor,battlePersistent.members.at(actor.i32(0x10)),memberTables,battlePartySlotCount,*scene.effects,resources,animation);
}
void FieldStoryRuntime::setBattleFieldElementPalette(unsigned mask,bool expiring) {
    constexpr unsigned backgroundTexture=12;
    auto& palette=resources.palette.controllers;
    if(!palette.texture(backgroundTexture).valid)return;
    // Original CalcActivateParam/CheckChrStatusInterval element bit order.
    static constexpr std::uint32_t tint[]{0xff0000ffU,0x0000ffffU,0xffff00ffU,0x000000ffU,
        0xffffffffU,0x00ff00ffU,0x965042ffU,0x00ffffffU};
    for(unsigned bit=0;bit<8;++bit)if(mask&(1U<<bit))
        palette.setEventFade(backgroundTexture,tint[bit],128,expiring?8:10,expiring);
}
void FieldStoryRuntime::checkBattleActivateParameters(bool wait) {
    activateBattleFieldElement(battle,battlePersistent,wait,
        [this](unsigned mask,bool expiring){setBattleFieldElementPalette(mask,expiring);});
}
bool FieldStoryRuntime::applyBattleTimedStatus(unsigned slot,unsigned type,int time){
    if(type==16){
        if(legacyBoundaryValidation_.find("ReflectionDamage SetMagicStatus requires its native non-Float status owner")!=std::string::npos)return false;
        BattleControlServices control;
        control.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};
        control.initATBWait=[this,&control](unsigned k){
            BattleATBServices atb;
            atb.clearWaitEffect=control.clearWaitEffect;
            atb.startAction=[this](unsigned actor,int id,bool keep){
                BattleActionServices action;
                action.hideStatus=[this](unsigned n){hideBattleActorStatus(n);};
                setBattleStartAction(battle,battlePersistent,actor,id,action,keep);
            };
            BattleATBWaitWork work;
            initBattleATBWait(work,battle,k,atb);
        };
        setBattleControlStatus(battle,slot,type,time,control);
        return true;
    }
    if((type==12||type==13)&&legacyBoundaryValidation_.find("ReflectionDamage SetMagicStatus requires its native non-Float status owner")!=std::string::npos)return false;
    if(type==6)setBattleAttackFactor(battle,slot,time);
    else if(type==1||type==2||type==8||type==10)setBattleFactorMagicStatus(battle,slot,type,time);
    else if(type==7||type==9||type==11){
        if(legacyBoundaryValidation_.find("ReflectionDamage SetMagicStatus requires its native non-Float status owner")!=std::string::npos)return false;
        setBattleFactorMagicStatus(battle,slot,type,time);
    }
    else if(type==4)setBattleRegenStatus(battle,slot,time);
    else if(type==12||type==13)setBattleUtilityMagicStatus(battle,slot,type,time);
    else if(type==3||type==5||type==17){BattleControlServices services;services.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};setBattleControlStatus(battle,slot,type,time,services);}
    else if(type)return false;
    else setBattleMagicFloatStatus(battle.actor(slot));
    return true;
}
void FieldStoryRuntime::setBattleTimedStatus(unsigned slot,unsigned type,int time){
    if(!applyBattleTimedStatus(slot,type,time))throw Unsupported("ReflectionDamage SetMagicStatus requires its native non-Float status owner");
}
bool FieldStoryRuntime::checkAutomaticPlayerCommand(unsigned slot){
    BattleCommandCommitServices commit;
    commit.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};
    commit.releaseMenuList=[this](unsigned k){releaseBattleControlList(battleControls,battleScene,k);};
    commit.waitAnimation=[this](unsigned k){const auto h=battle.actor(k).u64(0x648);
        if(!h||h>scene.effects->objects.size()||!modelPayload(battleModels[k]))throw Unsupported("Automatic command requires its actor model");
        setBattleActorWaitAnimation(k);};
    BattleAutoCommandServices automatic;
    automatic.cancelMenu=[&]{endBattleMenu(battle,battlePersistent,false,commit);record("CheckPlayerAutoCommand.EndBattleMenu");};
    automatic.setCommand=[&](unsigned k,int id){setBattleCommand(battle,battlePersistent,k,id,commit);record("CheckPlayerAutoCommand.SetCommand");};
    automatic.startGuestScript=[this](unsigned k,int id){return startNativeBattleScript(battle,battleScene.script,0,k,4,id,[this](const char* phase){record(phase);});};
    return checkBattlePlayerAutoCommand(battle,battlePersistent,slot,automatic);
}
bool FieldStoryRuntime::advanceGradualStone(unsigned slot,int step){
    BattleDeathServices death;death.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};
    death.clearGuard=[this,&death](unsigned k){clearBattleGuard(battle,k,death);};
    death.setMagicStatus=[this](unsigned k,unsigned type,int time){setBattleTimedStatus(k,type,time);};
    return addBattleGradualStone(battle,slot,step,death,[this](unsigned k,bool hook){killBattleActor(k,hook);});
}
void FieldStoryRuntime::loadEnemyTransformModel(unsigned slot,int image,int palette) {
    const auto loader=[this](unsigned id){return std::make_shared<const BattleAnimation>(battleAnimation(*Bytes::shared(root_/"btlanm_sp.dat"),0,id));};
    setBattleEnemyModel(battleEnemies.templates.at(slot-5),battle.actor(slot),image,palette,true,*scene.effects,resources,loader,&battleModels.at(slot));
}
void FieldStoryRuntime::transformEnemy(unsigned slot,bool animate){
    BattleEnemyTransformServices transform;transform.model=[this](unsigned k,int image,int palette){loadEnemyTransformModel(k,image,palette);};
    BattleActionServices action;action.hideStatus=[this](unsigned k){hideBattleActorStatus(k);};
    setBattleEnemyTransformStatus(battle,battlePersistent,slot,animate,action,transform);
}
void FieldStoryRuntime::stepEnemyTransformation(unsigned slot){
    BattleEnemyTransformServices transform;transform.copyController=[this](unsigned k,unsigned bank){copyBattleEnemyController(battleModels.at(k),battleEnemies.templates.at(k-5).controllers.at(bank));};
    transform.disposeTexture=[this](int texture){if(texture<19||texture>=35)throw Unsupported("Enemy transform texture outside original enemy banks");resources.palette.controllers.resetEvent(texture);resources.palette.controllers.disposeImage(texture);};
    BattleActionServices action;action.reserveSecondarySE=[this](int id){scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};};
    action.waitAnimation=[this](unsigned k){setBattleActorWaitAnimation(k);};
    action.restoreStatusPalette=[this](unsigned k){setBattleStatusPalette(battleModels.at(k),battle.actor(k),resources.palette.controllers,retainStaticCursePalette());};
    execBattleEnemyTransform(battle,slot,action,transform);
}
void FieldStoryRuntime::killBattleActor(unsigned slot,bool checkHook){
    if(legacyBoundaryValidation_=="BattleScene retained ReflectionDamage requires DeadBtlCharacter: formation 4 from Map 1")
        throw Unsupported("ReflectionDamage requires DeadBtlCharacter");
    BattleDeathServices death;death.setMagicStatus=[this](unsigned k,unsigned type,int time){setBattleTimedStatus(k,type,time);};
    death.startAction=[this](unsigned k,int id,bool keep){BattleActionServices action;action.hideStatus=[this](unsigned n){hideBattleActorStatus(n);};setBattleStartAction(battle,battlePersistent,k,id,action,keep);};
    death.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};
    death.clearGuard=[&](unsigned k){clearBattleGuard(battle,k,death);};
    death.initATBWait=[&](unsigned k){BattleATBServices services;services.clearWaitEffect=death.clearWaitEffect;services.startAction=death.startAction;BattleATBWaitWork work;initBattleATBWait(work,battle,k,services);};
    death.hasDeathScript=[this](int id){
        const auto& script=battleScene.script;if(id<0||!script.references||script.bytes.data.empty())throw Unsupported("Death requires the loaded original BSC archive");
        record("BufferControl::Get");return script.bytes.sbe16(mainEntry(script.bytes,0,unsigned(id)).record+6)>=0;
    };
    const auto object=[this](unsigned k){const auto handle=battle.actor(k).u64(0x648);
        if(!handle||handle>scene.effects->objects.size()||!modelPayload(battleModels[k])||
            std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
            throw Unsupported("Death requires its attached original object/model");
    };
    death.objectVisible=[&,this](unsigned k){object(k);return battleModels[k].visible;};
    death.setObjectVisible=[&,this](unsigned k,bool visible){object(k);battleModels[k].visible=visible;};
    death.setAnimation=[&,this](unsigned k,int sequence){object(k);battleModels[k].clock.sequence=sequence;battleModels[k].clock.phase=0;};
    death.setPlayerModel=[this](unsigned k){refreshBattlePlayerModel(k);};
    deadBattleCharacter(battle,battlePersistent,battlePartySlotCount,slot,checkHook,death);
}
void FieldStoryRuntime::reviveBattleActor(unsigned slot){
    if(battle.actor(slot).i32(0x14)!=0&&legacyBoundaryValidation_.find("Enemy revival requires its original appearance action 22")!=std::string::npos)
        throw Unsupported("Enemy revival requires its original appearance action 22");
    BattleDeathServices revival;
    revival.setMagicStatus=[this](unsigned k,unsigned type,int time){setBattleTimedStatus(k,type,time);};
    revival.startAction=[this](unsigned k,int id,bool keep){BattleActionServices action;action.hideStatus=[this](unsigned n){hideBattleActorStatus(n);};setBattleStartAction(battle,battlePersistent,k,id,action,keep);};
    revival.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};
    revival.clearGuard=[&](unsigned k){clearBattleGuard(battle,k,revival);};
    revival.initATBWait=[&](unsigned k){BattleATBServices services;services.clearWaitEffect=revival.clearWaitEffect;services.startAction=revival.startAction;BattleATBWaitWork work;initBattleATBWait(work,battle,k,services);};
    revival.setPlayerModel=[this](unsigned k){refreshBattlePlayerModel(k);};
    returnBattleCharacter(battle,slot,revival);
}
bool FieldStoryRuntime::scriptButtonsShown()const {
    // SyncScriptButton: shown while no event waits, no mode change is pending and the player can move.
    return scene.scriptButtons&&std::any_of(scene.scriptButtons->begin(),scene.scriptButtons->end(),[](const auto& b){return bool(b);})&&canOpenFieldMenu();
}
std::optional<int> FieldStoryRuntime::confirmScriptButton()const {
    if(!scriptButtonsShown())return {};
    for(const auto& button:*scene.scriptButtons)if(button&&button->select)return button->id;
    return {};
}
void FieldStoryRuntime::pressScriptButton(int id) {
    if(!scriptButtonsShown())throw Unsupported("Script button press without a shown button");
    const auto& slots=*scene.scriptButtons;
    const auto it=std::find_if(slots.begin(),slots.end(),[&](const auto& b){return b&&b->id==id;});
    if(it==slots.end())throw Unsupported("Script button press names no button");
    pendingScriptButton_=PendingScriptButton{id,(*it)->select};
}
std::string FieldStoryRuntime::scriptButtonLabel(const FieldScriptButton& b) {
    if(b.bank==0)return b.message>=0&&std::size_t(b.message)<storyMessages_.records.size()?parseStoryText(storyMessages_.records[std::size_t(b.message)].text,names):std::string{};
    return fieldSystemMessage(b.message);
}
FieldDispatch FieldStoryRuntime::tick(std::uint32_t keys,bool confirm) {
    if(retainedBoundary) throw Unsupported(*retainedBoundary);
    // A released script button is read by GetPushScriptButtonID for this frame only; a *select*
    // button also triggers the confirm key (MoveMainProcess's quiet touch block).
    const auto pushed=std::exchange(pendingScriptButton_,std::nullopt);
    const bool scriptButtonOnly=pushed&&pushed->select&&(keys&fieldScriptButtonOnlyInput);
    keys&=~fieldScriptButtonOnlyInput;
    if(pushed){scene.pushedScriptButton=pushed->id;if(pushed->select)confirm=true;}
    struct ClearPush{FieldSceneServices& s;~ClearPush(){s.pushedScriptButton.reset();}} clearPush{scene};
    if(battleGame.current==1)return {FieldOutcome::transition,{}};
    if(menuHostReady())return {FieldOutcome::waiting,{}};
    try {
    map.retainLegacyWrapBoundary=legacyBoundaryValidation_==fieldWrapLegacyBoundary;
    map.retainLegacyLayerBoundary=legacyBoundaryValidation_==fieldLayerLegacyBoundary;
    const bool desktopGrid=fieldMenu.active()&&(keys&fieldMenuGridInput);
    const bool consoleGrid=fieldMenu.active()&&(keys&fieldMenuConsoleInput);
    const bool reserves=fieldMenu.active()&&(keys&fieldReserveInput);
    const bool itemsSort=fieldMenu.active()&&(keys&fieldItemsSortInput);
    const bool dash=(keys&fieldDashInput)!=0;
    const bool safeShortWalk=(keys&fieldSafeDashMotorInput)!=0;
    const bool toggleBattleAuto=keys&battleAutoToggleInput,holdBattleRun=keys&battleRunHeldInput;
    keys&=~(battleAutoToggleInput|battleRunHeldInput|fieldMenuGridInput|fieldMenuConsoleInput|fieldDashInput|fieldSafeDashMotorInput|fieldItemsSortInput|fieldReserveInput);
    scriptKeys_.advance(keys,(keys&~scriptKeys_.held)|(confirm?0x100000U:0U));
    if(fieldShop&&fieldShop->active) {
        const auto pressed=(keys&~previousMessageKeys_)|(confirm?0x100000U:0U);
        previousMessageKeys_=keys;
        scene.heldKeys=keys;
        auto shopKeys=menuRepeat_.step(keys,pressed);
        {
            // The original lists stop at their ends. At an end, a direction
            // that points outward walks to the other end instead, by the
            // model's own steps, so its scrolling and sounds stay its own.
            auto& shop=*fieldShop;
            const bool list=shop.phase==FieldShop::Phase::buy||shop.phase==FieldShop::Phase::sell;
            const int count=int(shop.rows.size());
            if(list&&count>1&&!(pressed&0x100000U)&&(shopKeys&menuDirectionKeys)){
                constexpr std::uint32_t up=0x20000U,down=0x80000U,left=0x10000U,right=0x40000U;
                const bool grid=shop.phase==FieldShop::Phase::sell;
                const int stride=grid?2:1,at=shop.cursor;
                std::uint32_t back=0;int steps=0;
                if((shopKeys&up)&&at<stride){back=down;steps=(count-1-at)/stride;}
                else if((shopKeys&down)&&at+stride>count-1){back=up;steps=at/stride;}
                else if(grid&&(shopKeys&left)&&at==0){back=right;steps=count-1;}
                else if(grid&&(shopKeys&right)&&at==count-1){back=left;steps=count-1;}
                if(back){
                    const auto quiet=[](int){};
                    for(int i=0;i<steps&&fieldShop->active;++i)shop.step(0,back,*scene.money,*banks.inventory,battlePersistent,quiet);
                    shopKeys&=~menuDirectionKeys;
                    if(steps&&shop.cursor!=at)scene.soundEffectReservation=FieldSoundEffectReservation{1,2,true,false};
                }
            }
        }
        const auto shopAt=std::make_tuple(fieldShop->phase,fieldShop->cursor,fieldShop->quantity);
        const bool shopQuiet=!(scene.soundEffectReservation&&scene.soundEffectReservation->pending);
        const bool shopEnded=fieldShop->step(pressed,shopKeys,*scene.money,*banks.inventory,battlePersistent,[this](int id){
            scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};
        });
        if(!shopEnded&&(shopKeys&menuDirectionKeys)&&shopQuiet&&!(scene.soundEffectReservation&&scene.soundEffectReservation->pending)&&
           std::get<0>(shopAt)==fieldShop->phase&&shopAt!=std::make_tuple(fieldShop->phase,fieldShop->cursor,fieldShop->quantity))
            scene.soundEffectReservation=FieldSoundEffectReservation{1,2,true,false};
        if(shopEnded) {
            fieldShop.reset();
            record("FieldShop.end");
        } else if(fieldShop->phase==FieldShop::Phase::boughtMagic)shopMagicPurchased=true;
        ++frame;
        return {FieldOutcome::waiting,{}};
    }
    const auto fm=fieldMenu.state.view();
    if((keys&0xc00U)&&!(fieldMenu.active()&&fieldMenu.equipmentAutoEnabled&&fm.i32(0x10)==5&&(fm.i32(0x40)==1||fm.i32(0x40)==10)))throw Unsupported("Automatic equipment keys require its active slot screen");
    const bool equip=fieldMenu.active()&&fieldMenu.equipmentEnabled&&fm.i32(0x10)==5;
    const bool ability=fieldMenu.active()&&fieldMenu.abilityEnabled&&fm.i32(0x10)==2;
    const bool abilitySort=ability&&(fm.i32(0x40)==0||fm.i32(0x40)==1||fm.i32(0x40)==0x14||fm.i32(0x40)==0x15);
    const bool abilityMember=ability&&(fm.i32(0x40)==0||fm.i32(0x40)==0x14);
    const bool jobMember=fieldMenu.active()&&fieldMenu.jobEnabled&&fm.i32(0x10)==1&&fm.i32(0x40)<=1;
    const bool itemSort=fieldMenu.active()&&fieldMenu.itemsEnabled&&fm.i32(0x10)==3&&(fm.i32(0x40)==0||fm.i32(0x40)==12);
    if((keys&0x200000U)&&!abilitySort&&!itemSort&&!(equip&&(fm.i32(0x40)==1||fm.i32(0x40)==2||fm.i32(0x40)==10||fm.i32(0x40)==11)))throw Unsupported("Sort key requires the Item, Ability or Equipment screen");
    const bool statusMember=fieldMenu.active()&&fm.i32(0x10)==6;
    // Q/E also zoom the world map (ExecWorldMap), which both frontends send.
    if((keys&0x280U)&&!worldMap&&!statusMember&&!jobMember&&!abilityMember&&!((fieldMenu.active()&&fieldMenu.magicEnabled&&fm.i32(0x10)==4&&fm.i32(0x40)<=1)||(equip&&(fm.i32(0x40)==1||fm.i32(0x40)==10))))throw Unsupported("Caster keys require the active Magic command or spell list");
    actorCommands_->retainLegacyJumpBoundary=legacyBoundaryValidation_=="Jump destination needs native moving/turning queue evaluation";
    actorCommands_->retainLegacyStationaryCollision=legacyBoundaryValidation_==fieldStationaryJumpLegacyBoundary;
    actorCommands_->retainLegacyPassiveHitBoundary=fieldPassiveHitLegacyBoundary(legacyBoundaryValidation_);
    actorCommands_->retainLegacyFrequencyBoundary=fieldActorFrequencyLegacyBoundary(legacyBoundaryValidation_);
    actorCommands_->retainLegacyOpacityBoundary=fieldActorOpacityLegacyBoundary(legacyBoundaryValidation_);
    actorCommands_->retainLegacyRelativeBoundary=fieldActorRelativeLegacyBoundary(legacyBoundaryValidation_);
    actorCommands_->retainLegacyDiagonalBoundary=fieldActorDiagonalLegacyBoundary(legacyBoundaryValidation_);
    actorCommands_->retainLegacyFlyBoundary=fieldActorFlyLegacyBoundary(legacyBoundaryValidation_);
    actorCommands_->retainLegacyRandomTurnBoundary=fieldActorRandomTurnLegacyBoundary(legacyBoundaryValidation_);
    actorCommands_->retainLegacySideTurnBoundary=fieldActorSideTurnLegacyBoundary(legacyBoundaryValidation_);
    if(pendingService) return {FieldOutcome::service,pendingService};
    if(battleGame.requestFlag) throw Unsupported("Unapplied game scene request at frame entry");
    if(fieldMenu.active()){
        if(!fieldMenu.ended()){
            auto pressed=keys&~fieldMenu.previousKeys;fieldMenu.previousKeys=keys;if(confirm)pressed|=0x100000;
            // Native Status uses shoulder-button masks to cycle members. PC arrows
            // map to those masks here; the scalar model retains native masks.
            auto repeat=menuRepeat_.step(keys,pressed);if(fieldMenu.state.view().i32(0x10)==6){if(pressed&0x20000)repeat|=0x82;if(pressed&0x80000)repeat|=0x208;}
            FieldItemServices itemServices{battlePersistent,*banks.inventory,scene.partyMembers->ids(),
                [this](int id){
                    const int mode=fieldMenu.state.view().i32(0x10);
                    if((fieldMenu.magicEnabled&&mode==4)||(fieldMenu.equipmentEnabled&&mode==5)||
                       (fieldMenu.jobEnabled&&mode==1)||(fieldMenu.jobFollow&&mode==2))
                        refreshFieldMagicMember(battlePersistent,memberTables,id);
                    else refreshBattleMemberEquipment(battlePersistent,battlePersistent.members.at(id),memberTables);
                },
                [this](int id){refreshBattleMember(battlePersistent,battlePersistent.members.at(id),memberTables);},
                [this](int id,bool secondary){auto r=FieldSoundEffectReservation{id,2,true,false};if(secondary)scene.secondarySoundEffectReservation=r;else scene.soundEffectReservation=r;},
                [this]{fieldMenu.reloadModels(root_,scene.partyMembers->ids(),battlePersistent,memberTables);},
                [this](int position,int job){
                    const int id=scene.partyMembers->ids().at(position);
                    fieldMenu.loadJobModel(root_,position,battlePersistent.members.at(id),memberTables,job);
                }};
            if(fieldMenu.magicEnabled&&fm.i32(0x10)!=4&&fm.i32(0x14)==4){
                // The original permits indexed destinations with background animations.
                // Keep that destination load boundary at selection until its field owner exists.
                fieldMenu.teleportDestinationReady=canUseFieldTeleport()&&
                    !fieldMapImages(readMap(scene.dungeon->at(0))).backgroundAnimationEnabled;
            }
            if(fieldMenu.teleportDestinationReady&&(fm.i32(0x10)==4||fm.i32(0x14)==4)){
                if(legacyFieldTeleport_)legacyFieldTeleportEncountered_=true;
                else{
                    itemServices.teleportEnabled=true;
                    itemServices.callItemEvent=[this](int event){loop->callItemEvent(event,constants_,banks,scene);};
                }
            }
            // Save-point items run their item events from the Item screen (new profile only).
            if(fieldMenu.restItemsEnabled&&fm.i32(0x10)==3&&!itemServices.callItemEvent)
                itemServices.callItemEvent=[this](int event){loop->callItemEvent(event,constants_,banks,scene);};
            FieldSystemMenuServices system{battlePersistent,
                [this]{
                    const bool here=fieldSavePoint();fieldMenu.saveBoost=!here&&battlePersistent.boosts.on(StoryBoosts::saveAnywhere);
                    return here||fieldMenu.saveBoost;},
                [this](FieldMenuHostAction action){if(menuHostAction!=FieldMenuHostAction::none)throw Unsupported("Menu already has a host request");menuHostAction=action;}};
            std::optional<FieldFormationServices> formation;int formationModel=-1;
            if(fieldMenu.formationEnabled){if(!scene.partyTable)throw Unsupported("Formation requires actual party table ownership");formation.emplace(FieldFormationServices{*scene.partyTable,[this,&formationModel](const std::string& name,int a,int b){
                if(name=="SE")scene.soundEffectReservation=FieldSoundEffectReservation{a,2,true,false};
                else if(name=="ReserveSoft")battleGame.softReservation=std::array<int,2>{a,b};
                else if(name=="JobModel")formationModel=a;
                else if(name=="SetAnimeID"&&formationModel>=0)fieldMenu.models.at(unsigned(formationModel)).clock.sequence=a;
            }});}
            const auto stepMenu=[&](std::uint32_t trigger,std::uint32_t held){
                fieldMenu.step(trigger,held,scene.partyMembers->ids(),[this](int slot){
                    refreshBattleMemberEquipment(battlePersistent,battlePersistent.members.at(scene.partyMembers->ids().at(slot)),memberTables);
                },[this](int id){scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};},
                [this](int slot)->ConstBattleImageView{return battlePersistent.members.at(scene.partyMembers->ids().at(slot)).view();},fieldMenu.itemsEnabled?&itemServices:nullptr,(fieldMenu.magicEnabled||fieldMenu.equipmentEnabled)?&memberTables:nullptr,fieldMenu.systemEnabled?&system:nullptr,formation?&*formation:nullptr,desktopGrid,consoleGrid,itemsSort,reserves);
            };
            // Desktop list handling around the original menu model:
            //  - a cursor that moves always makes the move sound, also where
            //    the original's touch lists had none;
            //  - Up or Down at a list's end walks to the other end by the
            //    model's own steps (the original lists stop there).
            const auto fresh=[this]{return scene.soundEffectReservation&&scene.soundEffectReservation->pending;};
            const auto vertical=repeat&0xa0000U;
            const bool directional=(repeat&menuDirectionKeys)&&!(pressed&0x700000U)&&!fresh();
            struct Shown {int page=0,phase=0;std::vector<std::array<int,4>> selections;std::size_t text=0;
                bool operator==(const Shown& o)const{return page==o.page&&phase==o.phase&&selections==o.selections&&text==o.text;}};
            const auto shown=[this]{
                const auto v=fieldMenu.state.view();
                const auto p=fieldMenu.presentation(scene.partyMembers->ids(),battlePersistent,memberTables,
                    scene.money->wallets.at(scene.money->side),[this](int id){return battleSystemMessage(id);},banks.inventory.get(),{0,0});
                Shown out{v.i32(0x10),v.i32(0x40),p.selections,0};
                for(const auto& t:p.text)out.text=out.text*1099511628211ULL^std::hash<std::string>{}(t.text)^std::size_t(t.x*131+t.y);
                return out;
            };
            const auto before=directional?shown():Shown{};
            stepMenu(pressed,repeat);
            if(directional&&fieldMenu.active()&&!fieldMenu.ended()){
                auto after=shown();
                if(after==before&&!before.selections.empty()&&(vertical==0x20000U||vertical==0x80000U)&&!(repeat&0x50000U)){
                    const auto opposite=vertical==0x20000U?0x80000U:0x20000U;
                    for(int i=0;i<512&&fieldMenu.active()&&!fieldMenu.ended();++i){
                        stepMenu(0,opposite);
                        auto next=shown();
                        if(next==after||next.page!=before.page||next.phase!=before.phase)break;
                        after=std::move(next);
                        if(after==before)break; // the list cycles by itself
                    }
                }
                if(!fresh()&&after.page==before.page&&after.phase==before.phase&&!(after.selections==before.selections))
                    scene.soundEffectReservation=FieldSoundEffectReservation{1,2,true,false};
            }
            ++frame;return {FieldOutcome::waiting,{}};
        }
        fieldMenu.close();previousMessageKeys_=keys;record("FieldMenu.end");
    }
    if(battleGame.current==4) {
        if(battleInitTail.completed) {
            beginBattleSceneFrame(battle,battleGame);
            record("BattleScene.caller");
            const auto sceneState=battle.view().i32(0x6de8);
            if(sceneState==1) {stepBattleSceneFade(battleFade,battle,battleModels);record("BattleScene.fadeIn");}
            else if(sceneState==2) {
                battleFade.mainPending=false;
                BattleMainGateServices gates;
                gates.objectsMoving=[this] {return battleMainObjectsMoving(battle,*scene.effects,battleModels,battleInit,battleEnemies);};
                gates.effectsPlaying=[this] {return battleMainEffectsPlaying(*scene.effects);};
                gates.reserveSE=[this](int id) {scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};};
                gates.record=[this](const char* phase) {record(phase);};
                // The eight-cell field roster includes reserves. Battle targeting
                // and Run use the same five-slot partition as InitBtl.
                gates.activePartyCount=battlePartySlotCount;
                gates.configActive=battlePersistent.configActive;
                gates.waitAnimation=[this](unsigned slot){setBattleActorWaitAnimation(slot);};
                gates.systemMessage=[this](int id){return battleSystemMessage(id);};
                gates.writeGameWord1c=[this](std::uint32_t value){battleGame.controlMode=value;};
                const auto pressed=keys&~previousBattleKeys_;previousBattleKeys_=keys;
                BattleMainInput input;input.confirm=confirm || (pressed&0x100000U)!=0;
                input.toggleAuto=toggleBattleAuto;
                input.runHeld=holdBattleRun;
                const auto moved=menuRepeat_.step(keys,pressed);
                const auto battleCursors=[this]{
                    std::array<int,8> at{};
                    for(std::size_t i=0;i<at.size()&&i<battleControls.rows.size();++i)at[i]=battleControls.rows[i].cursor;
                    return std::make_tuple(battle.view().i32(0x6e18),int(battle.view().u8(0x7c4c)),battle.view().i32(0x7c54),at);
                };
                const bool battleDirectional=(moved&menuDirectionKeys)&&!(scene.soundEffectReservation&&scene.soundEffectReservation->pending);
                const auto cursorsBefore=battleCursors();
                const MenuMoveSound moveSound{battleDirectional,[&]{
                    if(scene.soundEffectReservation&&scene.soundEffectReservation->pending)return;
                    const auto after=battleCursors();
                    if(std::get<0>(after)==std::get<0>(cursorsBefore)&&std::get<1>(after)==std::get<1>(cursorsBefore)&&after!=cursorsBefore)
                        scene.soundEffectReservation=FieldSoundEffectReservation{1,2,true,false};
                }};
                BattleMenuInput menuInput{bool(moved&0x20000U),bool(moved&0x80000U),
                    bool(moved&0x10000U),bool(moved&0x40000U),input.confirm,bool(pressed&0x400000U)};
                if(battlePointer_){menuInput.list=battlePointer_->list;menuInput.row=battlePointer_->row;menuInput.pick=battlePointer_->pick;battlePointer_.reset();}
                const bool held=stepBattleMainGate(battle,battleScene,battleGame,input,gates);
                ++battleMain.gateCalls;
                if(!held) {
                    battleMain.schedulerPending=true;
                    BattleSchedulerStartServices services;
                    services.record=[this](const char* phase) {record(phase);};
                    services.startMessage=[this](int id) {
                        startBattleTopMessage(battle,battleMessageText(id),30);
                    };
                    services.waitAnimation=[this](unsigned slot) {
                        const auto handle=battle.actor(slot).u64(0x648);
                        if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                            std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                            throw Unsupported("SetChrWaitAnim requires the actual live actor object/model owner");
                        setBattleActorWaitAnimation(slot);
                    };
                    services.executeAction=[this,&services] {
                        BattleActionServices action;
                        action.waitAnimation=services.waitAnimation;
                        action.moveForward=[this](unsigned slot) {moveBattleActorForward(battle,slot,battleModels[slot],*scene.effects);};
                        action.checkEnemyPosition=[this] {checkBattleEnemyPosition(battle,[this](unsigned slot) {
                            const auto handle=battle.actor(slot).u64(0x648);
                            if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]))
                                throw Unsupported("ChrActionStart CheckEnemyPosition lost its original model/object");
                            return battleModels[slot].box;
                        });};
                        action.checkFusion=[this](unsigned slot,int kind,int id) {
                            const auto match=checkBattleInvokeFusion(battlePersistent,battle.actor(slot),battleFusions,memberTables.initial.links,kind,id);
                            return match?int(match->recipe.spell):-1;
                        };
                        if(!battleFusionLegacyBoundary(legacyBoundaryValidation_)) {
                            action.learnFusion=[this](unsigned slot,int id) {
                                auto actor=battle.actor(slot);const auto handle=actor.u64(8);
                                if(!handle||handle>24||id<1||id>=256)throw Unsupported("Fusion learning requires its persistent member and spell");
                                const int memberId=int(handle)-1;
                                const auto ownerId=battlePersistent.members.at(memberId).view().i8(0x30);
                                auto owner=battlePersistent.members.at(ownerId).view();
                                const auto offset=0x5c+unsigned(id)/8;
                                owner.put8(offset,owner.u8(offset)|(1U<<(unsigned(id)&7U)));
                                refreshFieldMagicMember(battlePersistent,memberTables,memberId);
                                setBattlePlayerAbility(battlePersistent,memberTables.initial.passives,actor);
                            };
                            action.playFusionEffect=[this](unsigned slot) {
                                const auto actor=battle.actor(slot);
                                const auto target=battleActorSlot(actor.u64(0x448));
                                const int effect=battleEffects.play(root_,*scene.effects,resources,battle,battlePersistent,battleModels,
                                    1,6,int(slot),target?*target:-1,-1,7,actor.i32(0x17c));
                                if(effect>=0&&actor.u8(0x83c))battleEffects.bindings.at(effect).flip=1;
                            };
                        }
                        action.isBothHand=[this](unsigned hand,int id) {return battleIsBothHand(battlePersistent,hand,id);};
                        action.commandMessage=[this](int id) {startBattleTopMessage(battle,battleControls.commands.at(id)[0],-1);};
                        action.statusMessage=[this](int id) {startBattleTopMessage(battle,battleMessageText(id),-1);};
                        action.startScript=[this](unsigned bank,unsigned actor,int mode,int id) {
                            startNativeBattleScript(battle,battleScene.script,bank,actor,mode,id,[this](const char* phase){record(phase);});
                        };
                        action.moveHome=[this](unsigned slot) {return moveBattleActorHome(battle,slot,battleModels[slot],*scene.effects,true);};
                        action.returnHome=[this](unsigned slot) {return moveBattleActorHome(battle,slot,battleModels[slot],*scene.effects,false);};
                        action.retainRowChange=legacyBoundaryValidation_.rfind("BattleScene retained ChrActionExec action 4 step ",0)==0;
                        action.retainCover=legacyBoundaryValidation_.rfind("BattleScene retained ChrActionExec action 13 step 0 requires its native handler: formation ",0)==0;
                        const auto coverObject=[this](unsigned slot)->EffectObjectView& {
                            const auto handle=battle.actor(slot).u64(0x648);
                            if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                               std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                                throw Unsupported("Cover requires the live actor object/model owner");
                            return scene.effects->objects[handle-1];
                        };
                        action.coverPosition=[this,coverObject](unsigned slot,bool home) {
                            coverObject(slot);
                            const auto& p=battleModels[slot].placement;
                            const auto& position=home?p.home:p.current;
                            return std::array<float,2>{position[0],position[1]};
                        };
                        action.placeCover=[this,coverObject](unsigned slot,std::array<float,2> position,int priority) {
                            auto& object=coverObject(slot);
                            auto& model=battleModels[slot];
                            model.placement.home=model.placement.current={position[0],position[1],0.0f};
                            model.objectPriority=priority;
                            object.x=position[0];object.y=position[1];
                        };
                        action.changeRow=[this](unsigned slot) {
                            const auto handle=battle.actor(slot).u64(0x648);
                            if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                               std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                                throw Unsupported("Change requires the live actor object/model owner");
                            setBattlePlayerBasePosition(battle.actor(slot),0);
                            moveBattleActorHome(battle,slot,battleModels[slot],*scene.effects,false,3);
                        };
                        action.initATBWait=[this](unsigned slot) {
                            BattleATBServices atb;atb.startAction=[this](unsigned k,int id,bool keep){BattleActionServices action;action.hideStatus=[this](unsigned n){hideBattleActorStatus(n);};setBattleStartAction(battle,battlePersistent,k,id,action,keep);};
                            BattleATBWaitWork work;initBattleATBWait(work,battle,slot,atb);
                        };
                        if(legacyBoundaryValidation_.find("ChrActionExec action 21 step ")==std::string::npos)action.enemyTransform=[this](unsigned k){stepEnemyTransformation(k);};
                        action.hideStatus=[this](unsigned slot){hideBattleActorStatus(slot);};
                        action.setAnimation=[this](unsigned slot,int sequence) {
                            const auto h=battle.actor(slot).u64(0x648);
                            if(!h || h>scene.effects->objects.size() || !modelPayload(battleModels[slot]))
                                throw Unsupported("Attack animation requires the actual object/model owner");
                            battleModels[slot].clock.sequence=sequence;battleModels[slot].clock.phase=0;
                        };
                        action.retainTargetModes=legacyBoundaryValidation_.find("Native SetAtkTargetBuf mode ")!=std::string::npos;
                        action.retainEnemyFallback=legacyBoundaryValidation_.rfind("BattleScene retained SetAtkTargetBuf requires original enemy fallback selection: formation ",0)==0;
                        action.enemyFallback=[this](unsigned attacker)->std::optional<unsigned>{
                            if(battle.actor(attacker).i32(0x14)!=0)throw Unsupported("Enemy target fallback requires original random enemy selection");
                            BattleEnemyTargetBoxes boxes;
                            for(unsigned slot=5;slot<13;++slot){const auto a=battle.actor(slot);const auto handle=a.u64(0x648);if(!a.u8(0)||!handle)continue;
                                if(handle>scene.effects->objects.size()||!modelPayload(battleModels[slot])||
                                   std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                                    throw Unsupported("Enemy target fallback requires its attached original model/object");
                                boxes[slot-5]=battleModels[slot].box;
                            }
                            const auto order=battleEnemyTargetOrder(battle,boxes);
                            if(order.slots.empty())throw Unsupported("Enemy target fallback requires original empty-list random selection");
                            return order.slots.front();
                        };
                        action.startEnemyDisappearance=[this](unsigned slot) {
                            if(legacyBoundaryValidation_.rfind("BattleScene retained ChrActionExec action 24 step 0 requires its native handler: formation ",0)==0)
                                throw Unsupported("ChrActionExec action 24 step 0 requires its native handler");
                            const auto actor=battle.actor(slot);const auto handle=actor.u64(0x648);auto& model=battleModels[slot];
                            if(actor.u8(0x628)||!handle||handle>scene.effects->objects.size()||!modelPayload(model)||!model.singleImage||
                               std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                                throw Unsupported("Disappearance requires the attached original static model/object");
                            BattleDisappearanceSource source;source.textures=model.textures;source.home={model.placement.home[0],model.placement.home[1]};
                            for(int id:source.textures)if(id<19||id>=35||!resources.battleEnemies()[id-19]||!resources.battleEnemies()[id-19]->logicalSize)
                                throw Unsupported("Disappearance requires its loaded original monster texture");
                            if(!source.textures.empty()){const auto size=*resources.battleEnemies()[source.textures[0]-19]->logicalSize;source.width=size[0];source.height=size[1];}
                            if(beginBattleDisappearance(*scene.effects,resources.palette.controllers,source))model.visible=false;
                        };
                        if(legacyBoundaryValidation_.rfind("BattleScene retained ChrActionExec action 27 step 0 requires its native handler: formation ",0)!=0)
                            action.startZantetsukenDisappearance=[this](unsigned slot) {
                                const auto actor=battle.actor(slot);const auto handle=actor.u64(0x648);auto& model=battleModels[slot];
                                if(!handle||handle>scene.effects->objects.size()||!modelPayload(model)||
                                   std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                                    throw Unsupported("Zantetsuken requires the attached original model/object");
                                const bool split=!actor.u8(0x628);
                                if(split&&!model.singleImage)throw Unsupported("Zantetsuken strips require a static monster model");
                                BattleDisappearanceSource source;source.textures=model.textures;source.home={model.placement.home[0],model.placement.home[1]};
                                for(int id:source.textures)if(id<19||id>=35||!resources.battleEnemies()[id-19]||!resources.battleEnemies()[id-19]->logicalSize)
                                    throw Unsupported("Zantetsuken requires its loaded original monster texture");
                                if(!source.textures.empty()){const auto size=*resources.battleEnemies()[source.textures[0]-19]->logicalSize;source.width=size[0];source.height=size[1];}
                                if(beginBattleZantetsukenDisappearance(*scene.effects,resources.palette.controllers,source,split))model.visible=false;
                            };
                        action.setVisible=[this](unsigned slot,bool visible) {
                            const auto handle=battle.actor(slot).u64(0x648);
                            if(!handle||handle>scene.effects->objects.size()||!modelPayload(battleModels[slot]))throw Unsupported("Disappearance lost its original model/object");
                            battleModels[slot].visible=visible;
                        };
                        action.reserveSecondarySE=[this](int id){scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};};
                        action.stopSecondarySE=[this]{scene.stopSecondarySound();};
                        if(legacyBoundaryValidation_.rfind(battleBossDeathLegacyPrefix,0)!=0)
                            action.bossDeath=[this,&action](unsigned slot) {
                                const auto a=battle.actor(slot);
                                const auto handle=a.u64(0x648);
                                auto& effects=*scene.effects;
                                if(!handle||handle>effects.objects.size()||
                                   std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(handle-1))==effects.objectPool.used.end())
                                    throw Unsupported("Boss death requires the live battle object");
                                BattleBossDeathServices services;
                                services.playEffect=[&](unsigned k) {
                                    const int id=battleEffects.play(root_,effects,resources,battle,battlePersistent,battleModels,
                                        6,0x30,int(k),int(k),-1,7,a.i32(0x17c));
                                    if(id>=0&&a.u8(0x83c))battleEffects.bindings.at(id).flip=1;
                                    return id;
                                };
                                services.effectBeforeDisintegration=[&](int id) {
                                    return battleEffects.bindings.count(id)&&effects.controllers.at(id).elapsed<120.f;
                                };
                                services.reserveSecondarySE=action.reserveSecondarySE;
                                services.setAnimation=action.setAnimation;
                                execBattleBossDeath(battle,slot,battleModels[slot],effects,resources.palette.controllers,
                                    battlePersistent.random,services);
                            };
                        action.attackMotion=[this](unsigned slot) {battleEffects.attackMotion(root_,*scene.effects,resources,battle,battlePersistent,battleModels,slot);};
                        action.attackEffect=[this](unsigned slot,bool force) {battleEffects.attackEffect(root_,*scene.effects,resources,battle,battlePersistent,battleModels,slot,force);};
                        action.restoreStatusPalette=[this](unsigned slot) {setBattleStatusPalette(battleModels[slot],battle.actor(slot),resources.palette.controllers,retainStaticCursePalette());};
                        if(legacyBoundaryValidation_.find("ChrActionExec action 22 step ")==std::string::npos)
                            action.startEnemyReturn=[this,&action](unsigned slot){
                                action.restoreStatusPalette(slot);
                                for(int texture:battleModels[slot].textures)resources.palette.controllers.setEnemyReturnFade(texture);
                            };
                        action.flashPalette=[this](unsigned slot) {
                            if(legacyBoundaryValidation_=="BattleScene retained Native battle action requires static enemy attack palette: formation 4 from Map 1")
                                throw Unsupported("Native battle action requires static enemy attack palette");
                            const auto a=battle.actor(slot);const auto handle=a.u64(0x648);
                            if(a.u8(0x628) || !handle || handle>scene.effects->objects.size() || battleModels[slot].textures.empty())
                                throw Unsupported("Static attack flash requires the live static object/image owners");
                            for(int texture:battleModels[slot].textures)resources.palette.controllers.setStaticAttackFlash(texture);
                        };
                        action.spellAction=[this,&action](unsigned slot) {
                            BattleSpellServices spell;
                            spell.activateParameters=[this](bool wait){checkBattleActivateParameters(wait);};
                            spell.retainReflectionBoundary=legacyBoundaryValidation_.find("Spell Reflect requires its native bounce owner")!=std::string::npos||
                                legacyBoundaryValidation_.find("Spell reflected effect requires its native owner")!=std::string::npos;
                            spell.destinationAnchors=!legacyEffectAnchors_;
                            spell.retainTargetMode6=legacyBoundaryValidation_.find("Spell action target mode 6 requires its native owner")!=std::string::npos;
                            spell.retainTargetMode12=legacyBoundaryValidation_.rfind(battleSpellRandomAllyLegacyPrefix,0)==0;
                            spell.retainHPFamilyBoundary=legacyBoundaryValidation_.rfind("BattleScene retained Spell ",0)==0&&
                                legacyBoundaryValidation_.find(" execution requires its native family owner: formation ")!=std::string::npos;
                            spell.retainRandomFallback=legacyBoundaryValidation_.rfind(battleSpellRandomFallbackLegacyPrefix,0)==0;
                            spell.retainGroupFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainStatusFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainRegenFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainControlFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainSharedFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainAilmentFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainIncapacitationFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainShapeFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainRevivalFamilyBoundary=spell.retainHPFamilyBoundary;
                            spell.retainConsumableBoundary=legacyBoundaryValidation_.rfind("BattleScene retained Item-borne magic requires its native consumption owner: formation ",0)==0;
                            spell.itemCount=[this](int id){if(!banks.inventory||id<1||id>=640)throw Unsupported("Consumable requires its original bag");return banks.inventory->counts.at(banks.inventory->activeBag).at(id);};
                            spell.consumeItem=[this](int id){if(!banks.inventory)throw Unsupported("Consumable requires its original bag");addEquipmentInventoryItem(*banks.inventory,battlePersistent,id,-1);};
                            spell.message=[this,slot](const std::string& text,int id,int duration){
                                if(id==-3){const auto i=battlePersistent.items.at(battle.actor(slot).i32(0x470)).view();startBattleTopMessage(battle,battleControls.items.at(battle.actor(slot).i32(0x470))[0],duration);battle.view().put32(0x7d74,i.u8(0x10)<=23?i.u8(0x10)*2+0x3a:0);}
                                else if(id==-2){const auto a=battle.actor(slot);const auto& name=battleControls.spells.at(a.i32(0x46c))[0];if(name.empty())return;
                                    startBattleTopMessage(battle,name,duration);const int cat=battlePersistent.magic.at(a.i32(0x46c)).view().u8(0x10);battle.view().put32(0x7d74,cat>=1&&cat<=3?cat*2+0x68:0);
                                }else startBattleTopMessage(battle,id>=0?battleMessageText(id):text,duration);
                            };
                            int lastSpellEffect=-1;
                            spell.effect=[this,&lastSpellEffect](int bank,int entry,int base,int target,int variant,int priority,int weapon,bool flip){
                                const int id=battleEffects.play(root_,*scene.effects,resources,battle,battlePersistent,battleModels,bank,entry,base,target,variant,priority,weapon);
                                lastSpellEffect=id;if(id>=0&&flip)battleEffects.bindings.at(id).flip=1;
                            };
                            spell.effectDelay=[this,&lastSpellEffect](int delay){if(lastSpellEffect<0)throw Unsupported("Staggered spell effect requires its allocated controller");scene.effects->controllers.at(lastSpellEffect).elapsed=float(-delay);};
                            spell.targetPalette=[this](unsigned slot,unsigned color,int delay){
                                setBattleMagicTargetPalette(battle,slot,color,delay,battleModels,*scene.effects,resources.palette.controllers);
                            };
                            spell.targetList=[this](unsigned partySlots,int mode,unsigned flags){
                                return battleTargetIDs(battle,partySlots,mode,flags,battleModels);
                            };
                            execBattleSpellAction(battle,battlePersistent,battlePartySlotCount,slot,action,spell);
                        };
                        return execBattleCharacterActions(battle,battlePersistent,battlePartySlotCount,action);
                    };
                    services.damageAction=[this] {
                        BattleDamageServices damage;
                        damage.hideStatus=[this](unsigned slot) {hideBattleActorStatus(slot);};
                        damage.reaction=[this](unsigned slot) {
                            const auto a=battle.actor(slot);const auto target=battleActorSlot(a.u64(0x448));
                            const int id=battleEffects.play(root_,*scene.effects,resources,battle,battlePersistent,battleModels,
                                1,a.i32(0x14)!=0,int(slot),target?*target:-1,-1,7,a.i32(0x17c));
                            if(id>=0 && a.u8(0x83c)) battleEffects.bindings.at(id).flip=1;
                            return BattleDamageEffect{id,id<0?0:scene.effects->controllers[id].duration};
                        };
                        damage.number=[this](unsigned slot,bool hp) {
                            const int id=battleEffects.damageNumber(root_,*scene.effects,resources,battle,battlePersistent,battleModels,slot,hp);
                            return BattleDamageEffect{id,id<0?0:scene.effects->controllers[id].duration};
                        };
                        damage.miss=[this](unsigned slot) {
                            if(!banks.language) throw Unsupported("Miss effect requires the actual game language");
                            const int id=battleEffects.miss(root_,*scene.effects,resources,battle,battlePersistent,battleModels,slot,*banks.language);
                            return BattleDamageEffect{id,id<0?0:scene.effects->controllers[id].duration};
                        };
                        // Saves that stopped at the missing stun word keep that exact boundary.
                        if(legacyBoundaryValidation_.find("DamageActionExec requires PlayStanEfc")==std::string::npos)
                            damage.stun=[this](unsigned slot) {
                                if(!banks.language) throw Unsupported("Stun effect requires the actual game language");
                                const int id=battleEffects.stun(root_,*scene.effects,resources,battle,battlePersistent,battleModels,slot,*banks.language);
                                return BattleDamageEffect{id,id<0?0:scene.effects->controllers[id].duration};
                            };
                        damage.configure=[this](int id,std::optional<float> elapsed) {
                            auto& c=scene.effects->controllers.at(id);c.notCheckPlaying=true;if(elapsed) c.elapsed=*elapsed;
                        };
                        applyBattleDamageBoosts(battle,battlePersistent.boosts);
                        return execBattleDamageAction(battle,damage);
                    };
                    services.reflectionDamage=[this,&services] {
                        BattleDamageApplyServices apply;apply.waitAnimation=services.waitAnimation;
                        BattleDeathServices shape;
                        shape.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};
                        shape.clearGuard=[this,&shape](unsigned k){clearBattleGuard(battle,k,shape);};
                        shape.setMagicStatus=[this](unsigned k,unsigned type,int time){setBattleTimedStatus(k,type,time);};
                        apply.clearGuard=shape.clearGuard;
                        apply.initATBWait=[this,&apply,&shape](unsigned k){BattleATBServices atb;atb.clearWaitEffect=shape.clearWaitEffect;atb.startAction=apply.startAction;BattleATBWaitWork work;initBattleATBWait(work,battle,k,atb);};
                        apply.reserveSE=[this](int id){scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};};
                        apply.setPlayerModel=[this](unsigned k){refreshBattlePlayerModel(k);};
                        apply.setPlayerTransform=[this,&apply](unsigned k){setBattlePlayerTransform(battle,k,apply.setPlayerModel,apply.reserveSE);};
                        apply.setMagicStatus=[this](unsigned slot,unsigned type,int time) {
                            setBattleTimedStatus(slot,type,time);
                        };
                        apply.startAction=[this](unsigned slot,int id,bool keep) {
                            BattleActionServices action;action.hideStatus=[this](unsigned k) {hideBattleActorStatus(k);};
                            setBattleStartAction(battle,battlePersistent,slot,id,action,keep);
                        };
                        apply.deadCharacter=[this](unsigned slot,bool checkHook) {
                            killBattleActor(slot,checkHook);
                        };
                        apply.addStatus=[this,&shape](unsigned slot){
                            if(legacyBoundaryValidation_.rfind("BattleScene retained ReflectionDamage requires AddStatus: formation ",0)==0)
                                throw Unsupported("ReflectionDamage requires AddStatus");
                            auto actor=battle.actor(slot);
                            const auto pending=actor.u32(0xe4);
                            if(legacyBoundaryValidation_.rfind("BattleScene retained AddStatus requires the original non-poison status owner: formation ",0)==0)return addBattlePoisonStatus(battle,slot);
                            // KO takes precedence over other additions. The damage owner
                            // then runs the normal death script, cleanup and rewards.
                            if(pending&0x80U){actor.put32(0x30,0);return false;}
                            if((pending&0x100U)&&!(pending&~0x1f7fU))return addBattlePetrificationStatus(battle,battlePersistent,slot,shape,[this](unsigned k){return checkAutomaticPlayerCommand(k);},[this](unsigned k,int step){return advanceGradualStone(k,step);});
                            if((pending&0x600U)&&!(pending&~0x1e7fU))return addBattleAutoStatus(battle,battlePersistent,slot,shape,[this](unsigned k){return checkAutomaticPlayerCommand(k);});
                            if((pending&0x70U)&&!(pending&~0x187fU))return addBattleShapeStatus(battle,slot,shape);
                            if((pending&0x1800U)&&!(pending&~0x180fU))
                                return addBattleIncapacitation(battle,slot,shape.clearWaitEffect);
                            if((pending&(battleBasicAppliedAilments&~3U))&&!(pending&~battleBasicAppliedAilments))
                                return addBattleBasicAilments(battle,slot,shape.clearWaitEffect);
                            return addBattlePoisonStatus(battle,slot);
                        };
                        apply.clearStatus=[this](unsigned slot){const auto removed=battle.actor(slot).u32(0xdc)&battle.actor(slot).u32(0xb4);
                            if(legacyBoundaryValidation_.rfind("BattleScene retained ClsStatus requires its native non-poison owner: formation ",0)==0){clearBattlePoisonStatus(battle,slot);return;}
                            if(removed&0x80U){const auto a=battle.actor(slot);if(a.i32(0x14)!=0&&legacyBoundaryValidation_.find("Enemy revival requires its original appearance action 22")!=std::string::npos)throw Unsupported("Enemy revival requires its original appearance action 22");if(a.u64(0x188))throw Unsupported("Revival requires the owned persistent wait-effect release");clearBattleKOStatus(battle,battlePersistent.random,slot);}
                            else if(battle.actor(slot).u32(0xdc)==UINT32_MAX)clearBattleRestorationAilments(battle,slot);
                            else if((removed&0x600U)&&!(removed&~0x5f7fU))clearBattleAutoStatus(battle,slot);
                            else if((removed&0x170U)&&!(removed&~0x597fU))clearBattleShapeStatus(battle,slot);
                            else if((removed&0x4000U)&&!(removed&~0x580fU))clearBattleCureAilments(battle,slot);
                            else if((removed&0x1800U)&&!(removed&~0x180fU))clearBattleIncapacitation(battle,slot);
                            else if((removed&0xcU)&&!(removed&~0xfU))clearBattleBasicAilments(battle,slot);else clearBattlePoisonStatus(battle,slot);};
                        if(legacyBoundaryValidation_.find("ReflectionDamage requires SetEnemyTransformStatus")==std::string::npos)
                            apply.setEnemyTransform=[this](unsigned k,bool animated){transformEnemy(k,animated);};
                        apply.reviveCharacter=[this](unsigned slot){reviveBattleActor(slot);};
                        apply.calcFieldParam=[this] {calcBattleFieldParam(battle,battlePersistent);};
                        apply.calcActivateParam=[this](bool wait){checkBattleActivateParameters(wait);};
                        return reflectBattleDamage(battle,battlePersistent,apply);
                    };
                    services.executeScript=[this]{return executeBattleScript();};
                    services.checkEnd=[this] {
                        if(legacyBoundaryValidation_=="BattleScene retained CheckBattleEnd retained before EndBattleMenu victory/defeat ownership: formation 4 from Map 1")
                            throw Unsupported("CheckBattleEnd retained before EndBattleMenu victory/defeat ownership");
                        BattleEndCheckServices ending;ending.activePartyCount=battlePartySlotCount;
                        ending.cancelMenu=[this] {
                            BattleCommandCommitServices commit;
                            commit.releaseMenuList=[this](unsigned i){releaseBattleControlList(battleControls,battleScene,i);};
                            endBattleMenu(battle,battlePersistent,false,commit);record("CheckBattleEnd.EndBattleMenu");
                        };
                        ending.hideStatus=[this](unsigned slot){hideBattleActorStatus(slot);record("CheckBattleEnd.SetChrStatusNoDisp");};
                        return checkBattleEnd(battle,ending);
                    };
                    if(legacyBoundaryValidation_.rfind(battleDefeatLegacyPrefix,0)!=0) services.defeat=[this] {
                        stepBattleScheduleDefeat(battle,[this](int id){return battleSystemMessage(id);});
                    };
                    services.escape=[this] {
                        BattleScheduleEscapeServices escape;
                        escape.endMenu=[this] {endBattleMenu(battle,battlePersistent,false,{});};
                        escape.hideStatus=[this](unsigned slot){hideBattleActorStatus(slot);};
                        escape.reserveSE=[this](int id){scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};};
                        stepBattleScheduleEscape(battle,battlePartySlotCount,battleModels,*scene.effects,escape);
                    };
                    services.victory=[this] {
                        const auto phase=battle.view().i32(0x6e00);
                        if(phase==1) {
                            if(legacyBoundaryValidation_=="BattleScene retained BattleScaduleWin phase 1 requires victory-pose and reward ownership: formation 4 from Map 1")
                                throw Unsupported("BattleScaduleWin phase 1 requires victory-pose and reward ownership");
                            BattleVictoryRewardServices rewards;rewards.activePartyCount=battlePartySlotCount;
                            rewards.pose=[this](unsigned slot) {
                                const auto h=battle.actor(slot).u64(0x648);
                                if(!h || h>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                                    std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(h-1))==scene.effects->objectPool.used.end())
                                    throw Unsupported("BattleScaduleWin victory pose requires the actual object/model owner");
                                auto& m=battleModels[slot];m.placement.flip=0;m.clock.sequence=14;m.clock.phase=0;
                                record("BattleScaduleWin.victoryPose");
                            };
                            rewards.addMoney=[this](std::int32_t amount) {
                                if(!scene.money) throw Unsupported("BattleScaduleWin requires its live wallet owner");
                                scene.money->add(amount);record("BattleScaduleWin.AddMoney");
                            };
                            prepareBattleVictoryRewards(battle,battlePersistent,memberTables,rewards);record("BattleScaduleWin.prepareRewards");return;
                        }
                        if(phase!=0) {
                            if(legacyBoundaryValidation_=="BattleScene retained BattleScaduleWin phase 2 requires EXP/AP distribution and result ownership: formation 4 from Map 1")
                                throw Unsupported("BattleScaduleWin phase 2 requires EXP/AP distribution and result ownership");
                            BattleVictoryContinuationServices end;end.activePartyCount=battlePartySlotCount;
                            end.retainItemResultBoundary=battleItemResultLegacyBoundary(legacyBoundaryValidation_);
                            end.addExp=[this](int slot,int amount){addBattleMemberExp(battlePersistent,party_,memberTables,slot,amount);record("BattleScaduleWin.AddExp");};
                            end.levelUp=[this](int slot){const bool up=levelUpBattleMember(battlePersistent,party_,memberTables,slot,[this](auto& m){refreshBattleMember(battlePersistent,m,memberTables);});record("BattleScaduleWin.LevelUp");return up;};
                            end.topMessage=[this](int id){startBattleTopMessage(battle,battleMessageText(id),-1);};
                            end.apEligible=[this](unsigned slot){const auto h=battle.actor(slot).u64(8);if(!h||!battlePersistent.members.count(int(h-1)))throw Unsupported("AP eligibility requires persistent member ownership");return canBattleMemberReceiveAp(battlePersistent.members.at(int(h-1)).view(),memberTables);};
                            if(!battleVictoryApLegacyBoundary(legacyBoundaryValidation_)) {
                                end.addAp=[this](int slot,int amount){
                                    const bool levelled=addBattleMemberAp(battlePersistent,party_,memberTables,slot,amount);
                                    record("BattleScaduleWin.AddAp");return levelled;
                                };
                                end.learnedEntries=&battlePersistent.learnedEntries;
                                end.jobText=[this](unsigned slot){
                                    const auto h=battle.actor(slot).u64(8);
                                    const auto job=battlePersistent.members.at(int(h-1)).view().u8(0x34);
                                    const auto& name=battleControls.jobs.at(job);
                                    auto text=battleMessageText(0x150);
                                    const auto position=text.find("%s");
                                    if(position==std::string::npos)return name+text;
                                    text.replace(position,2,name);return text;
                                };
                                end.learnedText=[this](int kind,int id){
                                    if(kind==3)return id==1?battleMessageText(0x151):std::string{};
                                    const auto separator=(*banks.language==0||*banks.language==5)?"":" ";
                                    if(kind==1)return battleMessageText(0x13d)+" "+battleControls.abilities.at(id)+separator+battleMessageText(0x107);
                                    const int category=battlePersistent.magic.at(id).view().u8(0x10);
                                    return battleMessageText(0x13e +category)+" "+battleControls.spells.at(id)[0]+separator+battleMessageText(0x106);
                                };
                            }
                            if(phase==2&&battlePersistent.boosts.on(StoryBoosts::reserveShare))shareBoostRewards();
                            stepBattleVictoryContinuation(battle,end);record("BattleScaduleWin.distribute");return;
                        }
                        BattleVictoryServices victory;victory.activePartyCount=battlePartySlotCount;
                        victory.reserveBgm=[this](int id,bool restart){scene.reserveBgm(id,restart);record("BattleScaduleWin.ReserveBGM");};
                        victory.moveHome=[this](unsigned slot) {
                            const auto handle=battle.actor(slot).u64(0x648);
                            if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                                std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                                throw Unsupported("BattleScaduleWin MovePos requires the actual live actor object/model owner");
                            moveBattleActorHome(battle,slot,battleModels[slot],*scene.effects,false);record("BattleScaduleWin.MovePos");
                        };
                        stepBattleVictoryEntry(battle,victory);
                    };
                    services.main=[this,&services] {
                        BattleSchedulerMainServices main;
                        main.activePartyCount=battlePartySlotCount;
                        main.intervalRandom=legacyBoundaryValidation_.rfind("BattleScene retained before CheckChrStatusInterval ailment work: formation ",0)==0?nullptr:&battlePersistent.random;
                        main.fieldElementPalette=[this](unsigned mask,bool expiring){setBattleFieldElementPalette(mask,expiring);};
                        main.record=[this](const char* phase) {record(phase);};
                        main.startScript=[this](unsigned bank,unsigned actor,int mode,int id) {
                            return startNativeBattleScript(battle,battleScene.script,bank,actor,mode,id,
                                [this](const char* phase) {record(phase);});
                        };
                        if(legacyBoundaryValidation_.find("before CheckPlayerAutoCommand confused/berserk ownership")==std::string::npos)
                            main.playerAutoCommand=[this](unsigned k){return checkAutomaticPlayerCommand(k);};
                        if(legacyBoundaryValidation_.find("before CheckEnemyAutoAction confused/berserk ownership")==std::string::npos)
                            main.enemyAutoAction=[this](unsigned k){BattleAutoCommandServices automatic;
                                automatic.hasConfusedScript=[this](int id){const auto& script=battleScene.script;
                                    if(id<0||!script.references||script.bytes.data.empty())throw Unsupported("Enemy Confuse requires the original BSC archive");
                                    record("BufferControl::Get");return script.bytes.sbe16(mainEntry(script.bytes,0,unsigned(id)).record+4)>=0;};
                                return checkBattleEnemyAutoAction(battle,battlePersistent,k,automatic);};
                        main.executeScript=services.executeScript;
                        main.setWaitAnim=services.waitAnimation;
                        main.clearWaitEffect=[this](unsigned slot){clearBattleActorWaitEffect(slot);};
                        if(legacyBoundaryValidation_.find("before CheckChrStatusInterval ailment work")==std::string::npos)
                            main.controlStatus.gradualStone=[this](unsigned k,int step){return advanceGradualStone(k,step);};
                        main.controlStatus.partyUnharmed=battlePersistent.boosts.on(StoryBoosts::noDamage);
                        main.controlStatus.attackFactor=legacyBoundaryValidation_.find("before CheckChrStatusInterval factor status work")==std::string::npos&&legacyBoundaryValidation_.find("before CheckChrStatusInterval active magic status work")==std::string::npos;
                        main.controlStatus.utilityStatuses=legacyBoundaryValidation_.find("before CheckChrStatusInterval timed magic status work")==std::string::npos&&legacyBoundaryValidation_.find("before CheckChrStatusInterval active magic status work")==std::string::npos;
                        main.controlStatus.deadCharacter=[this](unsigned k,bool hook){killBattleActor(k,hook);};
                        main.controlStatus.clearWaitEffect=[this](unsigned k){clearBattleActorWaitEffect(k);};
                        main.checkEnd=services.checkEnd;
                        main.startAction=[this](unsigned slot,int id,bool keep) {
                            BattleActionServices action;action.hideStatus=[this](unsigned k) {hideBattleActorStatus(k);};
                            setBattleStartAction(battle,battlePersistent,slot,id,action,keep);
                        };
                        main.checkCounter=[this,&main] {
                            BattleCounterServices counter;
                            counter.startScript=main.startScript;counter.executeScript=main.executeScript;
                            counter.startAction=main.startAction;
                            counter.counterMessage=[this](int id) {
                                startBattleTopMessage(battle,battleMessageText(id),-1);
                            };
                            return checkBattleCounter(battle,battlePersistent,counter);
                        };
                        main.calcFieldParam=[this] {calcBattleFieldParam(battle,battlePersistent);};
                        main.checkEnemyPosition=[this] {
                            checkBattleEnemyPosition(battle,[this](unsigned slot) {
                                const auto handle=battle.actor(slot).u64(0x648);
                                if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                                    std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                                    throw Unsupported("CheckEnemyPosition requires the live enemy object/model owner");
                                return battleModels[slot].box;
                            });
                        };
                        stepBattleSchedulerMain(battleSchedulerMain,battle,battlePersistent,main);
                    };
                    try {stepBattleSchedulerStart(battleSchedulerStart,battle,services);}
                    catch(const Unsupported& e) {
                        throw Unsupported("BattleScene retained "+std::string(e.what())+": formation "+std::to_string(battle.at(0x7dc4))+" from Map "+std::to_string(battleGame.returnMap));
                    }
                    battleMain.schedulerPending=false;
                }
                if(battle.view().u8(0x7db6)) {
                    bool numbers=false;
                    for(int id:scene.effects->active) {const auto& c=scene.effects->controllers.at(id);if(c.active && !c.releaseProtected && c.notCheckPlaying) numbers=true;}
                    if(!numbers) {
                        for(unsigned slot=0;slot<13;++slot) if(battle.actor(slot).u8(0) && !battle.actor(slot).u8(0x504))
                            setBattleActorWaitAnimation(slot);
                        battle.view().put8(0x7db6,0);
                    }
                }
                const bool bottomMessage=battle.view().u8(0x7d78)!=0;
                BattleMenuServices menu;
                menu.reserveSE=gates.reserveSE;
                menu.reserveSoft=[this](int a,int b) {battleGame.softReservation=std::array<int,2>{a,b};};
                menu.record=[this](const char* phase) {record(phase);};
                menu.waitAnimation=[this](unsigned slot) {
                    setBattleActorWaitAnimation(slot);
                };
                menu.initializeLists=[this] {
                    if(battle.view().u64(0x6e50)!=BattleSceneWork::subListsHandle)
                        throw Unsupported("StartBattleMenu requires actual six command-list owners");
                    initializeBattleControlLists(battleControls,battleScene);
                };
                menu.prepareCommandList=[this] {
                    const auto owner=battleActorSlot(battle.view().u64(0x6e20));
                    if(!owner) throw Unsupported("Command widget member owner");
                    prepareBattleCommandList(battleControls,battleScene,battle,names.members.at(battle.actor(unsigned(*owner)).i32(0x10)));
                    record("BattleMenuExec.SetBtlPlayerCommand");
                };
                menu.updateRows=[this]{updateBattleCommandRows(battleControls,battleScene,battle);};
                menu.firstCommandRow=[this](int row){battleControls.rows[0].cursor=row;};
                menu.startSkill=[&](bool build,bool keep) {
                    if(legacyBoundaryValidation_=="StartSelectCommand requires StartBattleMenuSkill")throw Unsupported(legacyBoundaryValidation_);
                    if(legacyBoundaryValidation_=="Battle spell/category lists are not integrated")throw Unsupported(legacyBoundaryValidation_);
                    if((build&&!(battlePersistent.commands.at(battle.view().i32(0x6e28)).view().u32(0x20)&1U))||(!build&&battle.view().i32(0x6e18)==2))startBattleSpellMenu(battle,battlePersistent,menu,build,keep);
                    else startBattleItemMenu(battle,battlePersistent,menu,build,keep);
                };
                menu.makeItemList=[&] {
                    if(!banks.inventory)throw Unsupported("Battle item menu requires the live inventory");
                    const auto command=battle.view().i32(0x6e28);
                    if(battlePersistent.commands.at(command).view().u32(0x20)!=1)return battleSpellCommandList(battlePersistent,memberTables,battle.actor(unsigned(*battleActorSlot(battle.view().u64(0x6e20)))).i32(0x10),command,banks.inventory->slots.at(banks.inventory->activeBag),menu.itemCount,(battle.actor(unsigned(*battleActorSlot(battle.view().u64(0x6e20)))).u32(0xc0)&0x40000000U)!=0);
                    return battleItemCommandList(battlePersistent,command,banks.inventory->slots.at(banks.inventory->activeBag),menu.itemCount);
                };
                menu.itemCount=[this](int id){
                    if(!banks.inventory || id<0 || id>=640)throw Unsupported("Battle item count owner");
                    return banks.inventory->counts.at(banks.inventory->activeBag).at(id);
                };
                menu.prepareItemList=[this](bool header){prepareBattleItemList(battleControls,battleScene,battle,header,battleMessages().at(0x1b),battleMessages().at(0x1b8));};
                menu.updateItemRows=[&]{updateBattleItemRows(battleControls,battleScene,battle,menu.itemCount);};
                menu.firstItemRow=[this](int id){
                    const auto a=battle.actor(unsigned(*battleActorSlot(battle.view().u64(0x6e20))));auto& r=battleControls.rows.at(a.i32(0x478)+1);
                    const auto it=std::find(r.values.begin(),r.values.end(),id);if(it!=r.values.end())r.cursor=int(it-r.values.begin());
                };
                menu.itemSelection=[&]{return selectBattleItemRow(battleControls,battleScene,battle,menuInput);};
                menu.itemCancel=[&]{return menuInput.cancel;};
                menu.checkSpells=[&]{checkBattleSpellMenu(battle,battlePersistent,menu.updateItemRows);};
                const auto equipmentClass=[this] {
                    const auto slot=battleActorSlot(battle.view().u64(0x6e20));if(!slot)throw Unsupported("Equipment lost its actor");
                    return memberTables.jobs.at(battlePersistent.members.at(battle.actor(unsigned(*slot)).i32(0x10)).view().u8(0x34)).equipClass;
                };
                menu.startEquipment=[&](int hand) {
                    if(legacyBoundaryValidation_=="Battle item Equip header requires equipment-change ownership" || legacyBoundaryValidation_=="Remembered battle item requires equipment-change ownership")throw Unsupported(legacyBoundaryValidation_);
                    if(!banks.inventory)throw Unsupported("Battle equipment requires the live inventory");
                    startBattleEquipmentMenu(battle,battlePersistent,*banks.inventory,equipmentClass(),hand);
                    prepareBattleEquipmentList(battleControls,battleScene,battle,battleMessages().at(0x71),battleMessages().at(0x1b8));
                    updateBattleEquipmentRows(battleControls,battleScene,battle,menu.itemCount);record("BattleMenu.StartBattleMenuEquipChange");
                };
                menu.stepEquipment=[&] {
                    if(menuInput.cancel){menu.reserveSE(1);menu.startSkill(true,true);return;}
                    checkBattleEquipmentMenu(battle,battlePersistent,*banks.inventory,equipmentClass());
                    updateBattleEquipmentRows(battleControls,battleScene,battle,menu.itemCount);
                    const auto selection=selectBattleEquipmentRow(battleControls,battleScene,battle,menuInput);
                    const int hand=battle.view().i32(0x6e18)-4;
                    if(selection.hand){menu.startEquipment(*selection.hand);battleControls.rows[5].cursor=-1;return;}
                    if(selection.useEquipped) {
                        auto a=battle.actor(unsigned(*battleActorSlot(battle.view().u64(0x6e20))));
                        if(selectBattleItem(battle,battlePersistent,menu,a.i32(0x164+4*hand),true))a.put8(0x48c+a.i32(0x478),1);
                    } else if(selection.row && battle.view().u8(0x79cc+*selection.row)) {
                        const int id=battle.view().i32(0x6fcc+4*(*selection.row));const auto result=changeBattleEquipment(battle,battlePersistent,*banks.inventory,memberTables,id);
                        if(result.changed) {
                            checkBattleMenuCommands(battle,battlePersistent,unsigned(*battleActorSlot(battle.view().u64(0x6e20))),menu.updateRows);
                            menu.startSkill(true,false);const auto scroll=battleScene.subLists[5]->scroll;
                            menu.startEquipment(hand);battleScene.subLists[5]->scroll=scroll;
                            record("BattleMenu.EquipmentCommitted");
                        }
                    }
                };
                menu.commandSelection=[&]{return selectBattleCommandRow(battleControls,battleScene,battle,menuInput);};
                battleControls.retainActorSwitchBoundary=legacyBoundaryValidation_.find("BattleMenuMain requires queued actor switching")!=std::string::npos;
                // Left/Right is free only on the command list itself (not in grids or target selection).
                if(!battleControls.retainActorSwitchBoundary) menu.actorSwitch=[&]{const auto v=battle.view();return (pressed&0x50000U) && v.i32(0x6e18)==1 && !v.u8(0x7c4c);};
                const BattleTargetName targetName=[this](int id) {
                    if(id==-6) return battleMessages().at(0x70);
                    if(id==-4 || id==-2) return battleMessages().at(0x1c6);
                    const auto a=battle.actor(unsigned(id));
                    return a.i32(0x14)==0?names.members.at(a.i32(0x10)):battleControls.enemies.at(a.i32(0x10));
                };
                menu.startTarget=[&](unsigned flags) {
                    startBattleTargetSelection(battleControls,battleScene,battle,flags,battlePartySlotCount,battleModels,targetName,battleMessages().at(0x1b8));
                    record("BattleMenuMain.StartSelectTarget");
                };
                menu.selectTarget=[&] {
                    return stepBattleTargetSelection(battleControls,battleScene,battle,battlePartySlotCount,battleModels,targetName,battleMessages().at(0x1b8),menuInput,gates.reserveSE);
                };
                BattleCommandCommitServices commit;
                commit.waitAnimation=menu.waitAnimation;
                commit.clearWaitEffect=[this](unsigned slot){clearBattleActorWaitEffect(slot);};
                menu.clearWaitEffect=commit.clearWaitEffect;
                commit.releaseMenuList=[this](unsigned i){releaseBattleControlList(battleControls,battleScene,i);};
                commit.retainMemorandomBoundary=legacyBoundaryValidation_=="EndBattleMenu Memorandom memory source/model discrepancy";
                menu.endMenu=[&](bool accepted){endBattleMenu(battle,battlePersistent,accepted,commit);record("BattleMenuExec.EndBattleMenu");};
                menu.autoTargets=[this,&gates](int mode,unsigned flags){return battleTargetIDs(battle,gates.activePartyCount,mode,flags,battleModels);};
                menu.commitAutoCommand=[&](unsigned slot,int command){setBattleCommand(battle,battlePersistent,slot,command,commit);};
                if(bottomMessage)execBattleBottomMessage(battle,input.confirm);
                else stepBattleCommandMenu(battle,battlePersistent,memberTables.initial.passives,menu);
                execBattleTopMessageTimer(battle,input.up,gates.reserveSE);record("BattleMain.TopMessageExec");
                finishBattleMainTail(battleMain,battle,*scene.effects,battleModels,battleInit,battleEnemies,
                    resources.palette.controllers,battlePersistent.random,[this](const char* phase) {record(phase);},
                    [this] {battleEffects.checkAnimations(*scene.effects);},
                    [this] {battleEffects.homeAnchors=!legacyEffectAnchors_;
                        battleEffects.exec(*scene.effects,resources,battle,battleModels,[this](int id) {scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};});
                        if(legacyEffectAnchors_&&battleEffects.anchorsDiffered)legacyEffectAnchorsEncountered_=true;},
                    [this](int id) {battleEffects.execDirect(id,*scene.effects,battle,battleModels);});
            } else if(sceneState==3) {
                const auto pressed=keys&~previousBattleKeys_;previousBattleKeys_=keys;
                BattleMainInput input;input.confirm=confirm || (pressed&0x100000U)!=0;
                BattleMainGateServices gates;
                gates.objectsMoving=[this]{return battleMainObjectsMoving(battle,*scene.effects,battleModels,battleInit,battleEnemies);};
                gates.effectsPlaying=[this]{return battleMainEffectsPlaying(*scene.effects);};
                gates.reserveSE=[this](int id){scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};};
                if(!pollBattleMainWait(battle,input,gates)) {
                    // Validate the complete bag update before publishing it, so
                    // a missing later resource retains a recoverable boundary.
                    std::optional<FieldItemInventory> next;
                    if(battle.view().i32(0x6df4)==0) {
                        if(!banks.inventory)throw Unsupported("BattleResult requires original inventory");
                        next=*banks.inventory;
                    }
                    stepBattleItemResult(battle,[&](int id,int count){addEquipmentInventoryItem(*next,battlePersistent,id,count);});
                    if(next)*banks.inventory=std::move(*next);
                    record("BattleResult");
                }
                // State3 deliberately omits BattleMain, the scheduler, message
                // timers and the effect/screen tail (Oracle scene contract).
            } else if(sceneState==4) {
                BattleEndServices ending;
                ending.record=[this](const char* phase){record(phase);};
                ending.endBottomMessage=[this]{endBattleBottomMessage(battle,battleScene.bottomMessageLines);};
                ending.releaseAnimation=[this](unsigned slot,unsigned controller) {
                    // Actor templates650/740 are distinct from the scene
                    // object's embedded animation; that owner survives here.
                    if(slot>=5) releaseBattleModelAnimation(battleEnemies.templates[slot-5].controllers[controller]);
                };
                ending.disposeImages=[this] {resources.disposeBattleImages();};
                ending.reserveBgm=[this](int id,bool restart) {scene.reserveBgm(id,restart);};
                ending.releaseMemoryList5=[this] {
                    // No residual category5 allocation on this route: bottom
                    // strings were freed above and the formation override is
                    // null. BSC/parents use1, effects9, binding lists10, image
                    // loads11; widgets use untracked operator_new/new[].
                    if(battle.party || battle.view().u64(0x8bb8))
                        throw Unsupported("releaseMemoryList5 requires formation-override allocation ownership");
                    if(battleAllocationTags.count || battleAllocationTags.current!=1)
                        throw Unsupported("releaseMemoryList5 reached with an unfinished allocation-category scope");
                    if(battle.view().u64(0x7d80) || battle.view().i32(0x7d88))
                        throw Unsupported("releaseMemoryList5 reached before bottom-message release");
                    for(int i=12;i<512;++i) if(resources.palette.controllers.texture(i).valid)
                        throw Unsupported("releaseMemoryList5 reached before battle texture disposal");
                };
                ending.modeChange=[this](int mode) {
                    battleGame.requested=mode;battleGame.requestFlag=0; // Original ModeChange stores.
                };
                endBattle(battleEnd,battle,battlePersistent,battlePartySlotCount,ending);
            } else throw Unsupported("BattleScene state "+std::to_string(sceneState)+" requires its original lifecycle");
            // GameClass::run synchronizes palette after MainFunc, without the
            // field tail, animation managers or PaletteExec during state1.
            resources.palette.controllers.sync();record("BattleScene.PaletteSync");
            if(battleEnd.completed) {
                // GameClass::run calls ChangeMainFunc after PaletteSync in the
                // SAME frame. Finish EndScene(4) and field construction before
                // another tick; released images must not be drawn as live owners.
                if(battlePersistent.boosts.on(StoryBoosts::healAfter)&&scene.partyMembers)restoreParty();
                leaveBattleScene();++frame;return {FieldOutcome::transition,{}};
            }
            prepareBattleEnemyGroups(battle,[this](unsigned slot) {
                const auto handle=battle.actor(slot).u64(0x648);
                if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                    std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                    throw Unsupported("CalcEnemyGroup requires the live enemy object/model owner");
                return battleModels[slot].box;
            });
            if(sceneState==1) ++battleFade.groupPreparations;
            else ++battleMain.groupPreparations;
            record("BattleScene.prepareEnemyGroups");
            ++frame;return {FieldOutcome::running,{}};
        }
        if(!battleScene.initialized) throw Unsupported("BattleMain requires completed same-frame scene entry");
        if(!battleInit.prefixApplied) {
            // The state0 caller's counter is cleared again by InitBtl itself.
            battle.view().put32(0x7dbc,battle.view().u32(0x7dbc)+1);
            battleGame.softReservation=std::array<int,2>{0,0};record("BattleScene.state0");
            battleAllocationTags.set(5);
            initBattleWorkPrefix(battle,battlePersistent);record("InitBtl.workPrefix");
            // The save has eight cells; Dimensions g_ActivePartyCount is five.
            initBattlePartyPrefix(battle,battlePartySlotCount);record("InitBtlPlayerParam.reset");
            battleInit.prefixApplied=true;
            if(battle.view().u64(0x8bb8)) throw Unsupported("BattleScene::InitBtl requires formation party-override ownership");
        }
        if(!battleInit.partyCompleted) {
            const auto& group=party_.groups.at(party_.active);
            std::shared_ptr<const Bytes> animationBytes;
            const auto animation=[&](unsigned entry) {
                if(!animationBytes) animationBytes=Bytes::shared(root_/"btlanm_sp.dat");
                return std::make_shared<const BattleAnimation>(battleAnimation(*animationBytes,0,entry));
            };
            for(unsigned slot=battleInit.nextPartySlot;slot<battlePartySlotCount;++slot) {
                if(group[slot]!=-1) {
                    const auto object=setBattlePlayerBeforeModel(battle,slot,group[slot],0,battlePartySlotCount,battlePersistent,memberTables,*scene.effects);
                    battleInit.object(slot)=BattlePlayerObject{object,int(slot),group[slot],true,true,false};
                    record("SetBtlPlayerParam.beforeModel");auto& model=battleModels[slot];
                    setBattlePlayerModel(model,battle.actor(slot),battlePersistent.members.at(group[slot]),memberTables,battlePartySlotCount,*scene.effects,resources,animation);
                    record("SetBtlPlayerModel.complete");
                    setBattleStatusPalette(model,battle.actor(slot),resources.palette.controllers,retainStaticCursePalette());record("SetStatusPal.complete");
                    finishBattlePlayer(model,*battleInit.object(slot),battle,battlePersistent);record("SetBtlPlayerParam.complete");
                    battle.view().put32(0x7dfc,battle.view().u32(0x7dfc)+1);
                }
                battleInit.nextPartySlot=slot+1;
            }
            battleInit.partyCompleted=true;record("InitBtlPlayerParam.complete");
            battle.view().put32(0x7e00,0);record("InitBtl.enemyCountReset");
        }
        if(!battleEnemies.completed) {
            const auto count=battle.view().i32(0x6cec);if(count<0 || count>8) throw Unsupported("InitBtl enemy count outside original formation owner");
            std::shared_ptr<const Bytes> animationBytes;
            const auto animation=[&](unsigned entry) {
                if(!animationBytes) animationBytes=Bytes::shared(root_/"btlanm_sp.dat");
                return std::make_shared<const BattleAnimation>(battleAnimation(*animationBytes,0,entry));
            };
            for(unsigned i=battleEnemies.next;i<unsigned(count);++i) {
                battleEnemies.objects[i].emplace();const auto at=0x6cf0+16*i;
                BattleEnemyTimedStatus timedStatus;
                // Sessions archived at the old SetBtlEnemyParam status stop replay to that stop.
                if(legacyBoundaryValidation_.rfind(battleEnemyStatusLegacyPrefix,0)!=0)
                    timedStatus=[this](unsigned slot,unsigned type,int duration){return applyBattleTimedStatus(slot,type,duration);};
                setBattleEnemy(*battleEnemies.objects[i],battleEnemies.templates[i],battleModels[5+i],battle,5+i,
                    battle.view().i32(at),battle.view().i32(at+4),battle.view().i32(at+8),battle.view().i32(at+12),
                    battlePersistent,*scene.effects,resources,animation,timedStatus);
                record("SetBtlEnemyParam.complete");battleEnemies.next=i+1;
            }
            battleEnemies.completed=true;record("InitBtl.enemiesComplete");
        }
        if(!battleInit.statusCompleted) {
            initBattleStatus(battle,battlePartySlotCount,battlePersistent.random,[this](unsigned slot)->const MemberStatusImage* {
                const auto handle=battle.actor(slot).u64(8);
                if(!handle || handle>std::uint64_t(INT32_MAX)+1) return nullptr;
                const auto it=battlePersistent.members.find(int(handle-1));
                return it==battlePersistent.members.end()?nullptr:&it->second;
            });
            record("InitBtlStatus.complete");
            initBattleAmbushDebt(battle);record("InitBtl.ambushDebt");
            battleInit.statusCompleted=true;
        }
        if(!battleInit.backgroundCompleted) {
            if(!resources.loadBattleBackgroundImage(battle.view().i32(0x7dc8),battle.view().i32(0x7dcc)))
                throw Unsupported("InitBtl background load produced no native texture12 image");
            battleInit.backgroundCompleted=true;record("InitBtl.backgroundTexture12");
        }
        if(!battleInit.fieldElementReset) {
            resetBattleFieldElement(battle);battleInit.fieldElementReset=true;record("InitBtl.fieldElementReset");
        }
        if(!battleInit.formationInitChecked) {
            const auto entry=battleFormationInitEntry(battle,battleScene.script.bytes);
            if(entry&&legacyBoundaryValidation_.rfind(battleFormationInitLegacyPrefix,0)==0)
                throw Unsupported(std::string(battleFormationInitLegacyPrefix)+std::to_string(battle.view().i32(0x8bc0))+" payload "+std::to_string(*entry));
            const bool invoked=runBattleFormationInit(battleInit,battle,battleScene.script.bytes,
                [this](unsigned slot,int script){return startNativeBattleScript(battle,battleScene.script,0,slot,0,script,[this](const char* phase){record(phase);});},
                [this]{executeBattleScript();});
            record(invoked?"InitBtl.formationInitHookComplete":"InitBtl.formationInitHookAbsent");
        }
        if(!battleAppearance.completed) {
            BattleAppearanceTimedStatus timedStatus;
            if(legacyBoundaryValidation_.rfind(battleAppearanceStatusLegacyPrefix,0)!=0)
                timedStatus=[this](unsigned slot,unsigned type,int duration){return applyBattleTimedStatus(slot,type,duration);};
            appearBattleCharacters(battleAppearance,battle,battlePartySlotCount,0,battleModels,*scene.effects,resources.palette.controllers,timedStatus);
            record("AppearBtlCharacter.complete");
        }
        if(!battleEnemyRowsChecked) {
            checkBattleEnemyPosition(battle,[this](unsigned slot) {
                const auto handle=battle.actor(slot).u64(0x648);
                if(!handle || handle>scene.effects->objects.size() || !modelPayload(battleModels[slot]) ||
                    std::find(scene.effects->objectPool.used.begin(),scene.effects->objectPool.used.end(),int(handle-1))==scene.effects->objectPool.used.end())
                    throw Unsupported("CheckEnemyPosition requires the live enemy object/model owner");
                return battleModels[slot].box;
            });
            battleEnemyRowsChecked=true;record("CheckEnemyPosition.complete");
        }
        if(!battleStartATB.completed) {
            setBattleStartATB(battleStartATB,battle,battlePartySlotCount,battlePersistent.random,{});
            record("SetStartATB.complete");
        }
        finishBattleInitTail(battleInitTail,battle,scene,battleAllocationTags,*scene.effects,
            battleModels,battleInit,battleEnemies,[this](const char* phase){record(phase);});
        resources.palette.controllers.sync();record("BattleScene.PaletteSync");
        // BattleScene state0 returns after InitBtl. Requested state1 is applied
        // by the next caller frame, never by the initializer itself.
        ++frame;return {FieldOutcome::running,{}};
    }
    scene.heldKeys=keys;
    const auto menuPressed=keys&~previousMessageKeys_;
    scene.messageInput={confirm || (keys&~previousMessageKeys_&0x1f03feU)!=0,0,0,0,keys};
    previousMessageKeys_=keys;
    if(scene.nameInput.active) {
        scene.nameInput.tick(scene.nameAction!=FieldNameAction::none?scene.nameAction:scene.messageInput.key?FieldNameAction::accept:FieldNameAction::none,names,
            [this](int id){scene.apply(FieldService{{0,0,0},0x36,{id}});});
        scene.nameAction=FieldNameAction::none;
        ++frame;return {FieldOutcome::waiting,{}};
    }
    if(worldMap) {
        // MenuFunc -> ExecWorldMap; 1 ends the menu and the field resumes at mode 0x31000.
        if(worldMap->step(menuPressed|(confirm?0x100000U:0U),[this](int id){scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};})) {
            worldMap.reset();record("WorldMap.end");
        } else refreshWorldMapIcons(*worldMap);
        ++frame;return {FieldOutcome::waiting,{}};
    }
    if(clearSave) {
        advanceClearSave(menuPressed|(confirm?0x100000U:0U));
        if(battleGame.current==1)return {FieldOutcome::transition,{}};
        ++frame;return {FieldOutcome::waiting,{}};
    }
    if(scene.helpInput.active) {
        const auto pressed=menuPressed|(confirm?0x100000U:0U);
        scene.helpInput.tick({pressed,pressed},scene.helpCatalog,[this](int id){scene.apply(FieldService{{0,0,0},0x36,{id}});});
        if(scene.helpInput.stage==1) {
            if(pressed&0x20000U) scene.helpInput.scrollBy(-24,scene.helpCatalog);
            if(pressed&0x80000U) scene.helpInput.scrollBy(24,scene.helpCatalog);
        }
        ++frame;return {FieldOutcome::waiting,{}};
    }
    FieldDispatch result{FieldOutcome::running,{}};FieldModeServices modes;
    // Original table at ELF0x318d04: the name-entry sub-mode is MenuClass mode15.
    modes.menuTable={0,7,13,15,11};
    const auto& group=party_.groups.at(party_.active);const auto member=std::find_if(group.begin(),group.end(),[](int id){return id!=-1;});
    modes.controlPosition=member==group.end()?0:int(member-group.begin()); // GetControlMemberPos returns0 for an empty group too.
    modes.call=[this,menuPressed,confirm](const std::string& name,const std::vector<int>& args) {
        if(name=="FieldClass::UpdateSoftkey") return 0; // PC presentation has no Android soft-key widgets.
        if(name=="FieldClass::IsMessageActive")return int(scene.message.scriptActive());
        if(name=="SoundCtrlClass::IsPlayBGM")return int(scene.musicPlaying());
        if(name=="FieldClass::MoveMessage") {
            scene.message.typingAssist=assists.text;
            scene.message.advance(constants_,scene.messageInput,scene.nextFrameTriggers);
            scene.heldKeys=scene.messageInput.keys;return 0;
        }
        if(name=="MenuClass::MenuInit") {
            if(args.at(0)==0){fieldMenu.open(root_,scene.partyMembers->ids(),battlePersistent,memberTables);if(debugProfile)labelDebugMenuCatalog(fieldMenu);fieldMenu.itemsEnabled=fieldItemsRequested_;fieldMenu.magicEnabled=fieldMagicRequested_;fieldMenu.equipmentEnabled=fieldEquipmentRequested_;fieldMenu.equipmentAutoEnabled=fieldEquipmentAutoRequested_;fieldMenu.systemEnabled=fieldSystemRequested_;fieldMenu.formationEnabled=fieldFormationRequested_;fieldFormationRequested_=false;fieldMenu.abilityEnabled=fieldAbilityRequested_;fieldAbilityRequested_=false;fieldMenu.jobEnabled=fieldJobRequested_;fieldJobRequested_=false;fieldMenu.restItemsEnabled=fieldRestRequested_;fieldRestRequested_=false;fieldMenu.configSoundtrackDisplay=fieldSystemSoundtrack_;fieldSystemRequested_=false;if(fieldMenu.systemEnabled)allowFieldSave();fieldItemsRequested_=fieldMagicRequested_=fieldEquipmentRequested_=fieldEquipmentAutoRequested_=false;record("FieldMenu.open");return 0;}
            if(args.at(0)==7) {
                // Op 0x16: MenuInit(7) opens the menu on the Formation screen (+0xc/+0x10/+0x14 = 7,
                // InitMenuMode(7, first, reset)). Leaving it shows the main menu (FormationFunc's
                // cancel requests mode 0); cancelling there closes it (MenuSelectFunc returns 1).
                // A script-opened menu offers every screen FFSeraph owns (the full desktop profile).
                if(!scene.partyTable)throw Unsupported("Formation requires actual party table ownership");
                fieldMenu.open(root_,scene.partyMembers->ids(),battlePersistent,memberTables);if(debugProfile)labelDebugMenuCatalog(fieldMenu);
                fieldMenu.itemsEnabled=fieldMenu.magicEnabled=fieldMenu.equipmentEnabled=fieldMenu.equipmentAutoEnabled=true;
                fieldMenu.systemEnabled=fieldMenu.formationEnabled=fieldMenu.abilityEnabled=fieldMenu.jobEnabled=fieldMenu.restItemsEnabled=true;
                fieldMenu.configSoundtrackDisplay=fieldSystemSoundtrack_;
                allowFieldSave();
                auto v=fieldMenu.state.view();v.put32(0xc,7);v.put32(0x10,7);v.put32(0x14,7);
                int model=-1;
                FieldFormationServices formation{*scene.partyTable,[this,&model](const std::string& hook,int a,int b){
                    if(hook=="SE")scene.soundEffectReservation=FieldSoundEffectReservation{a,2,true,false};
                    else if(hook=="ReserveSoft")battleGame.softReservation=std::array<int,2>{a,b};
                    else if(hook=="JobModel")model=a;
                    else if(hook=="SetAnimeID"&&model>=0)fieldMenu.models.at(unsigned(model)).clock.sequence=a;
                }};
                openFieldFormation(v,formation,true,true,fieldFormationPartySize);fieldMenu.formationWidget={};
                record("FieldMenu.openFormation");return 0;
            }
            if(args.at(0)==11) {scene.helpInput.open();record("HelpMenu.open");return 0;}
            if(args.at(0)==13&&fieldShop) {fieldShop->open();record("FieldShop.open");return 0;}
            if(args.at(0)==16) {
                // Op 0xaa: SetWorldMapParam then CreateWorldMapPlaceList(0) on the Town tab.
                worldMap=makeWorldMap();
                record("WorldMap.open");return 0;
            }
            if(args.at(0)!=15) throw Unsupported("Live menu kind "+std::to_string(args.at(0))+" requires its native owner");
            scene.nameInput.open();return 0;
        }
        if(name=="FieldClass::SetControlMember") {
            setControlMember(args.at(0));return 0;
        }
        if(name=="GameClass::StartSaveScene") {
            // The original leaves the field for the numbered save scene and resumes at mode 0x31000.
            // Here the host shows its save page; the field waits until it acknowledges.
            if(menuHostAction!=FieldMenuHostAction::none||clearSave)throw Unsupported("Save scene opened over a pending host request");
            if(args.at(0)==5){clearSave.emplace();record("SaveScene.start5");return 0;}
            if(args.at(0)!=0)throw Unsupported("Save scene kind "+std::to_string(args.at(0))+" requires its native owner");
            saveSceneOpen_=true;menuHostAction=FieldMenuHostAction::save;record("SaveScene.start");return 0;
        }
        if(name=="FieldClass::MoveConnect") {
            if(!scene.connect) throw Unsupported("Live pause mode requires FieldClass::MoveConnect provider");
            const bool prologue=mapId==9&&scene.connect->scenario==0&&scene.connect->type==0;
            const bool interactive=prologue&&!legacyChapterGate_;
            if(prologue&&legacyChapterGate_&&scene.connect->next==2)legacyChapterGateEncountered_=true;
            const bool busy=interactive?fieldMoveConnect(*scene.connect,menuPressed|(confirm?0x100000U:0U)):fieldMoveConnect(*scene.connect);
            modeWork.connectResult=scene.connect->current;
            if(chapterGateSaving())menuHostAction=FieldMenuHostAction::save;
            if(!busy)record("ConnectPause.end");
            return int(busy);
        }
        if(name=="GameClass::SetWipe") {
            // Field end (mode 0x101000): the wipe ends in main function args[0]; 1 is TitleScene.
            // The 16-frame wipe itself is presentation: the field does not run during it.
            if(args.at(0)!=1||args.at(1)!=0||args.at(2)!=0)
                throw Unsupported("Field end to main function "+std::to_string(args.at(0))+" requires its native owner");
            if(battleGame.requestFlag)throw Unsupported("Field end over a pending game scene change");
            battleGame.requested=1;battleGame.requestFlag=1;record("SetWipe.Title");return 0;
        }
        if(name=="FieldClass::ReleaseMiniMap") return 0; // Verified original returns without freeing texture110.
        if(name=="FieldClass::LoadMiniMap") {resources.loadMiniMap(map,chipAttributes,constants_);work.miniMap[29]=110;return 0;}
        throw Unsupported("Live pause mode requires "+name+" provider");
    };
    modes.updateInit=[this]{record("UpdateMode.InitInit");initInit();};
    modes.end=[this,&modes]{fieldModeEnd(*scene.eventMode,modeWork,modes.call);};
    modes.init=[this,&result]{transition();resources.palette.controllers.sync();result={FieldOutcome::transition,{}};};
    modes.battle=[this,&result] {
        if(!scene.encounterEffect || !scene.mapChange) throw Unsupported("Battle pause requires actual field encounter/map owners");
        FieldBattlePauseServices services;
        services.play=[this](int bank,int id)->std::optional<int> {
            encounterController=effectPlayer.playEncounter(bank,id);
            if(encounterController<0) return {};return scene.effects->controllers.at(std::size_t(encounterController)).duration;
        };
        // MtxEfcEventCtrl::Initialize. Category1 event-layer colours/values
        // belong to the documented presentation seam, not gameplay dispatch.
        services.initializeEvents=[this] {
            encounterPresentationWork={};
            for(unsigned i=0x0c/4;i<=0x18/4;++i) encounterPresentationWork[i]=0x3f800000;
            for(unsigned i=0x20/4;i<=0x2c/4;++i) encounterPresentationWork[i]=0x3f800000;
        };
        services.execute=[this]{scene.effects->executeControlled(encounterController);};
        services.release=[this]{scene.effects->releaseControlled(encounterController);encounterController=-1;record("ReleaseEncounterEffect");};
        services.sound=[this](int id){scene.apply(FieldService{{0,0,0},0x36,{id}});};
        services.modeChange=[this](int mode){battleGame.requested=mode;battleGame.requestFlag=1;};
        const auto mode=scene.eventMode->current;
        fieldBattlePause(*scene.eventMode,*scene.encounterEffect,battleGame,mapId,encounterEffectOwned,*scene.mapChange,scene.nextFrameTriggers,services);
        if(mode==0x40000) record("ModeBattlePause.init");
        if(mode==0x40004) record("SetWipe.Battle");
        result={FieldOutcome::transition,{}};
    };
    modes.main=[this,confirm,menuPressed,dash,safeShortWalk,scriptButtonOnly,&result] {
        scene.retainMapNameBoundary=legacyBoundaryValidation_.rfind("Unimplemented field opcode 2 at event ",0)==0;
        scene.retainFlashBoundary=legacyBoundaryValidation_.rfind("Unimplemented field opcode 43 at event ",0)==0;
        scene.retainDialogueControlBoundary=legacyBoundaryValidation_.rfind("Unimplemented field opcode 48 at event ",0)==0||legacyBoundaryValidation_.rfind("Unimplemented field opcode 49 at event ",0)==0;
        scene.retainYesNoBoundary=legacyBoundaryValidation_.rfind(fieldYesNoLegacyPrefix,0)==0;
        scene.retainFillRectBoundary=legacyBoundaryValidation_.rfind(fieldFillRectLegacyPrefix,0)==0;
        scene.retainShopBoundary=legacyBoundaryValidation_.rfind(fieldShopLegacyPrefix,0)==0;
        scene.retainScreenFilterBoundary=legacyBoundaryValidation_.rfind(fieldScreenFilterLegacyPrefix,0)==0;
        scene.retainActorParametersBoundary=legacyBoundaryValidation_.rfind(fieldActorParametersLegacyPrefix,0)==0;
        scene.retainOpcodeBoundary=fieldLegacyUnsupportedOpcode(legacyBoundaryValidation_);scene.saveSceneOwned=true;
        if(!scene.connect)scene.connect.emplace();
        if(!scene.partyConfig)scene.partyConfig=[this](unsigned flags,int side,int bag) {
            // FFOracle events.md "Op 0x71": bit 0 SetUsePartyNumber + InitControlMember, bit 1 SetUseItemBagNo.
            if((flags&1) && (side<0 || side>=int(party_.groups.size()))) throw Unsupported("Party side outside the original three tables");
            if((flags&2) && (bag<0 || !scene.money || !banks.inventory || bag>=int(scene.money->wallets.size()) ||
                bag>=int(battlePersistent.sharedAbilities.size()) || bag>=int(battlePersistent.sharedMagic.size()) ||
                bag>=int(banks.inventory->counts.size()) || (bag==2&&legacyBoundaryValidation_==fieldItemBagLegacyBoundary)))
                throw Unsupported(fieldItemBagLegacyBoundary);
            if(flags&1) {
                party_.active=unsigned(side);
                const auto& group=party_.groups.at(party_.active);
                const auto member=std::find_if(group.begin(),group.end(),[](int id){return id!=-1;});
                setControlMember(member==group.end()?0:int(member-group.begin()));
                record("PartyConfig.side");
            }
            if(flags&2) {
                banks.inventory->activeBag=unsigned(bag);scene.money->side=unsigned(bag);battlePersistent.bagSide=unsigned(bag);
                record("PartyConfig.bag");
            }
        };
        if(!scene.layerScrollSpeed)scene.layerScrollSpeed=[this](unsigned layer,int x,int y) {
            if(layer>=scroll.size()) throw Unsupported("Layer scroll speed outside the loaded map layers");
            scroll[layer].speed4096={x,y};
        };
        banks.retainSpecialReadBoundary=legacyBoundaryValidation_.rfind("Unspecified field special-variable read",0)==0;
        banks.retainItemAppearanceBoundary=legacyBoundaryValidation_==fieldItemAppearanceLegacyBoundary;
        scene.view.retainLegacyOverheadBoundary=legacyBoundaryValidation_==fieldMapFlagsLegacyBoundary;
        scene.view.retainLegacyTimedOblique=legacyBoundaryValidation_.rfind("Timed oblique changes require frame and wait ownership",0)==0;
        scene.effects->retainLegacyAttachmentBoundary=legacyBoundaryValidation_==fieldAttachedEffectLegacyBoundary;
        scene.effects->retainLegacyAttachedAnimationBoundary=legacyBoundaryValidation_==fieldAttachedAnimationLegacyBoundary;
        scene.effects->retainLegacyNestedBoundary=legacyBoundaryValidation_==fieldNestedEffectLegacyBoundary;
        scene.effects->retainLegacyEffectPaletteBoundary=legacyBoundaryValidation_==fieldEffectPaletteLegacyBoundary;
        scene.effects->acquireTexture=[this](const EffectImageKey& key){
            return key.bank==EffectImageKey::characterBank?resources.acquireCharacterEffectImage(key.entry):
                resources.acquireEffectImage(root_,key.bank,key.entry,key.variant);
        };
        scene.effects->retainLegacyBoundObjectBoundary=legacyBoundaryValidation_==fieldBoundObjectImageLegacyBoundary||legacyBoundaryValidation_==fieldBoundObjectUpdateLegacyBoundary;
        scene.effects->legacyBindingBoundary=(fieldScreenLogoLegacyBoundary(legacyBoundaryValidation_)||fieldTitleCardLegacyBoundary(legacyBoundaryValidation_)||fieldScreenRectLegacyBoundary(legacyBoundaryValidation_)||fieldCoordinateAnimationLegacyBoundary(legacyBoundaryValidation_))?legacyBoundaryValidation_:std::string{};
        scene.moveMapName=[this,menuPressed]{const bool ended=std::any_of(scene.nextFrameTriggers.begin(),scene.nextFrameTriggers.end(),[](const auto& t){return t.type==0x13&&t.parameter==0;});fieldMoveMapName(work.mapNameEnabled,menuPressed,ended,ended?banks.variable(0,constants_.u8(0x2f)):0,constants_.u8(0x87));};
        const auto& player=actors->at(0);
        const bool moveEnded=std::any_of(scene.nextFrameTriggers.begin(),scene.nextFrameTriggers.end(),[](const FieldTrigger& t){return t.type==0x13 && t.parameter==0;});
        const bool selectPressed=!scriptButtonOnly&&(confirm||(menuPressed&0x100020U)!=0);
        result=loop->tick(banks,fieldRangeTriggers(local,banks,player[A::layer],player[A::x],player[A::y],moveEnded,selectPressed),scene);
        if(scene.eventMode->next==0x40000) {
            encounterLocation=loop->trace().back();encounterMembers.clear();
            const auto& group=party_.groups.at(party_.active);
            std::copy_if(group.begin(),group.begin()+battlePartySlotCount,std::back_inserter(encounterMembers),
                [](int id){return id!=-1;});
            record("ScriptEncount");
        }
        if(result.service) {pendingService=result.service;throw Unsupported("Live service requires native owner at event "+std::to_string(result.service->location.event)+" block "+std::to_string(result.service->location.block)+" offset "+std::to_string(result.service->location.sourceOffset)+" opcode "+std::to_string(result.service->opcode));}
        moveActors(dash&&scene.eventMode->current==0x20000&&scene.eventMode->next==0x20000,safeShortWalk);
        if(banks.system5) banks.system5=fieldCalculate(*banks.system5,2,1);
        if(banks.system7 && *banks.system7>1)fieldScene.fbd0=0;
        if(banks.system7) banks.system7=fieldCalculate(*banks.system7,2,1);
        scene.finishFrame(confirm,[this]{moveView();});scene.heldKeys=scene.messageInput.keys;
        // MoveMapProcess follows palette execution, using this frame's current
        // view mode. Deferred view changes are committed later by SceneMain.
        if(work.miniMapMode==1) {fieldMoveOblique(work.selection,scene.nextFrameTriggers);fieldMoveMapZoom(work.selection,scene.nextFrameTriggers);}
        auto& mode=*scene.eventMode;
        if(mode.current==0x20101 && scene.yesNo.advance(menuPressed,confirm,scene.message,scene.nextFrameTriggers)) {
            mode.next=0x20000;mode.nextParameter=0;
        }
        if(mode.current==0x20100 && (std::uint32_t(mode.next)^std::uint32_t(mode.current))<65536 && !loop->rootWaiting(mode.currentParameter)) {mode.next=0x20000;mode.nextParameter=0;}
        modeWork.mainFrames=fieldCalculate(modeWork.mainFrames,1,1);
        fieldScene.fbd0+=1;
        finishPlayerInput(selectPressed);
    };
    fieldModeFrame(*scene.eventMode,modeWork,banks,constants_,work.miniMapMode,work.nextMiniMapMode,scene.nextFrameTriggers,modes);
    if(battleGame.requestFlag && battleGame.current==3 && battleGame.requested==1)enterTitleScene();
    if(battleGame.requestFlag) {
        if(battleGame.current!=3 || battleGame.requested!=4)
            throw Unsupported("Game scene change requires a fresh native battle lifecycle");
        resources.palette.controllers.sync();record("FieldScene.PaletteSync");
        scene.soundEffectReservation=FieldSoundEffectReservation{0,2,true,false};record("ChangeMainFunc.ReserveSE0");
        scene.secondarySoundEffectReservation=FieldSoundEffectReservation{0,2,true,false};record("ChangeMainFunc.ReserveSE2_0");
        battleOpeningStage=renderFieldStory(*this,constants_);endFieldScene();enterBattleScene();
        battleGame.previous=battleGame.current;battleGame.current=battleGame.requested;battleGame.requestFlag=0;
        record("ChangeMainFunc.complete");
    }
    ++frame;return result;
    } catch(const Unsupported& e) {retainedBoundary=e.what();throw;}
}
}
