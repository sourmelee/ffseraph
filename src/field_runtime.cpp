#include "field_runtime.h"
#include "field_event_reference.h"
#include "field_actors.h"
#include "field_actor_commands.h"
#include "field_party_reference.h"
#include "battle_state.h"
#include <algorithm>
#include <limits>

namespace seraph {
void FieldSceneServices::stopSecondarySound(){
    if(!secondarySoundEffectReservation)secondarySoundEffectReservation=FieldSoundEffectReservation{};
    auto& r=*secondarySoundEffectReservation;r.kind=-1;r.id=0;r.pending=true;
}
void FieldMoney::add(std::int32_t amount) {
    if(side>=wallets.size()) throw Unsupported("Money side outside original three wallets");
    wallets[side]=std::clamp(fieldCalculate(wallets[side],1,amount),0,99999999);
}
namespace {
std::size_t bounded(int index,std::size_t size,const char* label) {
    if(index<0 || std::size_t(index)>=size) throw Unsupported(label);
    return std::size_t(index);
}
std::int32_t signedWord(std::uint32_t value) {
    return value<=0x7fffffffU ? std::int32_t(value) : std::int32_t(std::int64_t(value)-0x100000000LL);
}
std::int32_t known(const std::optional<std::int32_t>& value) {
    if(!value) throw Unsupported("Field special variable has no established state");
    return *value;
}
}
FieldBanks::FieldBanks(int basePage):basePage_(basePage),page_(basePage) {
    bounded(basePage,6,"Field base page outside original six pages");
}
std::int32_t FieldItemInventory::stock(int item) const {
    // GetItemData is called even though type3 does not dereference its record.
    const auto id=bounded(item,640,"Item reference outside original640 records");
    if(id>=catalog.size()) throw Unsupported("Item reference requires loaded item catalog");
    const auto bag=bounded(int(activeBag),counts.size(),"Item reference outside original three bags");
    return slots[bag][id]==-1?0:counts[bag][id];
}
FieldItemInventory newGameFieldItems(const ScenarioStart& scenario,const Bytes& boot) {
    FieldItemInventory items;items.catalog=equipmentRecords(boot);
    if(items.catalog.size()!=640) throw Unsupported("Live New Game requires original640 item records");
    // LoadScenarioData tail+8 -> GameClass1a0e0 -> active pointers25338/25340.
    items.activeBag=scenario.tail[8];bounded(int(items.activeBag),3,"Scenario item bag outside original three bags");
    return items; // InitGameData memset21734,0,3c00: both arrays are zero, not -1.
}
void FieldBanks::resetForMapSelect() {
    // InitFlagAndVariableOfSelect iterates six pages, but all three target
    // banks are unpaged. Work indices32..511 alias persistent bank1 pages.
    flags2_.fill(0);vars3_.fill(0);
    std::fill_n(workAndPages_.begin(),32,0);
}
void FieldBanks::resetForReload() {std::fill_n(workAndPages_.begin(),32,0);}
void FieldBanks::resetForLoad() {
    // InitFlagAndVariableOfLoad clears the scratch banks only; every saved
    // page, flag bank 2 and variable bank 3 survive (formats/events.md ModeInit).
    flags0_.fill(0);vars0_.fill(0);std::fill_n(workAndPages_.begin(),32,0);
}
void FieldBanks::resetForStoryLoad(int basePage) {
    bounded(basePage,flags1_.size(),"Field base page outside original six pages");
    resetForMapSelect();
    resetForLoad();
    for(auto& flags:flags1_)flags[0]&=~1U;
    basePage_=page_=basePage;
}
std::uint32_t fieldKeyPush(std::uint32_t& held) {
    static constexpr std::uint32_t observed[]{0x20004,0x80100,0x10010,0x40040,0x100020,0,0x200000,0x400000};
    std::uint32_t result=0;
    for(unsigned i=0;i<8;++i) if(held&observed[i]) {result|=1U<<i;held|=1U<<i;}
    return result;
}
void FieldScriptKeys::advance(std::uint32_t next,std::uint32_t pressed) {
    // GameClass::SetKeyData starts a four-tick delay when a new key is
    // pressed. It repeats each tick after that while the full mask matches.
    held=next;trigger=pressed;repeat=pressed;
    if(pressed) {
        repeatSource_=pressed;framesToRepeat_=4;
    } else if(held&&held==repeatSource_) {
        if(framesToRepeat_>0)--framesToRepeat_;
        if(!framesToRepeat_) {repeat=held;framesToRepeat_=1;}
    }
}
void FieldFade::set(int newMode,int newType,std::uint32_t rgba,std::int32_t ticks) {
    state=nextState=1;mode=newMode;type=newType;color=type==0 ? rgba : 0;
    duration=ticks;progress=mode==1 ? duration : 0;
}
void FieldFade::advance(std::vector<FieldTrigger>& triggers,unsigned* overflow) {
    state=nextState;
    auto add=[&](int trigger){if(triggers.size()<32) triggers.push_back({trigger,0});else if(overflow) ++*overflow;};
    if(state==1) nextState=2;
    if(state==2 && mode==1) {
        progress=signedWord(std::uint32_t(progress)-1U);
        if(progress==0) {*this={};add(6);add(4);}
    } else if(state==2 && mode==0) {
        progress=signedWord(std::uint32_t(progress)+1U);
        if(progress==duration) {nextState=3;add(5);add(4);}
    }
    if(flashCount>0 && --flashCount==0) add(0xd);
}
std::uint32_t& FieldBanks::flagWord(int bank,int index) {
    static constexpr std::array<int,6> sizes{128,512,96,512,32,32};
    auto b=bounded(bank,sizes.size(),"Unknown field flag bank");
    auto i=bounded(index,sizes[b],"Field flag index outside owned bank")/32;
    switch(bank) {
    case 0:return flags0_[i];
    case 1:return flags1_[bounded(page_,6,"Invalid field page")][i];
    case 2:return flags2_[i];
    case 3:return flags3_[bounded(page_,6,"Invalid field page")][i];
    case 4:return flags4_[bounded(page_,6,"Invalid field page")];
    default:return flags5_;
    }
}
bool FieldBanks::flag(int bank,int index) const {
    return (const_cast<FieldBanks*>(this)->flagWord(bank,index)>>(index&31)&1)!=0;
}
void FieldBanks::setFlag(int bank,int index,bool value) {
    auto& word=flagWord(bank,index); auto mask=std::uint32_t(1)<<(index&31);
    word=value ? word|mask : word&~mask;
}
std::int32_t& FieldBanks::variableCell(int bank,int index) {
    switch(bank) {
    case 0:return vars0_[bounded(index,vars0_.size(),"Field global variable out of bounds")];
    case 1:return workAndPages_[32+80*bounded(page_,6,"Invalid field page")+bounded(index,80,"Field page variable out of bounds")];
    case 2:return workAndPages_[bounded(index,workAndPages_.size(),"Field work variable outside verified contiguous storage")];
    case 3:return vars3_[bounded(index,vars3_.size(),"Field map variable out of bounds")];
    case 4:return vars4_[bounded(page_,6,"Invalid field page")][bounded(index,8,"Field page-local variable out of bounds")];
    default:throw Unsupported("Unknown field variable bank");
    }
}
std::int32_t FieldBanks::variable(int bank,int index) const {
    if(bank!=5) return const_cast<FieldBanks*>(this)->variableCell(bank,index);
    switch(index) {
    case 0:return known(messageBank);
    case 2:return page_;
    case 3:return known(story);
    case 4:{ const auto id=known(language); return id==5 ? 1 : id; } // GameClass+0xc, Korean uses English asset branch.
    case 5:return known(system5);
    case 6:return known(system6);
    case 7:return known(system7);
    case 8:return 1;
    default:
        // FieldClass::GetVariable (libjniproxy.so_new.c:133735): any other bank-5 index prints a
        // diagnostic and reads 0.
        if(retainSpecialReadBoundary)throw Unsupported("Unspecified field special-variable read");
        return 0;
    }
}
void FieldBanks::setVariable(int bank,int index,std::int32_t value) {
    if(bank!=5) { variableCell(bank,index)=value; return; }
    switch(index) {
    case 0:messageBank=value;break;
    case 2:page_=value<255 ? value : basePage_;break;
    case 3:story=value;break;
    case 5:system5=value;break;
    case 6:system6=int(value!=0);break;
    case 7:system7=value;break;
    default:break; // SetVariable's original special-bank default is a no-op.
    }
}
FieldBanks scenarioFieldBanks(const ScenarioStart& scenario,int scenarioId) {
    // LoadScenarioData metadata+7 -> GameClass+1a050[scenario] -> base/current page.
    FieldBanks state(scenario.metadata[7]); state.messageBank=scenarioId;
    return state;
}
bool fieldCompare(std::int32_t a,int op,std::int32_t b) {
    switch(op) {
    case 0:return a==b;
    case 1:case 8:return a!=b;
    case 2:return a>b;
    case 3:return a<b;
    case 4:return a>=b;
    case 5:return a<=b;
    case 6:return (std::uint32_t(a)&std::uint32_t(b))!=0;
    case 7:return a!=0 || b!=0;
    default:return false;
    }
}
int fieldCalculate(std::int32_t a,int op,std::int32_t b) {
    const auto ua=std::uint32_t(a),ub=std::uint32_t(b);
    switch(op) {
    case 0:return b;
    case 1:return signedWord(ua+ub);
    case 2:return signedWord(ua-ub);
    case 3:return signedWord(ua*ub);
    case 4:return b==0 ? 0 : signedWord(std::uint32_t(std::int64_t(a)/b));
    case 5:return b==0 ? 0 : std::int32_t(std::int64_t(a)%b);
    case 6:return signedWord(ua&ub);
    case 7:return signedWord(ua|ub);
    case 8:return signedWord(ua^ub);
    default:return 0; // Unlike BSC CALC, invalid field calculations write zero.
    }
}
std::int32_t fieldEncounterReference(const FieldMapReferences& map,int area,int element) {
    const auto flat=signedWord(std::uint32_t(area)*6U+std::uint32_t(element));
    if(flat<0 || std::size_t(flat)>=map.areas.size()*6)throw Unsupported("Encounter reference outside the loaded area table");
    return map.areas[std::size_t(flat)/6][std::size_t(flat)%6];
}
void fieldMoveTimer(FieldScriptTimer& t,std::int32_t maximum) {
    // FieldClass::MoveTimer (libjniproxy.so_new.c:131939; FFOracle scheduler.py move_timer).
    std::uint8_t flags=t.flags;
    if(!(flags&2))return;
    if(flags&1) {
        const auto step=std::max(fieldCalculate(t.ticks,1,(flags&4)?1:-1),0);
        t.ticks=std::min<std::int32_t>(step,maximum);
        if(t.ticks!=0&&t.ticks!=maximum) {
            if(!(t.flags&8))return;
            flags=t.flags;
        } else {
            flags=std::uint8_t(t.flags&0xfe);t.flags=flags;
            if(!(flags&8))return;
        }
    } else if(!(flags&8)) return;
    t.sub=fieldCalculate(t.sub,1,1);
    if(t.sub==15)t.flags=std::uint8_t((flags&0xf7)|1);
}
bool fieldTimerAppears(std::int32_t ticks,std::int32_t value,unsigned mode) {
    // FieldClass::CheckEventAppearTimer (c:137316): a 15-tick window.
    const auto end=fieldCalculate(value,1,15);
    switch(mode) {
    case 0:return value<=ticks&&ticks<end;
    case 1:return ticks<value||end<=ticks;
    case 2:return end<=ticks;
    case 3:return ticks<value;
    case 4:return value<=ticks;
    case 5:return ticks<=end;
    default:return false;
    }
}
std::int32_t fieldReference(const FieldBanks& state,int target,int parameter,int type,std::int32_t index) {
    switch(target) {
    case 0:bounded(index,9,"Field operator reference out of bounds");return index;
    case 1:return int(state.flag(type,index));
    case 2:return int(index!=0);
    case 3:return state.variable(type,index);
    case 4:
        if(!state.memberReferences) throw Unsupported("Member reference requires persistent member owner");
        return fieldMemberReference(*state.memberReferences,parameter,type,index);
    case 5:
        if(!state.partyReferences) throw Unsupported("Field party reference requires persistent game/field owners");
        return fieldPartyReference(*state.partyReferences,parameter,type,index);
    case 6:
        if(type==0 && index==4 && state.eventActiveReference) return state.eventActiveReference(state,parameter);
        if(state.eventReference)return state.eventReference(state,parameter,type,index);
        if(type==0 && index==4 && state.controlMotion && parameter==state.controlMotion->eventId) {
            const auto& motion=*state.controlMotion;
            return motion.elapsed<motion.duration ? 2 : motion.endedThisPass ? 3 : 1;
        }
        throw Unsupported("Field event reference requires owned actor/root state: target="+std::to_string(parameter)+" type="+std::to_string(type)+" index="+std::to_string(index));
    case 7:
        if(type!=3) {
            if(!state.itemReferences) throw Unsupported("Item reference requires actual item record owner");
            return fieldItemReference(*state.itemReferences,parameter,type,index);
        }
        if(!state.inventory) throw Unsupported("Item stock reference requires persistent game inventory");
        return state.inventory->stock(parameter); // Original type3 ignores index.
    case 8:
        if(!state.battleReferences || !state.battleConstants) throw Unsupported("Battle reference requires retained battle and field-constant owners");
        return fieldBattleReference(state,*state.battleConstants,*state.battleReferences,type,index);
    case 9:case 10:return index;
    case 11:
        if(type==0) {
            // GetReferenceEtc type 0: the script timer FC+4 (indices 0..2) and the play time (3..5).
            const auto ticks=state.timer.ticks;
            if(index==0)return ticks;
            if(index==1)return ticks/900;
            if(index==2)return (ticks/15)%60;
            if(index>=3&&index<=5)throw Unsupported("Play-time reference requires the GameClass play-time owner");
            return 0;
        }
        if(type==4 && index==0 && state.heldKeyReference) {
            auto held=state.heldKeyReference();
            return int(fieldKeyPush(held));
        }
        if(type==4 && (index==1 || index==2) && state.scriptKeyReference) {
            auto keys=state.scriptKeyReference(index);
            return int(fieldKeyPush(keys));
        }
        if(type==4 && index==4) {
            if(!state.sceneEffectReference) throw Unsupported("Scene-effect reference requires live scene owners");
            return state.sceneEffectReference(); // Original ignores parameter for this leaf.
        }
        if(type==4 && index==5 && state.scriptButtonReference) return state.scriptButtonReference(); // Parameter is ignored.
        if(type==4 && index==3 && state.saveSceneResultReference) return state.saveSceneResultReference();
        throw Unsupported(fieldHeldKeyReferenceBoundary);
    case 14:
        if(unsigned(type)>=7)return 0;
        if(!state.mapPositionReference)throw Unsupported("Map-position reference requires the loaded map owner");
        return state.mapPositionReference(type,std::uint32_t(index));
    case 15:
        if(!state.randomReference)throw Unsupported("Field random reference requires the live RNG owner");
        return fieldCalculate(state.randomReference(fieldCalculate(fieldCalculate(index,2,type),3,10))/10,1,type);
    case 16:return signedWord(std::uint32_t(type)|(std::uint32_t(parameter)<<20)|(std::uint32_t(index)<<8));
    case 17:
        if(type==0 && index>=0 && index<12) {
            if(!state.map) throw Unsupported("Field map reference requires loaded metadata");
            if(index==0&&state.encounterRatioReference)return state.encounterRatioReference(state.map->values[0]);
            return state.map->values[std::size_t(index)];
        }
        if(type==1 && (index==0 || index==1)) {
            if(!state.map) throw Unsupported("Field map flag requires loaded metadata");
            return int(state.map->flags[std::size_t(index)]);
        }
        return 0; // Verified GetReferenceMap invalid-parameter default.
    case 18:
        if(!state.encounterReference)throw Unsupported("Encounter reference requires the loaded map owner");
        return state.encounterReference(parameter,type); // Original ignores index.
    default:throw Unsupported("Field reference target "+std::to_string(target)+" requires an unimplemented service");
    }
}
std::int32_t FieldMachine::readReference(const FieldBanks& banks,int target,int parameter,int type,std::int32_t index) const {
    if(target==6 && type==0 && index==5 && !stack_.empty() && parameter==events()[stack_.back().event].id()) {
        // GetPrevEventInfoID: the running frame redirects to its root stack.
        // Original has popped the current record; our vector includes it.
        // MAX(count-1,0) therefore selects size-2, clamped to the root.
        const auto caller=stack_.size()>1?stack_.size()-2:0;
        return events()[stack_[caller].event].id();
    }
    return fieldReference(banks,target,parameter,type,index);
}
FieldControlMotion startingFieldControl(const Bytes& constants) {return {constants.u8(11),0,0,false};}
bool fieldEventAppears(const FieldEvent& event,const FieldBanks& state) {
    const Bytes b{{event.header.begin(),event.header.end()}};
    // s_AppearIndexMaxs = {4,4,8,2,2,5}; each slot includes its presence byte.
    for(auto at:{9U,14U}) if(b.u8(at) && state.flag(b.u8(at+1),b.sbe16(at+2))!=(b.u8(at+4)!=0)) return false;
    if(b.u8(19) && !fieldCompare(state.variable(b.u8(20),b.sbe16(21)),b.u8(27),signedWord(b.be32(23)))) return false;
    if(b.u8(28)) {
        if(state.retainItemAppearanceBoundary)throw Unsupported(fieldItemAppearanceLegacyBoundary);
        if(!state.inventory)throw Unsupported("Field item appearance requires the active inventory");
        if(state.inventory->stock(b.sbe16(29))<=0)return false;
    }
    if(b.u8(31)) {
        if(!state.partyReferences)throw Unsupported("Member appearance requires live party owner");
        const int target=b.sbe16(32);
        bool matched=false;
        for(unsigned slot=0;slot<5&&!matched;++slot)
            matched=fieldPartyReference(*state.partyReferences,0,2,int(slot))==target;
        if(!matched) {
            const int controlPosition=fieldPartyReference(*state.partyReferences,0,2,5);
            if(controlPosition==target)matched=true;
        }
        if(!matched) {
            const int memberCount=fieldPartyReference(*state.partyReferences,0,2,6);
            if(memberCount==target)matched=true;
        }
        if(!matched)return false;
    }
    if(b.u8(34)&&!fieldTimerAppears(state.timer.ticks,signedWord(b.be32(35)),b.u8(39)))return false;
    return true;
}
std::int32_t fieldEventActiveState(const FieldBanks& banks,int id,int controlId,
    const std::vector<FieldEvent>& events,const FieldActors* actors,const std::vector<FieldTrigger>& triggers,
    const std::function<bool(int)>& active) {
    const FieldEvent* event=nullptr;
    if(id!=controlId) {
        const auto found=std::find_if(events.begin(),events.end(),[&](const FieldEvent& e){return e.id()==id;});
        if(found==events.end()) throw Unsupported("Event-state query references an absent event ID");
        event=&*found;
        if(!fieldEventAppears(*event,banks)) return 0;
        if(!active) throw Unsupported("Event-state query requires live call stacks");
        if(active(id)) return 4;
        if(event->header[7]!=0) return 1;
    }
    if(!actors) throw Unsupported("Event-state query requires live actors");
    // The original NPC path scans literal IDs, including -1. Bound the scan
    // to the actual 64 slots rather than reading past the native table.
    const auto found=id==controlId ? actors->slots().begin() :
        std::find_if(actors->slots().begin(),actors->slots().end(),[&](const FieldActor& a){return a[FieldActor::id]==id;});
    if(found==actors->slots().end()) throw Unsupported("Event-state query has no matching actor (original unbounded scan)");
    if((*found)[FieldActor::elapsed]<(*found)[FieldActor::duration]) return 2;
    const int type=id==controlId?0x13:0x14,parameter=id==controlId?0:(*found)[FieldActor::slot];
    return std::any_of(triggers.begin(),triggers.end(),[&](const FieldTrigger& t){return t.type==type && t.parameter==parameter;})?3:1;
}
std::vector<FieldTrigger> fieldRangeTriggers(const std::vector<FieldEvent>& events,const FieldBanks& state,
    int layer,int x,int y,bool moveEnded,bool selectPressed) {
    std::vector<FieldTrigger> out;
    auto add=[&](int type,int id) { if(out.size()<32) out.push_back({type,id}); }; // Original overflow logs/drops.
    for(const auto& e:events) {
        const auto& h=e.header;
        if(h[8]<6 || h[8]>8 || layer!=h[46] || !fieldEventAppears(e,state)) continue;
        if(x<h[2] || x>=int(h[2])+h[4] || y<h[3] || y>=int(h[3])+h[5]) continue;
        add(0x1c,e.id()); if(moveEnded) add(0x1b,e.id()); if(selectPressed) add(0x1d,e.id());
    }
    return out;
}
bool fieldEventStarts(const std::vector<FieldEvent>& events,std::size_t index,const FieldBanks& state,
    const std::vector<FieldTrigger>& triggers,bool rootActive) {
    if(rootActive) return false;
    const auto& e=events.at(index); auto boot=e.header[8];
    if(boot==4 || boot==5) {
        const auto first=std::find_if(events.begin(),events.end(),[&](const FieldEvent& candidate){return candidate.id()==e.id();});
        return fieldEventAppears(*first,state); // Duplicate IDs resolve in local-then-common order.
    }
    static constexpr std::array<int,9> types{0,0x1e,0x19,0x1a,0,0,0x1b,0x1c,0x1d};
    if(boot==0 || boot>=types.size()) return false;
    return std::any_of(triggers.begin(),triggers.end(),[&](const FieldTrigger& t){return t.type==types[boot] && t.parameter==e.id();});
}
std::size_t FieldMachine::findEvent(int id) const {
    for(std::size_t i=0;i<events().size();++i) if(events()[i].id()==id) return i;
    throw Unsupported("Field call references absent event "+std::to_string(id));
}
void FieldMachine::validateBlock(std::size_t event,int block) const {
    // Exactly count is an original implicit return. Further/negative targets are rejected.
    if(block<0 || std::size_t(block)>events().at(event).commands.size())
        throw Unsupported("Field branch outside command records");
}
FieldMachine::FieldMachine(std::vector<FieldEvent> events,int id,int block)
    :FieldMachine(std::make_shared<const std::vector<FieldEvent>>(std::move(events)),id,block) {}
FieldMachine::FieldMachine(std::shared_ptr<const std::vector<FieldEvent>> events,int id,int block):list_(std::move(events)) {
    auto index=findEvent(id);validateBlock(index,block);stack_.push_back({index,std::size_t(block)});
}
FieldLocation FieldMachine::location() const {
    if(finished()) throw std::runtime_error("Field root has completed");
    const auto& f=stack_.back(); const auto& e=events()[f.event];
    return {e.id(),f.block,f.block<e.commands.size() ? e.commands[f.block].sourceOffset : e.sourceOffset};
}
std::array<std::size_t,2> FieldMachine::record(std::size_t index) const {
    const auto& f=stack_.empty()?completedRecord_:stack_.at(index);
    return {f.event,f.block};
}
FieldOutcome FieldMachine::step(FieldBanks& state,bool retainMapNameBoundary,bool retainDialogueControlBoundary,bool retainFlashBoundary,bool retainYesNoBoundary,bool retainFillRectBoundary,bool retainShopBoundary,bool retainScreenFilterBoundary,bool retainActorParametersBoundary,unsigned retainOpcodeBoundary) {
    if(service_) return FieldOutcome::service;
    if(waiting()) return FieldOutcome::waiting;
    if(finished()) return FieldOutcome::finished;
    const auto frame=stack_.back(); const auto& e=events()[frame.event];
    if(frame.block==e.commands.size()) { completedRecord_=stack_.front();stack_.pop_back();return finished() ? FieldOutcome::finished : FieldOutcome::running; }
    const Bytes b{e.commands[frame.block].bytes};const auto opcode=b.u8(0);
    if(retainOpcodeBoundary && retainOpcodeBoundary==opcode)
        throw Unsupported("Unimplemented field opcode "+std::to_string(opcode)+" at event "+std::to_string(e.id())+" block "+std::to_string(frame.block));
    auto next=frame.block+1;
    auto indirect=[&](std::int32_t value,bool lookup){return lookup ? state.variable(2,value) : value;};
    auto request=[&](std::vector<std::int32_t> args) {
        service_=FieldService{location(),opcode,std::move(args)};return FieldOutcome::service;
    };
    switch(opcode) {
    case 0x2f: {
        if(retainFillRectBoundary)throw Unsupported(fieldFillRectLegacyPrefix+std::to_string(e.id())+" block "+std::to_string(frame.block));
        b.require(0,13);
        const auto mask=b.u8(4);
        scriptWork_.fill(0);
        std::vector<std::int32_t> args{b.u8(1),b.u8(2)};
        for(unsigned i=0;i<4;++i) {
            scriptWork_[i]=indirect(b.sbe16(5+2*i),(mask&(1U<<i))!=0);
            args.push_back(scriptWork_[i]);
        }
        return request(std::move(args));
    }
    case 0x2b: {
        if(retainFlashBoundary)throw Unsupported("Unimplemented field opcode 43 at event "+std::to_string(e.id())+" block "+std::to_string(frame.block));
        b.require(0,5);const int frames=b.u8(4)<128?b.u8(4):int(b.u8(4))-256;
        return request({b.u8(1),b.u8(2),b.u8(3),frames});
    }
    case 0x30:case 0x31:
        if(retainDialogueControlBoundary)throw Unsupported("Unimplemented field opcode "+std::to_string(opcode)+" at event "+std::to_string(e.id())+" block "+std::to_string(frame.block));
        if(opcode==0x30){b.require(0,2);return request({b.u8(1)});}
        return request({});
    case 0x02:
        if(retainMapNameBoundary)throw Unsupported("Unimplemented field opcode 2 at event "+std::to_string(e.id())+" block "+std::to_string(frame.block));
        b.require(0,4);return request({b.u8(1),b.sbe16(2)});
    case 0x5a: {
        b.require(0,9);scriptWork_.fill(0);std::vector<std::int32_t> args{b.u8(1),b.u8(2)};
        for(unsigned i=0;i<5;i++){scriptWork_[i]=indirect(b.u8(4+i),(b.u8(3)&(1U<<i))!=0);args.push_back(scriptWork_[i]);}
        return request(std::move(args));
    }
    case 0x50: {
        b.require(0,22);std::vector<std::int32_t> values;
        for(unsigned i=0;i<7;++i) values.push_back(indirect(b.sbe16(2+i*3),b.u8(1+i*3)!=0));
        return request(std::move(values)); // Decode only; battle ownership must service this before PC advance.
    }
    case 0x6c:b.require(0,7);return request({b.sbe16(1),b.sbe16(3),b.u8(5),b.u8(6)});
    case 0x6d:b.require(0,4);return request({b.u8(2),b.u8(3)});
    case 0x0e:b.require(0,5);return request({b.u8(1),b.sbe16(2),b.u8(4)});
    case 0x73: {
        b.require(0,4);
        const auto flags=b.u8(1);
        const bool all=(flags&1)!=0;
        const int member=all?0:indirect(b.u8(2),(flags&4)!=0);
        return request({all,member,indirect(b.u8(3),(flags&8)!=0)});
    }
    case 0x7c: {
        b.require(0,5);
        const auto flags=b.u8(1);
        const int level=indirect(b.sbe16(3),(flags&8)!=0);
        const int member=(flags&1)?0:indirect(b.u8(2),(flags&4)!=0);
        return request({flags,member,level});
    }
    case 0x39:case 0x3a: {
        if(!state.map)throw Unsupported("Map environment update requires loaded map metadata");
        // GetReferenceMap uses indices 5 and 0 for battle BGM and encounter ratio.
        state.map->values[opcode==0x39?5:0]=b.u8(1);
        state.map->scriptEnvironment=true;
        break;
    }
    case 0x76:b.require(0,4);return request({b.u8(2),b.u8(3),int(b.u8(1)!=0)});
    case 0x51:return request({}); // Save scene (FFOracle modes.py: mode 0x30005 = StartSaveScene(0)).
    case 0x61:b.require(0,3);return request({b.u8(1),b.u8(2)}); // SetConnect(type = byte 2, scenario = byte 1).
    case 0x71:b.require(0,4);return request({b.u8(1),b.u8(2),b.u8(3)}); // Party side / item bag (FFOracle events.md, op 0x71).
    case 0x7b: {
        b.require(0,5);const auto flags=b.u8(1);
        const auto value=indirect(b.sbe16(3),flags&8U);
        const auto stat=(flags&1U)?0:indirect(b.u8(2),flags&4U);
        return request({flags,stat,value});
    }
    case 0x17: { // SetPartyLineup: 5 x (chara s8, value u8) (FFOracle events.md, op 0x17; c:139860).
        b.require(0,11);std::vector<std::int32_t> args;
        for(unsigned i=0;i<5;++i){args.push_back(b.u8(1+2*i)<128?int(b.u8(1+2*i)):int(b.u8(1+2*i))-256);args.push_back(b.u8(2+2*i));}
        return request(std::move(args));
    }
    case 0x2e: {
        // Layer scroll record (*(FC+0xdba8) + 0x30*layer) +0x10 / +0x14 (libjniproxy.so_new.c:140398):
        // signed whole pixels << 12 | sixteenths << 4.
        b.require(0,6);const auto fixed=[&](unsigned at){const int whole=b.u8(at)<128?int(b.u8(at)):int(b.u8(at))-256;return int((std::uint32_t(whole)<<12)|(std::uint32_t(b.u8(at+1))<<4));};
        return request({b.u8(1),fixed(2),fixed(4)});
    }
    case 0x00: {
        b.require(0,8);const auto b3=b.u8(3),b6=b.u8(6),b7=b.u8(7);
        const auto alignment=(1U<<((b7/3)&31))|(0x10U<<((b7%3)&31));
        return request({(~(b6>>4))&1,b.sbe16(1),(~(b6>>3))&1,b.sbe16(4),b3>>1,signedWord(alignment),
            (b6>>3&4)|(b6&3),int(b3==0),(b6>>2)&1,(b6>>6)&1});
    }
    case 0x07:b.require(0,6);return request({indirect(signedWord(b.be32(2)),b.u8(1)!=0)});
    case 0x09: {
        // EquipItem [force, slot, mask, member s16, item s16] (FFOracle events.md "Equipping").
        b.require(0,8);scriptWork_.fill(0);
        const unsigned mask=b.u8(3);
        scriptWork_[0]=indirect(b.sbe16(4),mask&1);
        scriptWork_[1]=indirect(b.sbe16(6),mask&2);
        return request({b.u8(1),b.u8(2),scriptWork_[0],scriptWork_[1]});
    }
    case 0x08:case 0x0b: {
        b.require(0,6);scriptWork_.fill(0);
        const unsigned mask=b.u8(1);
        scriptWork_[0]=indirect(b.sbe16(2),mask&1);
        scriptWork_[1]=indirect(b.sbe16(4),mask&2);
        return request({scriptWork_[0],scriptWork_[1]});
    }
    case 0x78:b.require(0,2);return request({b.u8(1)});
    case 0x4f: {
        if(retainShopBoundary)throw Unsupported(fieldShopLegacyPrefix+std::to_string(e.id())+" block "+std::to_string(frame.block));
        auto shop=fieldShopDefinition(b);
        const auto outcome=request({});
        service_->shop=std::move(shop);
        return outcome;
    }
    case 0x3b:
        if(retainYesNoBoundary)throw Unsupported(fieldYesNoLegacyPrefix+std::to_string(e.id())+" block "+std::to_string(frame.block));
        b.require(0,6);return request({b.sbe16(1),b.u8(3),b.sbe16(4)});
    case 0x3c: {
        b.require(0,3);
        const auto count=b.u8(2);
        b.require(3,4*count);
        std::vector<std::int32_t> choices{b.u8(1)};
        for(unsigned i=0;i<count;++i){choices.push_back(b.sbe16(3+4*i));choices.push_back(b.sbe16(5+4*i));}
        return request(std::move(choices));
    }
    case 0x10:case 0x11: {
        // [flags][chara u8][value s16]: bit2 chara from bank 2 (one member only), bit3 value from bank 2.
        b.require(0,5);const auto flags=b.u8(1);
        return request({flags,(flags&1)?int(b.u8(2)):indirect(b.u8(2),(flags&4)!=0),indirect(b.sbe16(3),(flags&8)!=0)});
    }
    case 0x12: {
        b.require(0,5);const auto flags=b.u8(1);
        return request({flags,indirect(b.u8(2),(flags&3)==2),b.sbe16(3)});
    }
    case 0x13:b.require(0,2);return request({b.u8(1)<128?int(b.u8(1)):int(b.u8(1))-256});
    case 0x18: {
        b.require(0,7);std::vector<std::int32_t> args{b.u8(1)};
        for(unsigned i=0;i<4;++i) args.push_back(indirect(b.u8(3+i),(b.u8(2)&(1U<<i))!=0));
        scriptWork_={};std::copy(args.begin()+1,args.end(),scriptWork_.begin());return request(std::move(args));
    }
    case 0x42:return request({});
    case 0x5e: {
        b.require(0,10);std::vector<std::int32_t> values;
        for(unsigned i=0;i<4;++i) values.push_back(indirect(b.sbe16(2+i*2),(b.u8(1)&(1U<<i))!=0));
        scriptWork_={};std::copy(values.begin(),values.end(),scriptWork_.begin());return request(std::move(values));
    }
    case 0x1f:b.require(0,3);return request({b.u8(1),b.u8(2)});
    case 0x69:return request({e.id()});
    case 0x68: {
        b.require(0,5);b.require(5,b.u8(4));
        std::vector<std::int32_t> args{indirect(b.u8(1),(b.u8(3)&4)!=0),e.id(),b.u8(2),int((b.u8(3)&3)<<12)};
        for(unsigned i=0;i<b.u8(4);++i) args.push_back(b.u8(5+i));
        return request(std::move(args));
    }
    case 0x1b:b.require(0,3);return request({indirect(b.u8(2),(b.u8(1)&1)!=0)});
    case 0x43:b.require(0,5);return request({b.u8(1),b.sbe16(2),int(b.u8(4)!=0)});
    case 0x72:b.require(0,5);return request({int(b.u8(1))*16+0x800,b.sbe16(2),int(b.u8(4)!=0)});
    case 0x64:b.require(0,5);return request({b.sbe16(1),b.sbe16(3)});
    case 0x34:b.require(0,5);return request({b.u8(1),b.u8(2),b.sbe16(3)});
    case 0x37:return request({});
    case 0x67:b.require(0,5);return request({signedWord(b.be32(1))});
    case 0x6e:b.require(0,5);return request({signedWord(b.be32(1))}); // SetFogColor: FC+0xf9d0.
    case 0x70:b.require(0,5);return request({b.sbe16(1),b.sbe16(3)});
    case 0x26:b.require(0,2);return request({b.u8(1)});
    case 0x25: {
        const auto command=fieldEffectCommand(b);
        const auto result=request({command.bank,command.entry,command.observe});
        service_->effect=command;return result;
    }
    case 0x01: {
        const auto command=sentenceCommand(b);const auto result=request({command.message});
        service_->sentence=command;return result;
    }
    case 0x03: {
        b.require(0,17);const auto mask=b.u8(2);std::array<std::int32_t,6> a{};
        for(unsigned i=0;i<5;++i) a[i]=indirect(b.sbe16(3+i*2),(mask&(1U<<i))!=0);
        a[5]=indirect(signedWord(b.be32(13)),(mask&32)!=0);
        // Original reads the destination even for assignment; preserve unknown-state boundary.
        const auto old=state.variable(a[0],a[1]);
        const auto rhs=readReference(state,b.u8(1),a[3],a[4],a[5]);
        state.setVariable(a[0],a[1],fieldCalculate(old,a[2],rhs));break;
    }
    case 0x04: {
        b.require(0,8);const auto mask=b.u8(1);
        const auto bank=indirect(b.sbe16(2),(mask&1)!=0),index=indirect(b.sbe16(4),(mask&2)!=0),control=indirect(b.sbe16(6),(mask&4)!=0);
        if(control==0 || control==1) state.setFlag(bank,index,control==1);
        else if(control==2) state.setFlag(bank,index,!state.flag(bank,index));
        break; // Other controls log without writing in original SetReferenceFlag.
    }
    case 0x3d: {
        b.require(0,26);auto mask=b.u8(1);
        auto left=readReference(state,b.u8(3),indirect(b.sbe16(4),(mask&1)!=0),indirect(b.sbe16(6),(mask&2)!=0),indirect(signedWord(b.be32(8)),(mask&4)!=0));
        auto right=readReference(state,b.u8(13),indirect(b.sbe16(14),(mask&8)!=0),indirect(b.sbe16(16),(mask&16)!=0),indirect(signedWord(b.be32(18)),(mask&32)!=0));
        if(!fieldCompare(left,indirect(b.sbe16(22),(mask&64)!=0),right)) {
            auto block=b.sbe16(24);validateBlock(frame.event,block);next=std::size_t(block);
        }
        break;
    }
    case 0x3f: { auto block=b.sbe16(1);validateBlock(frame.event,block);next=std::size_t(block);break; }
    case 0x57:completedRecord_=stack_.front();if(stack_.size()==1)completedRecord_.block=e.commands.size();stack_.pop_back();return finished() ? FieldOutcome::finished : FieldOutcome::running;
    case 0x66: {
        b.require(0,7);auto mask=b.u8(2);
        auto id=indirect(b.sbe16(3),(mask&1)!=0),block=indirect(b.sbe16(5),(mask&2)!=0);
        auto target=findEvent(id);validateBlock(target,block);
        if(stack_.size()>=256) throw Unsupported("Field call depth exceeds native safety bound");
        stack_.back().block=next;stack_.push_back({target,std::size_t(block)});return FieldOutcome::running;
    }
    case 0x32:wait_=b.sbe16(1);break;
    case 0x6b: {
        b.require(0,3);auto count=b.u8(2);b.require(3,std::size_t(count)*6);
        auto updated=state; // Malformed writes must not partially modify the live banks.
        for(unsigned i=0;i<count;++i) updated.setVariable(b.u8(1),b.sbe16(3+i*6),signedWord(b.be32(5+i*6)));
        state=std::move(updated);break;
    }
    case 0x35:case 0x36:case 0x75:
        b.require(0,4);return request({indirect(b.sbe16(2),b.u8(1)!=0)});
    case 0x38:return request({0});
    case 0x20: {
        b.require(0,9);std::vector<std::int32_t> args{b.u8(1)};
        for(unsigned i=0;i<6;++i) args.push_back(indirect(b.u8(3+i),(b.u8(2)&(1U<<i))!=0));
        return request(std::move(args));
    }
    case 0x24:b.require(0,3);return request({b.u8(1),int(b.u8(2)!=0)});
    case 0x21:b.require(0,3);return request({b.u8(1),int(b.u8(2)!=0)});
    case 0x22:case 0x23:b.require(0,4);return request({b.u8(1),b.sbe16(2)});
    case 0x27: {
        b.require(0,12);
        // Keep target mask as a byte. Original w6 is forwarded to SetPaletteChangeTarget;
        // the decompiler's bool annotation would incorrectly turn retail mask 7 into 1.
        return request({b.u8(1),b.u8(2),b.u8(3),b.u8(4),b.sbe16(5),b.u8(7),b.u8(8),b.u8(9),b.u8(10),int(b.u8(11)!=0)});
    }
    case 0x2c: {
        b.require(0,14);b.require(14,b.u8(13));
        std::vector<std::int32_t> a{b.u8(1),b.u8(2),b.sbe16(3),b.u8(5),b.sbe16(6),b.u8(8),b.sbe16(9),int(b.u8(11)!=0),b.u8(12),b.u8(13)};
        for(unsigned i=0;i<b.u8(13);++i) a.push_back(b.u8(14+i));return request(std::move(a));
    }
    case 0x2a:
        b.require(0,10);return request({b.u8(1),b.u8(2),b.u8(3),b.u8(4),b.u8(5),b.u8(6),b.sbe16(7),int(b.u8(9)!=0)});
    case 0x74:b.require(0,4);return request({b.u8(1),b.sbe16(2)});
    case 0x77:case 0x79:
        if(opcode==0x77){b.require(0,2);return request({b.u8(1)});}
        b.require(0,4);return request({b.u8(1),b.sbe16(2)});
    case 0x7a: {
        if(retainActorParametersBoundary)throw Unsupported(fieldActorParametersLegacyPrefix+std::to_string(e.id())+" block "+std::to_string(frame.block));
        b.require(0,7);
        const auto target=indirect(b.u8(2),b.u8(1)&1);
        const auto descriptor=b.be32(3);
        std::vector<std::int32_t> args(10);
        args[0]=target;args[1]=signedWord(descriptor);
        std::size_t at=7;
        for(unsigned i=0;i<8;++i)if(descriptor&(1U<<i))args[i+2]=b.u8(at++);
        scriptWork_.fill(0);scriptWork_[0]=target;
        return request(std::move(args));
    }
    case 0x96:
        if(retainScreenFilterBoundary)throw Unsupported(fieldScreenFilterLegacyPrefix+std::to_string(e.id())+" block "+std::to_string(frame.block));
        b.require(0,22);
        return request({b.u8(1),std::int32_t(b.be32(2)),std::int32_t(b.be32(6)),b.u8(10)!=0,b.u8(11)!=0,b.sbe16(12)!=0,
            std::int32_t(b.be32(14)),std::int32_t(b.be32(18))});
    case 0xa1:b.require(0,2);return request({b.u8(1)});
    // AddScriptButton [id, bank, msg s16, x, y, w, h s16, select, follow] (FFOracle events.md, ARM).
    case 0xa0:b.require(0,15);return request({b.u8(1),b.u8(2),b.sbe16(3),b.sbe16(5),b.sbe16(7),b.sbe16(9),b.sbe16(11),b.u8(13)!=0,b.u8(14)!=0});
    case 0x41: {
        b.require(0,12);std::vector<std::int32_t> args;
        for(unsigned i=0;i<5;++i) args.push_back(indirect(b.sbe16(2+i*2),(b.u8(1)&(1U<<i))!=0));
        return request(std::move(args));
    }
    case 0x40: {
        // RandomJump [n, n x s16 block]: block = entry GameClass::Rand(n) (libjniproxy.so_new.c:140610;
        // FFOracle vm_ops.py). Rand(0) draws nothing and reads entry 0, past a two-byte packet.
        b.require(0,2);
        if(!state.randomReference) throw Unsupported("RandomJump requires the live RNG owner");
        const auto k=state.randomReference(std::int32_t(b.u8(1)));
        if(k<0) throw Unsupported("RandomJump draw outside the original range");
        b.require(2+2*std::size_t(k),2);
        const auto block=b.sbe16(2+2*std::size_t(k));validateBlock(frame.event,block);next=std::size_t(block);break;
    }
    // LearnForgetAbility [member, ability, flags]: bit 1 bag table, bit 0 learn (c:139628; FFOracle progression_ops.py).
    case 0x0d:b.require(0,4);return request({b.u8(1),b.u8(2),b.u8(3)});
    case 0x14: {
        // SetPartyFormation [n, n x character]: InitEntryPartyMember, then AddEntryPartyMember per id (c:139829).
        b.require(0,2);const auto count=b.u8(1);b.require(2,count);std::vector<std::int32_t> ids;
        for(unsigned i=0;i<count;++i) ids.push_back(b.u8(2+i));
        return request(std::move(ids));
    }
    // OpenPartyMenu / OpenSpecialMenu: wait kind 0x14, next mode 0x30001 / 0x30007, extra (c:139841, c:141395).
    // Op 0x16's byte 1 is never read.
    case 0x16:case 0xaa:return request({});
    // UpdatePaletteChange(0, kind, selection) (c:140362): pause running changes, restart the others.
    case 0x28:b.require(0,3);return request({b.u8(1),b.u8(2)});
    // WaitBattle: frame words 14..16 = (1, 0x100000, 1), no wait (c:140681): the field ends.
    case 0x54:return request({});
    case 0x55: {
        // MovePlayer [mask, map, layer, x, y, dir s16]: ReadScriptVariableParamsOfShort, FC+0xdc10 = map,
        // SetCharaPosition(player, layer, x, y, dir), wait kind 0x14 + next mode 0x30006 + extra (c:140685).
        b.require(0,12);scriptWork_={};std::vector<std::int32_t> args;
        for(unsigned i=0;i<5;++i){scriptWork_[i]=indirect(b.sbe16(2+i*2),(b.u8(1)&(1U<<i))!=0);args.push_back(scriptWork_[i]);}
        return request(std::move(args));
    }
    case 0x6f:return request({}); // GameClass::MargePartyData (c:141059; FFOracle party_data_ops.py).
    case 0x06: {
        // Script timer [mode, shown, down, mask, minutes s16, seconds s16] (c:139457; FFOracle vm_ops.py).
        b.require(0,9);scriptWork_={};
        for(unsigned i=0;i<2;++i)scriptWork_[i]=indirect(b.sbe16(5+2*i),(b.u8(4)&(1U<<i))!=0);
        auto& t=state.timer;std::uint8_t flags=t.flags;const auto mode=b.u8(1);
        if(mode==2)flags|=1;
        else if(mode==1)flags&=0xfe;
        else if(mode==0) {
            std::uint8_t started;
            if(!(flags&1)){started=std::uint8_t(flags|8);t.sub=0;}
            else started=std::uint8_t(flags|1);
            t.ticks=signedWord(std::uint32_t(scriptWork_[1])*15U+std::uint32_t(scriptWork_[0])*900U);
            flags=std::uint8_t((started&0xfb)|(b.u8(3)?4:0));
        }
        if(b.u8(2)==0) {
            if(flags&8)flags=std::uint8_t((flags&0xf4)|1);
            flags&=0xfd;
        } else flags|=2;
        t.flags=flags;break;
    }
    case 0x1a: {
        // SetCharaAppearance [mask, member, animation, image s16] (c:140055): member +0xb9 = the
        // animation's low byte, +0xb6 = the image's low byte sign-extended; then InitControlMember
        // when GetMemberNo(member) equals GetPartyMemberID(GetControlMemberPos()).
        b.require(0,8);scriptWork_={};std::vector<std::int32_t> args;
        for(unsigned i=0;i<3;++i){scriptWork_[i]=indirect(b.sbe16(2+2*i),(b.u8(1)&(1U<<i))!=0);args.push_back(scriptWork_[i]);}
        return request(std::move(args));
    }
    // StopPaletteChange: UpdatePaletteChange(1, kind, selection) selects targets; ChangeOriginalPalette is empty.
    case 0x29:b.require(0,3);return request({b.u8(1),b.u8(2)});
    case 0x52:b.require(0,2);b.require(2,b.u8(1));break; // ReadString: a leaked copy of n bytes (c:119668).
    case 0x53:return request({-1,1}); // SetConnectCertify (c:124305): SetConnect(type 1, scenario -1) without +0xfca0.
    case 0xab: {
        // [mask, member s16, value s16]: member +0x58 = value (c:141405; FFOracle party_data_ops.py).
        b.require(0,6);scriptWork_={};scriptWork_[0]=indirect(b.sbe16(2),(b.u8(1)&1)!=0);
        return request({scriptWork_[0],b.sbe16(4)});
    }
    default:throw Unsupported("Unimplemented field opcode "+std::to_string(opcode)+" at event "+std::to_string(e.id())+" block "+std::to_string(frame.block));
    }
    stack_.back().block=next;
    return wait_ ? FieldOutcome::waiting : FieldOutcome::running;
}
bool FieldMachine::tickWait(const PaletteControllers* palettes,std::vector<FieldTrigger>* triggers,FieldBanks* banks,std::uint32_t* heldKeys,const FieldActors* actors,const std::function<bool()>& musicPlaying) {
    if(!multiChoiceBlocks_.empty()) {
        if(!triggers)throw Unsupported("Multi-choice wait needs the field trigger queue");
        const auto choice=std::find_if(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==7;});
        if(choice==triggers->end())return true;
        if(unsigned(choice->parameter)>=multiChoiceBlocks_.size())throw Unsupported("Multi-choice result outside the original branch table");
        stack_.back().block=std::size_t(multiChoiceBlocks_[choice->parameter]);
        multiChoiceBlocks_.clear();return false;
    }
    if(choiceNoBlock_) {
        if(!triggers)throw Unsupported("Yes/no wait needs the field trigger queue");
        const auto choice=std::find_if(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==7;});
        if(choice==triggers->end())return true;
        if(unsigned(choice->parameter)>2)throw Unsupported("Yes/no result outside the original branch table");
        if(choice->parameter!=0) {
            validateBlock(stack_.back().event,*choiceNoBlock_);
            stack_.back().block=std::size_t(*choiceNoBlock_);
        }
        choiceNoBlock_.reset();return false;
    }
    if(battleWait_) {
        if(!triggers) throw Unsupported("Battle wait requires the shared trigger queue");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==8;})) battleWait_=false;
        return battleWait_;
    }
    if(messageWaitTrigger_) {
        if(!triggers) throw Unsupported("Message wait requires the shared trigger queue");
        if(messageWaitTrigger_==0x23) {
            if(!musicPlaying)throw Unsupported("Textbox wait requires the scripted music clock");
            if(!musicPlaying()&&triggers->size()<32)triggers->push_back({0x23,0});
        }
        if(std::any_of(triggers->begin(),triggers->end(),[this](const FieldTrigger& t){return t.type==messageWaitTrigger_;}))messageWaitTrigger_=0;
        return messageWaitTrigger_!=0;
    }
    if(actorWait_) {
        if(!actors || !triggers) throw Unsupported("Actor wait requires persistent actors and the shared trigger queue");
        if(!fieldActorActionActive(*actors,*actorWait_) && triggers->size()<32) triggers->push_back({0x15,*actorWait_});
        if(std::any_of(triggers->begin(),triggers->end(),[&](const FieldTrigger& t){return t.type==0x15 && t.parameter==*actorWait_;})) actorWait_.reset();
        return actorWait_.has_value();
    }
    if(bgmWait_) {
        if(!triggers) throw Unsupported("BGM wait requires shared field trigger queue");
        const auto old=*bgmWait_;*bgmWait_=signedWord(std::uint32_t(old)-1U);
        if((*bgmWait_==0 || old<=0) && triggers->size()<32) triggers->push_back({12,0});
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==12;})) bgmWait_.reset();
        return bgmWait_.has_value();
    }
    if(keyWait_) {
        if(!triggers || !banks || !heldKeys) throw Unsupported("Key wait requires explicit keyboard state, banks and trigger queue");
        const auto pushed=fieldKeyPush(*heldKeys);
        if(triggers->size()<32) triggers->push_back({2,int(pushed)});
        bool complete=false;const auto packed=*keyWait_;
        for(const auto& t:*triggers) if(t.type==2) {
            const auto matched=std::uint32_t(t.parameter)&packed&255U;
            // Every matching-type trigger writes, even zero or after an earlier hit.
            banks->setVariable(int(packed>>24),int((packed>>8)&65535),int(matched));
            complete=complete || matched!=0;
        }
        if(complete) keyWait_.reset();
        return keyWait_.has_value();
    }
    if(effectWait_) {
        if(!triggers) throw Unsupported("Effect wait requires field scan triggers");
        if(std::any_of(triggers->begin(),triggers->end(),[&](const FieldTrigger& t){return t.type==16 && t.parameter==*effectWait_;})) effectWait_.reset();
        return effectWait_.has_value();
    }
    if(sentenceWait_) {
        if(!triggers) throw Unsupported("Sentence wait requires field completion triggers");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==10;})) sentenceWait_=false;
        return sentenceWait_;
    }
    if(connectWait_) {
        if(!triggers) throw Unsupported("Connect wait requires the shared pause-end trigger");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==0xb;})) connectWait_=false;
        return connectWait_;
    }
    if(menuWait_) {
        if(!triggers) throw Unsupported("Menu wait requires the shared pause-end trigger");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==0x20;})) menuWait_=false;
        return menuWait_;
    }
    if(obliqueWait_) {
        if(!triggers) throw Unsupported("Oblique wait requires field completion triggers");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==0x18;})) obliqueWait_=false;
        return obliqueWait_;
    }
    if(mapZoomWait_) {
        if(!triggers) throw Unsupported("Map zoom wait requires shared completion triggers");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==0x21;})) mapZoomWait_=false;
        return mapZoomWait_;
    }
    if(shakeWait_) {
        if(!triggers) throw Unsupported("Shake wait requires shared completion triggers");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==0xf;})) shakeWait_=false;
        return shakeWait_;
    }
    if(flashWait_) {
        if(!triggers)throw Unsupported("Flash wait requires field completion triggers");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==0xd;}))flashWait_=false;
        return flashWait_;
    }
    if(fadeWait_) {
        if(!triggers) throw Unsupported("Fade wait requires field completion triggers");
        if(std::any_of(triggers->begin(),triggers->end(),[](const FieldTrigger& t){return t.type==4;})) fadeWait_=false;
        return fadeWait_;
    }
    if(paletteWait_) {
        if(!palettes) throw Unsupported("Palette wait requires its controller state");
        std::vector<FieldTrigger> localTriggers;
        auto& queue=triggers ? *triggers : localTriggers;
        if(!palettes->changing(*paletteWait_) && queue.size()<32) queue.push_back({0xe,*paletteWait_});
        const bool complete=std::any_of(queue.begin(),queue.end(),[&](const FieldTrigger& t){
            return t.type==0xe && t.parameter==*paletteWait_;
        });
        if(complete) paletteWait_.reset();
        return paletteWait_.has_value();
    }
    if(!wait_) return false;
    const auto old=*wait_;*wait_=signedWord(std::uint32_t(old)-1U);
    if(*wait_==0 || old<=0) wait_.reset();
    return wait_.has_value();
}
void FieldMachine::completeService() {
    if(!service_) throw std::runtime_error("No field service to complete");
    if(service_->opcode==0x50) throw Unsupported("Battle completion requires encounter, formation and mode ownership");
    if(service_->opcode==0) throw Unsupported("Message completion requires text, layout and message ownership");
    if(service_->opcode==0x78) throw Unsupported("WaitMessage requires its live message owner");
    if(service_->opcode==0x16||service_->opcode==0xaa) throw Unsupported("Menu pause requires the menu and mode owners");
    if(service_->opcode==0x54) throw Unsupported("Field end requires the mode owner");
    if(service_->opcode==0x55) throw Unsupported("MovePlayer requires the player, map and mode owners");
    if(service_->opcode==0x28) throw Unsupported("Palette update requires the palette controllers and targets");
    if(service_->opcode==0x6f) throw Unsupported("MargePartyData requires the bag, wallet and shared-table owners");
    if(service_->opcode==0x1a) throw Unsupported("SetCharaAppearance requires the member, party and control owners");
    if(service_->opcode==0x29) throw Unsupported("StopPaletteChange requires the palette targets");
    if(service_->opcode==0x53) throw Unsupported("SetConnectCertify requires the connect and mode owners");
    if(service_->opcode==0x3b) throw Unsupported("Yes/no requires the live choice owner");
    if(service_->opcode==0x3c) throw Unsupported("Multi-choice requires the live choice owner");
    if(service_->opcode==0x6c) throw Unsupported("Name entry requires member, menu and mode ownership");
    if(service_->opcode==0x76) throw Unsupported("Help dialog requires catalog, menu and mode ownership");
    if(service_->opcode==0x61) throw Unsupported("Connect pause requires store, menu and mode ownership");
    if(service_->opcode==0x2e) throw Unsupported("Layer scroll speed requires the map scroll owner");
    if(service_->opcode==0x71) throw Unsupported("Party side and item bag require their persistent owners");
    if(service_->opcode==0x7b) throw Unsupported("Party Memory requires the persistent counters and member equipment");
    if(service_->opcode==0x72) throw Unsupported("Map zoom requires field tween and wait ownership");
    if(service_->opcode==0x07) throw Unsupported("Money completion requires persistent wallet ownership");
    if(service_->opcode==0x08) throw Unsupported("AddItem completion requires persistent bag ownership");
    if(service_->opcode==0x09) throw Unsupported("EquipItem requires the member, bag and equipment owners");
    if(service_->opcode==0x12) throw Unsupported("Member condition completion requires persistent party ownership");
    if(service_->opcode==0x13) throw Unsupported("FullHeal completion requires persistent party ownership");
    if(service_->opcode==0x18||service_->opcode==0x17) throw Unsupported("Party completion requires table/member/control ownership");
    if(service_->opcode==0x5e) throw Unsupported("Dungeon reset completion requires persistent game-state ownership");
    if(service_->opcode==0x24) throw Unsupported("Collision flag completion requires persistent actor ownership");
    if(service_->opcode==0x20) throw Unsupported("Position completion requires persistent actors and map geometry");
    if(service_->opcode==0x22 || service_->opcode==0x23) throw Unsupported("Offset completion requires persistent actor ownership");
    if(service_->opcode==0x68) throw Unsupported("Actor command completion requires persistent queue/controller ownership");
    if(service_->opcode==0x69) throw Unsupported("Actor wait completion requires persistent action ownership");
    if(service_->opcode==0x1f) throw Unsupported("Actor speed completion requires actor/constants/player duration ownership");
    // Map transitions dispose/rebuild roots; advancing a stale root is not valid.
    if(service_->opcode==0x41) throw Unsupported("Map-change lifecycle must replace the field root");
    if(service_->opcode==0x27) throw Unsupported("Palette completion requires target controller and wait state");
    if(service_->opcode==0x2c) throw Unsupported("Shake completion requires persistent screen work");
    if(service_->opcode==0x2a) throw Unsupported("Fade completion requires its controller and wait state");
    if(service_->opcode==0x2b) throw Unsupported("Flash completion requires its controller and unconditional wait state");
    if(service_->opcode==0x01) throw Unsupported("Narration completion requires font layout and sentence state");
    if(service_->opcode==0x25) throw Unsupported("Effect completion requires original actor/controller ownership, playback and wait state");
    if(service_->opcode==0x26) throw Unsupported("Effect removal requires original controller ownership");
    if(service_->opcode==0x67) throw Unsupported("Key wait requires keyboard and event-mode ownership");
    if(service_->opcode==0x34) throw Unsupported("BGM fade requires initialized sound state and wait ownership");
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyBattleService(BattleEncounter& battle,const FieldBanks& banks,const Bytes& constants,int bank,int partyCount,const FormationSource& source,FieldEventMode& mode,int root) {
    if(!service_ || service_->opcode!=0x50 || service_->arguments.size()!=7) throw std::runtime_error("No battle request to service");
    std::array<std::int32_t,7> p;std::copy_n(service_->arguments.begin(),7,p.begin());
    fieldScriptEncounter(battle,p,banks,constants,bank,partyCount,source,scriptWork_);
    battleWait_=true;mode.next=0x40000;mode.nextParameter=root; // extra=1 applies even to parallel roots.
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyPositionService(FieldActors& actors,const FieldTileMap& map) {
    if(!service_ || service_->opcode!=0x20) throw std::runtime_error("No position request to service");
    const auto& a=service_->arguments;
    actors.setPosition(a.at(1),unsigned(a.at(0)),{a.at(2),a.at(3),a.at(4),a.at(5),a.at(6)},map);
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyCollisionService(FieldActors& actors) {
    if(!service_ || service_->opcode!=0x24) throw std::runtime_error("No collision flag request to service");
    actors.setCollisionEnabled(service_->arguments.at(0),service_->arguments.at(1)!=0);
    ++stack_.back().block;service_.reset();
}
std::optional<std::size_t> FieldMachine::applyActorParametersService(FieldActors& actors) {
    if(!service_ || service_->opcode!=0x7a)throw Unsupported("No pending actor parameter service");
    const auto& args=service_->arguments;
    std::array<std::int32_t,8> values{};
    for(unsigned i=0;i<values.size();++i)values[i]=args.at(i+2);
    const auto slot=actors.setScriptParameters(args.at(0),std::uint32_t(args.at(1)),values);
    completeService();return slot;
}
void FieldMachine::applyOffsetService(FieldActors& actors) {
    if(!service_ || (service_->opcode!=0x22 && service_->opcode!=0x23)) throw std::runtime_error("No offset request to service");
    actors.setOffset(service_->arguments.at(0),service_->opcode==0x23,service_->arguments.at(1));
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyActorCommandsService(FieldActorCommands& commands) {
    if(!service_ || service_->opcode!=0x68) throw std::runtime_error("No actor command request to service");
    const auto& a=service_->arguments;
    commands.start(a.at(0),a.at(1),a.at(2),unsigned(a.at(3)),{a.begin()+4,a.end()});
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyActorWaitService(const FieldActors& actors) {
    if(!service_ || service_->opcode!=0x69) throw std::runtime_error("No actor wait request to service");
    const int owner=service_->arguments.at(0);
    if(fieldActorActionActive(actors,owner)) actorWait_=owner;
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applySpeedService(FieldActors& actors,const Bytes& constants,std::optional<int>& duration) {
    if(!service_ || service_->opcode!=0x1f) throw std::runtime_error("No actor speed request to service");
    actors.setSpeed(service_->arguments.at(0),unsigned(service_->arguments.at(1)),constants,duration);
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyDungeonService(std::optional<std::array<std::int32_t,4>>& dungeon) {
    if(!service_ || service_->opcode!=0x5e) throw std::runtime_error("No dungeon reset request to service");
    const auto& a=service_->arguments;dungeon=std::array<std::int32_t,4>{a.at(0),a.at(2),a.at(3),a.at(1)};
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyMoneyService(FieldMoney& money) {
    if(!service_ || service_->opcode!=0x07) throw std::runtime_error("No money request to service");
    money.add(service_->arguments.at(0));++stack_.back().block;service_.reset();
}
void FieldMachine::applyEquipService(const std::function<void(bool,int,int,int)>& equip) {
    if(!service_ || service_->opcode!=0x09) throw std::runtime_error("No EquipItem request to service");
    const auto& a=service_->arguments;equip(a.at(0)!=0,a.at(1),a.at(2),a.at(3));
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyItemService(const std::function<void(int,int)>& add) {
    if(!service_ || service_->opcode!=0x08) throw std::runtime_error("No AddItem request to service");
    if(!add)throw Unsupported("AddItem needs the persistent bag");
    add(service_->arguments.at(0),service_->arguments.at(1));
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyFullHealService(const FieldPartyMembers& party) {
    if(!service_ || service_->opcode!=0x13) throw std::runtime_error("No FullHeal request to service");
    fieldFullHeal(party,service_->arguments.at(0));++stack_.back().block;service_.reset();
}
void FieldMachine::applyMemberConditionService(const FieldPartyMembers& party) {
    if(!service_ || service_->opcode!=0x12)throw std::runtime_error("No member condition request to service");
    const auto& a=service_->arguments;
    fieldPartyCondition(party,unsigned(a.at(0)),a.at(1),std::uint32_t(a.at(2)));
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyMemberVitalService(const FieldPartyMembers& party) {
    if(!service_ || (service_->opcode!=0x10&&service_->opcode!=0x11))throw std::runtime_error("No member HP/MP request to service");
    const auto& a=service_->arguments;
    fieldPartyVital(party,service_->opcode==0x11,unsigned(a.at(0)),a.at(1),a.at(2));
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyPartyMemberService(FieldPartyTable& party,const std::function<void()>& afterMutation) {
    if(!service_ || service_->opcode!=0x18) throw std::runtime_error("No party-member request to service");
    const auto& a=service_->arguments;fieldPartyMember(party,unsigned(a.at(0)),{a.at(1),a.at(2),a.at(3),a.at(4)});
    // MoveEventScript refreshes observed appearance after MoveScript mutates the
    // party, before it advances the current record. Unsupported refresh retains
    // the instruction and its already-applied mutation, not an invented rollback.
    if(afterMutation) afterMutation();
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyHelpService(FieldHelpInput& input,const FieldHelpCatalog& catalog,FieldEventMode& mode) {
    if(!service_ || service_->opcode!=0x76) throw std::runtime_error("No help-dialog request to service");
    const auto& args=service_->arguments;input.set(args.at(0),args.at(1),args.at(2)!=0,catalog);
    menuWait_=true;mode.next=0x30004;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
void FieldMachine::applySaveSceneService(FieldEventMode& mode) {
    if(!service_ || service_->opcode!=0x51) throw std::runtime_error("No save-scene request to service");
    // MoveScript: wait kind 0x14 and next mode 0x30005; the pause mode calls GameClass::StartSaveScene(0).
    menuWait_=true;mode.next=0x30005;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
void FieldMachine::applyPartyLineupService(FieldPartyTable& party,const std::function<void()>& afterMutation) {
    if(!service_ || service_->opcode!=0x17) throw std::runtime_error("No party lineup request to service");
    std::array<std::int32_t,10> pairs{};const auto& a=service_->arguments;for(unsigned i=0;i<10;++i)pairs[i]=a.at(i);
    fieldPartyLineup(party,pairs);
    if(afterMutation) afterMutation();
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyPartyConfigService(const std::function<void(unsigned,int,int)>& set,const std::function<void()>& afterMutation) {
    if(!service_ || service_->opcode!=0x71) throw std::runtime_error("No party side request to service");
    const auto& a=service_->arguments;set(unsigned(a.at(0)),a.at(1),a.at(2));
    if(afterMutation) afterMutation();
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyPartyMemoryService(const std::function<void(unsigned,int,int)>& set) {
    if(!service_ || service_->opcode!=0x7b) throw std::runtime_error("No Party Memory request to service");
    const auto& args=service_->arguments;
    set(unsigned(args.at(0)),args.at(1),args.at(2));
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyLayerScrollService(const std::function<void(unsigned,int,int)>& set) {
    if(!service_ || service_->opcode!=0x2e) throw std::runtime_error("No layer scroll request to service");
    const auto& a=service_->arguments;set(unsigned(a.at(0)),a.at(1),a.at(2));
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyConnectService(FieldConnect& connect,FieldEventMode& mode) {
    if(!service_ || (service_->opcode!=0x61 && service_->opcode!=0x53)) throw std::runtime_error("No connect request to service");
    // FieldClass::SetConnect(type,scenario): +0xfbb8 = scenario, +0xfbbc = type, +0xfbb0 = 0, +0xfbb4 = 1.
    connect={0,1,service_->arguments.at(0),service_->arguments.at(1)};
    connectWait_=true;mode.next=0x50000;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
bool fieldMoveConnect(FieldConnect& c,std::optional<std::uint32_t> pressed) {
    c.current=c.next; // UpdateConnectMode
    switch(c.current) {
    case 1:c.next=2;return true;   // MoveConnectCertify state 1 builds the menu.
    case 2:
        if(!pressed){c.next=0xb;return true;}
        if(*pressed&0xa0000U)c.selection=1-c.selection;
        if(*pressed&0x100000U)c.next=c.selection?7:0xb;
        return true;
    case 7:
        if(!pressed)break;
        if(*pressed&0x100000U)c.next=2;
        return true; // The host starts its numbered save scene when the notice closes.
    case 10:case 0xb:return false;
    default:break;
    }
    throw Unsupported("Connect certify state requires its native owner");
}
void FieldMachine::applyShopService(const std::function<void(FieldShopDefinition)>& prepare,FieldEventMode& mode) {
    if(!service_||service_->opcode!=0x4f||!service_->shop)throw std::runtime_error("No shop request to service");
    prepare(*service_->shop);
    menuWait_=true;mode.next=0x30002;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
void FieldMachine::applyNameService(FieldNameInput& input,FieldNames& names,const std::function<std::string(int,const FieldNames&)>& parse,FieldEventMode& mode) {
    if(!service_ || service_->opcode!=0x6c) throw std::runtime_error("No name-input request to service");
    const auto& a=service_->arguments;input.set(a.at(0),a.at(1),a.at(2),a.at(3),names,parse);
    menuWait_=true;mode.next=0x30003;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
bool FieldMachine::activeEvent(int id,bool includeTop) const {
    const auto end=stack_.end()-(includeTop || stack_.empty()?0:1);
    return std::any_of(stack_.begin(),end,[&](const Frame& f){return events()[f.event].id()==id;});
}
void FieldMachine::dropTopRecord() {
    if(stack_.empty()) return;
    completedRecord_=stack_.front();
    stack_.pop_back();wait_.reset();paletteWait_.reset();effectWait_.reset();keyWait_.reset();bgmWait_.reset();actorWait_.reset();
    fadeWait_=shakeWait_=flashWait_=mapZoomWait_=obliqueWait_=sentenceWait_=menuWait_=connectWait_=battleWait_=false;
    choiceNoBlock_.reset();multiChoiceBlocks_.clear();messageWaitTrigger_=0;service_.reset();
}
void FieldMachine::applyPaletteService(FieldPaletteScene& scene) {
    if(!service_ || service_->opcode!=0x27) throw std::runtime_error("No palette request to service");
    const auto& a=service_->arguments;
    const auto first=fieldPaletteChange(scene.controllers,scene.targets,a.at(0),
        {std::uint8_t(a.at(1)),std::uint8_t(a.at(2)),std::uint8_t(a.at(3)),255},
        a.at(4),a.at(5),a.at(6),a.at(7));
    if(first!=-1 && a.at(5)!=0 && a.at(8)!=0) paletteWait_=first;
    // a[9] is the unused Boolean argument in the original field wrapper.
    ++stack_.back().block;service_.reset();
}
void FieldMachine::completePaletteKeepService() {
    if(!service_ || service_->opcode!=0x29) throw std::runtime_error("No StopPaletteChange request to service");
    ++stack_.back().block;service_.reset();
}
void FieldMachine::completeMemberAppearanceService() {
    if(!service_ || service_->opcode!=0x1a) throw std::runtime_error("No SetCharaAppearance request to service");
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyPaletteUpdateService(FieldPaletteScene& scene) {
    if(!service_ || service_->opcode!=0x28) throw std::runtime_error("No palette update request to service");
    fieldPaletteUpdate(scene.controllers,scene.targets,service_->arguments.at(0),service_->arguments.at(1));
    ++stack_.back().block;service_.reset(); // No wait: MoveScript returns straight after UpdatePaletteChange.
}
void FieldMachine::applyMenuService(FieldEventMode& mode) {
    if(!service_ || (service_->opcode!=0x16 && service_->opcode!=0xaa)) throw std::runtime_error("No menu request to service");
    // MoveScript: wait kind 0x14 with next mode 0x30001 (op 0x16) / 0x30007 (op 0xaa) and the extra flag;
    // the pause mode then calls MenuClass::MenuInit(table[1] = 7) / MenuInit(0x10).
    menuWait_=true;mode.next=service_->opcode==0x16?0x30001:0x30007;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
void FieldMachine::applyMovePlayerService(const std::function<void(int,int,int,int,int)>& move,FieldEventMode& mode) {
    if(!service_ || service_->opcode!=0x55) throw std::runtime_error("No MovePlayer request to service");
    const auto& a=service_->arguments;move(a.at(0),a.at(1),a.at(2),a.at(3),a.at(4));
    // Wait kind 0x14, next mode 0x30006 (StartSaveScene(5)) with the extra flag.
    menuWait_=true;mode.next=0x30006;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
void FieldMachine::applyFieldEndService(FieldEventMode& mode) {
    if(!service_ || service_->opcode!=0x54) throw std::runtime_error("No field-end request to service");
    // Frame words 14..16 = (1, 0x100000, 1): SetNextMode(0x100000, 0) and no wait. The caller then
    // applies MoveEvent's scene-change check, which drops this popped record.
    mode.next=0x100000;mode.nextParameter=0;++stack_.back().block;service_.reset();
}
void FieldMachine::applyMergePartyService(const std::function<void()>& merge,const std::function<void()>& afterMutation) {
    if(!service_ || service_->opcode!=0x6f) throw std::runtime_error("No MargePartyData request to service");
    merge();
    if(afterMutation) afterMutation();
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyShakeService(std::array<int,16>& work,const FieldActors* actors) {
    if(!service_ || service_->opcode!=0x2c) throw std::runtime_error("No shake request to service");
    fieldSetShake(work,service_->arguments,actors);shakeWait_=work[12]==1;
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyObliqueService(std::array<std::uint32_t,22>& work,const Bytes& constants) {
    if(!service_ || service_->opcode!=0x43) throw std::runtime_error("No oblique request to service");
    const auto& a=service_->arguments;fieldSetOblique(work,a.at(0),a.at(1),constants);
    obliqueWait_=a.at(2)!=0 && fieldObliqueActive(work);
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyMapZoomService(std::array<std::uint32_t,22>& work,const Bytes& constants) {
    if(!service_ || service_->opcode!=0x72) throw std::runtime_error("No map-zoom request to service");
    const auto& a=service_->arguments;fieldSetMapZoom(work,a.at(0),a.at(1),constants);
    mapZoomWait_=a.at(2)!=0 && fieldMapZoomActive(work);
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyFadeService(FieldFade& fade) {
    if(!service_ || service_->opcode!=0x2a) throw std::runtime_error("No fade request to service");
    const auto& a=service_->arguments;
    const auto color=(std::uint32_t(a.at(2))<<24)|(std::uint32_t(a.at(3))<<16)|(std::uint32_t(a.at(4))<<8)|std::uint32_t(a.at(5));
    fade.set(a.at(0),a.at(1),color,a.at(6));fadeWait_=a.at(7)!=0;
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyFlashService(FieldFade& fade) {
    if(!service_||service_->opcode!=0x2b)throw std::runtime_error("No flash request to service");
    const auto& a=service_->arguments;
    fade.flashColor=(std::uint32_t(a.at(0))<<24)|(std::uint32_t(a.at(1))<<16)|(std::uint32_t(a.at(2))<<8)|255U;
    fade.flashCount=a.at(3)*2;flashWait_=true;
    ++stack_.back().block;service_.reset();
}
FieldSceneServices::FieldSceneServices(const Bytes& constants):controlEventId(constants.u8(11)) {}
std::int32_t FieldSceneServices::sceneEffectActive() const {
    if(!shake || !view.selectionWork) throw Unsupported("Scene-effect query requires shake and camera owners");
    const auto& w=*view.selectionWork;
    const auto signedWord=[](std::uint32_t n) {return n<=0x7fffffffU ? std::int32_t(n) : std::int32_t(std::int64_t(n)-0x100000000LL);};
    // Original IsSentenceActive is an AND of all sixteen current slot states.
    // It neither tests the enabled flag nor the deferred next-state words.
    const bool sentencesActive=std::all_of(sentences.slots().begin(),sentences.slots().end(),[](const SentenceSlot& s){return s.state!=0;});
    const bool messageActive=message.words[FieldMessage::mode]!=0;
    return int(messageActive) | (int(messageActive && (message.words[FieldMessage::flags]&8)!=0)<<1) |
        (int(sentencesActive)<<2) | (int(fade.state!=0)<<3) | (int((*shake)[0]!=-1)<<4) |
        (int(signedWord(w[15])<signedWord(w[16]))<<5) | (int(signedWord(w[20])<signedWord(w[21]))<<6);
}
void FieldMachine::applyMessageService(FieldMessage& message,const Bytes& constants,const std::function<FieldMessageContent(int,int,int)>& layout) {
    if(!service_ || service_->opcode!=0 || !layout) throw std::runtime_error("No message request/provider to service");
    const auto& a=service_->arguments;auto content=layout(a.at(0),a.at(1),396);
    auto next=message;next.set(std::move(content.lines),std::move(content.speaker),a.at(3),a.at(4),std::uint32_t(a.at(5)),a.at(6),a.at(7)!=0,a.at(8)!=0,a.at(2),constants);
    message=std::move(next);messageWaitTrigger_=a.at(9)!=0?9:0;++stack_.back().block;service_.reset();
}
void FieldMachine::applyMessageWaitService(const FieldMessage& message,FieldEventMode* mode,int root,bool parallel) {
    if(!service_||service_->opcode!=0x78)throw std::runtime_error("No WaitMessage request to service");
    if(message.scriptActive()) {
        const bool scenePause=service_->arguments.at(0)!=0;
        if(scenePause&&!mode)throw Unsupported("WaitMessage scene pause requires the field mode owner");
        if(mode&&(scenePause||!parallel)) {
            mode->next=scenePause?0x60001:0x20100;
            mode->nextParameter=root;
        }
        messageWaitTrigger_=scenePause?0x22:9;
    }
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyTextboxService(FieldEventMode& mode,int root) {
    if(!service_||service_->opcode!=0x77)throw std::runtime_error("No textbox request to service");
    const bool pause=service_->arguments.at(0)!=0;
    mode.next=pause?0x60000:0x20100;
    mode.nextParameter=root;
    messageWaitTrigger_=pause?0x22:0x23;
    completeService();
}
void FieldMachine::applyYesNoService(FieldMessage& message,FieldYesNo& choice,const Bytes& constants,
    const SentenceMeasure& measure,const std::function<FieldMessageContent(int,int,int)>& layout) {
    if(!service_||service_->opcode!=0x3b)throw std::runtime_error("No yes/no request to service");
    if(!layout||!measure)throw Unsupported("Yes/no needs localized text and its font measure");
    const auto& a=service_->arguments;const unsigned flags=unsigned(a.at(1));
    auto prompt=layout(flags&1,a.at(0),396);
    std::vector<std::string> labels(2);
    for(int i=0;i<2;++i) {
        auto label=layout(1,i+1,-1);
        if(label.lines.size()!=1)throw Unsupported("Yes/no label must fit one line");
        labels[i]=std::move(label.lines.front());
    }
    FieldMessage next;next.set(std::move(prompt.lines),std::move(prompt.speaker),0,constants.u8(0x6e),0x11,14,true,false,(flags>>2)&1,constants);
    choice.open(std::move(labels),(flags>>1)&1,(flags&8)!=0,next.windowPosition(),measure);
    message=std::move(next);choiceNoBlock_=a.at(2);++stack_.back().block;service_.reset();
}
void FieldMachine::applyMultiChoiceService(FieldMessage& message,FieldYesNo& choice,const SentenceMeasure& measure,
    const std::function<std::string(int)>& label) {
    if(!service_||service_->opcode!=0x3c)throw std::runtime_error("No multi-choice request to service");
    const auto& a=service_->arguments;
    if(a.size()<5 || !label || !measure)throw Unsupported("Multi-choice needs at least two localized choices");
    const unsigned flags=unsigned(a[0]);
    std::vector<std::string> labels;
    std::vector<int> blocks;
    for(std::size_t i=1;i<a.size();i+=2) {
        validateBlock(stack_.back().event,a[i+1]);blocks.push_back(a[i+1]);
        labels.push_back(label(a[i]));
    }
    blocks.push_back(int(stack_.back().block+1)); // Authored cancel falls through.
    choice.open(std::move(labels),0,(flags&2)!=0,flags&1,measure,true);
    message.words[FieldMessage::flags]|=8;message.nameShown=flags&1;
    multiChoiceBlocks_=std::move(blocks);++stack_.back().block;service_.reset();
}
void FieldMachine::applySentenceService(FieldSentences& sentences,const std::function<std::vector<std::string>(int,int)>& layout) {
    if(!service_ || !service_->sentence || !layout) throw std::runtime_error("No sentence request/layout to service");
    const auto c=*service_->sentence;
    // A full registry returns null before message/font work; original opcode then continues without wait.
    if(sentences.hasFreeSlot()) {
        const auto slot=sentences.start(c,layout(c.message,c.width));sentenceWait_=slot.has_value() && c.wait;
    }
    ++stack_.back().block;service_.reset();
}
void FieldSceneServices::finishFrame(bool sentenceConfirm,const std::function<void()>& viewTail) {
    if(messageConstants) message.advance(*messageConstants,messageInput,nextFrameTriggers);
    else if(message.active()) throw Unsupported("Message tail requires original field constants");
    if(sentences.advance(sentenceConfirm) && nextFrameTriggers.size()<32) nextFrameTriggers.push_back({10,0});
    if(moveMapName)moveMapName();
    if(shake) fieldMoveShake(*shake,nextFrameTriggers,shakeHelpers);
    if(moveTimer) moveTimer(); // MoveShake, MoveTimer, then MoveScroll (FFOracle events.md, frame step 7).
    if(viewTail) viewTail();
    fade.advance(nextFrameTriggers);
    if(effects) effects->advance([&](int type,int parameter){if(nextFrameTriggers.size()<32) nextFrameTriggers.push_back({type,parameter});});
    if(auto* state=paletteState()) state->controllers.sync();
}
void FieldMachine::applyEffectService(FieldEffects& effects) {
    if(!service_) throw std::runtime_error("No effect request to service");
    if(service_->opcode==0x25 && service_->effect) {
        const auto k=effects.start(*service_->effect);
        if(k && (effects.records[*k].flags&1)) effectWait_=*k;
    } else if(service_->opcode==0x26) {
        const auto k=effects.observe(service_->arguments.at(0));if(k) effects.remove(*k);
    } else throw std::runtime_error("Not an effect request");
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyKeyService(FieldEventMode& mode,int rootIndex,bool parallel) {
    if(!service_ || service_->opcode!=0x67) throw std::runtime_error("No key wait request");
    if((std::uint32_t(mode.current)&0xffff0000U)!=0x20000U || (std::uint32_t(mode.next)&0xffff0000U)!=0x20000U)
        throw Unsupported("Key wait outside initialized field event mode needs scene transition ownership");
    if(!parallel) {mode.next=0x20100;mode.nextParameter=rootIndex;}
    keyWait_=std::uint32_t(service_->arguments.at(0));++stack_.back().block;service_.reset();
}
void FieldMachine::applyBgmFadeService(FieldBgmFade& fade) {
    if(!service_ || service_->opcode!=0x34) throw std::runtime_error("No BGM fade request");
    const auto& a=service_->arguments;fade.set(a.at(0),a.at(2));
    if(a.at(1)!=0) bgmWait_=a.at(2);
    ++stack_.back().block;service_.reset();
}
void FieldMachine::applyMapChangeService(FieldMapChange& change,FieldEventMode& mode) {
    if(!service_ || service_->opcode!=0x41) throw std::runtime_error("No map-change request");
    if(!change.inFieldGameMode) throw Unsupported("Map change from another game mode requires host mode/wipe ownership");
    if(change.load || (std::uint32_t(mode.current)>>16)!=2 || (std::uint32_t(mode.next)>>16)!=2)
        throw Unsupported("Map change requires an idle transition owner in field event mode");
    const auto& a=service_->arguments;
    const std::array<std::int32_t,6> request{a.at(0),a.at(1),a.at(2),a.at(3),a.at(4),0};
    change.load=request;mode.next=0x10000;mode.nextParameter=0;
    if(change.continueSource) change.continuePending=true;
    change.continueSource=false;
    ++stack_.back().block;service_.reset();
}
bool FieldSceneServices::apply(const FieldService& request) {
    if(request.opcode==0x70) {
        // SetAppFlags updates masked bits 0..10 in original MoveScript.
        const auto values=std::uint32_t(request.arguments.at(0));
        const auto mask=std::uint32_t(request.arguments.at(1))&0x7ffU;
        appFlags=(appFlags&~mask)|(values&mask);
        return true;
    }
    if(request.opcode==0x6e) {
        // MoveScript stores the word as it is; Set3DFog reads bytes 2 / 1 / 0 as red / green / blue.
        if(!view.selectionWork)return false;
        (*view.selectionWork)[0]=std::uint32_t(request.arguments.at(0));
        return true;
    }
    if(request.opcode==0x73) {
        if(!progression)return false;
        const auto& args=request.arguments;
        const auto grant=[amount=args.at(2)](MemberStatusImage& image){
            auto member=image.view();
            if(member.u8(0xbc)&1)
                member.put32(0xc0,std::clamp(fieldCalculate(member.i32(0xc0),1,amount),0,255));
        };
        if(args.at(0)) {
            for(auto& [id,member]:progression->members)
                if(id>=0&&id<24)grant(member);
        } else {
            const auto member=progression->members.find(args.at(1));
            if(args.at(1)<0||args.at(1)>=24||member==progression->members.end())
                throw Unsupported("Field AddJP requires its original member record");
            grant(member->second);
        }
        return true;
    }
    if(request.opcode==0x7c) {
        const auto& args=request.arguments;
        const int flags=args.at(0),level=args.at(2);
        if(!progression||!setMemberLevel||((flags&1)&&!partyMembers))return false;
        const auto applyLevel=[&](int id) {
            if(id<0||id>=24)return;
            const auto member=progression->members.find(id);
            if(member==progression->members.end())throw Unsupported("Field SetMemberLevel requires its original member record");
            setMemberLevel(member->second,level,(flags&2)!=0);
        };
        // Party aliases are evaluated in slot order, including repeated members.
        if(flags&1)for(int id:partyMembers->ids())applyLevel(id);
        else applyLevel(args.at(1));
        return true;
    }
    if(request.opcode==0x0b) {
        if(!progression||!changeMemberJob)return false;
        const auto& args=request.arguments;
        const unsigned id=args.at(0),job=args.at(1);
        if(id>=24||job>=20||!(progression->learnedJobs&(1U<<job)))return true;
        const auto member=progression->members.find(int(id));
        if(member==progression->members.end())throw Unsupported("Field ChangeJob requires its original member record");
        changeMemberJob(member->second,int(job));
        return true;
    }
    if(request.opcode==0x6d||request.opcode==0x0e) {
        if(!progression)return false;
        const auto& args=request.arguments;
        if(request.opcode==0x6d) {
            const unsigned job=args.at(0);
            if(args.at(1)&1) {
                if(job<20)progression->learnedJobs|=1U<<job;
            } else {
                if(job>=24)throw Unsupported("ForgetJob writes outside the original job mask");
                progression->learnedJobs&=~(1U<<job);
            }
        } else {
            const int member=args.at(0),magic=args.at(1),flags=args.at(2);
            if(magic>=256)return true;
            // Original signed division maps IDs -7..-1 to the first byte.
            if(magic<=-8)throw Unsupported("Field magic grant writes outside the original knowledge table");
            const unsigned byte=unsigned(magic/8),mask=1U<<(unsigned(magic)&7U);
            const auto update=[&](unsigned bits){return (flags&1)?bits|mask:bits&~mask;};
            if(flags&2) {
                if(progression->bagSide>=progression->sharedMagic.size())
                    throw Unsupported("Field magic grant needs its original bag");
                auto& bits=progression->sharedMagic.at(progression->bagSide).at(byte);
                bits=std::uint8_t(update(bits));
            } else {
                const auto target=progression->members.find(member);
                if(target==progression->members.end())throw Unsupported("Field magic grant needs its original member record");
                auto out=target->second.view();
                out.put8(0x5c+byte,update(out.u8(0x5c+byte)));
            }
        }
        scriptKnowledgeOwned=true;
        return true;
    }
    if(request.opcode==0x0d) {
        // GameClass::LearnAbility / ForgetAbility (member +0x9c, then InitMemberAbilitySlot(m, false)
        // and SetJobStatus(m, false)) or Learn/ForgetAbilityGlobal (GameClass+0x214f4 + bag*0x10, then
        // SetJobStatus for members 0..GameClass+0x1a17c-1). Abilities >= 128 do nothing.
        if(!progression||!refreshLearnedAbility)return false;
        const auto& args=request.arguments;
        const int member=args.at(0),ability=args.at(1),flags=args.at(2);
        if(ability>=128)return true;
        const unsigned byte=unsigned(ability)/8,mask=1U<<(unsigned(ability)&7U);
        const auto update=[&](std::uint8_t bits){return std::uint8_t((flags&1)?bits|mask:bits&~mask);};
        if(flags&2) {
            if(progression->bagSide>=progression->sharedAbilities.size())
                throw Unsupported("Field ability grant needs its original bag");
            auto& bits=progression->sharedAbilities.at(progression->bagSide).at(byte);bits=update(bits);
            // The member map holds the declared character records, 0..count-1 in order.
            for(auto& [id,record]:progression->members)refreshLearnedAbility(record,false);
        } else {
            const auto target=progression->members.find(member);
            if(target==progression->members.end())throw Unsupported("Field ability grant needs its original member record");
            auto out=target->second.view();out.put8(0x9c+byte,update(out.u8(0x9c+byte)));
            refreshLearnedAbility(target->second,true);
        }
        scriptAbilityOwned=true;
        return true;
    }
    if(request.opcode==0xab) {
        if(!progression)return false;
        const auto member=progression->members.find(request.arguments.at(0));
        // The original writes GameClass+0x1a180 + member*0x4c4 + 0x58 without a bound.
        if(member==progression->members.end())throw Unsupported("Member field +0x58 needs its original member record");
        member->second.view().put32(0x58,std::uint32_t(request.arguments.at(1)));
        return true;
    }
    if(request.opcode==0x14) {
        // InitEntryPartyMember clears GameClass+0x2172c..e; AddEntryPartyMember sets bit id for
        // ids 0..23 and only prints for larger ids ("SetEntryPartyMember() invalid param").
        if(!progression)return false;
        std::uint32_t bits=0;
        for(const auto id:request.arguments) if(id>=0&&id<24) bits|=1U<<unsigned(id);
        progression->entryMembers=bits;
        return true;
    }
    if(request.opcode==0x96) {
        const auto& a=request.arguments;
        screenFilter=FieldScreenFilter{a.at(0),std::uint32_t(a.at(1)),std::uint32_t(a.at(2)),
            {a.at(3)!=0,a.at(4)!=0,a.at(5)!=0},std::uint32_t(a.at(6)),std::uint32_t(a.at(7))};
        return true;
    }
    if(request.opcode==0x75) {
        const int id=request.arguments.at(0);
        if(observeMusic)observeMusic(1,id,true);
        soundReservation=FieldSoundReservation{id,1,false,true};return true;
    }
    if(request.opcode==0x79) {
        if(!names||!nameText||!names->memberChanged)return false;
        const auto member=bounded(request.arguments.at(0),names->members.size(),"Scripted name target outside member table");
        auto name=nameText(request.arguments.at(1),*names);
        if(name.size()>=0x30||name.find('\0')!=std::string::npos)throw Unsupported("Scripted name outside original member buffer");
        names->memberChanged(int(member),name);
        names->members[member]=std::move(name);
        return true;
    }
    if(request.opcode==0x30||request.opcode==0x31){if(!dialogueControl)return false;dialogueControl(request.opcode,request.opcode==0x30?request.arguments.at(0):0);return true;}
    if(request.opcode==0x02){if(!showMapName)return false;showMapName(request.arguments.at(0)!=0,request.arguments.at(1));return true;}
    if(request.opcode==0x36 || request.opcode==0x38) {
        soundEffectReservation=FieldSoundEffectReservation{request.arguments.at(0),2,true,false};return true;
    }
    if(request.opcode==0xa1) {
        if(!scriptButtons) return false;
        // RemoveScriptButton: the slot holding this id is emptied (id -1, flags clear); none: no change.
        for(auto& b:*scriptButtons)if(b&&b->id==request.arguments.at(0)){b.reset();break;}
        return true;
    }
    if(request.opcode==0xa0) {
        if(!scriptButtons) return false;
        const auto& a=request.arguments;auto& slots=*scriptButtons;
        // An id in use is relabelled and moved; a new one takes the first free slot (none: nothing).
        auto it=std::find_if(slots.begin(),slots.end(),[&](const auto& b){return b&&b->id==a.at(0);});
        if(it==slots.end())it=std::find_if(slots.begin(),slots.end(),[](const auto& b){return !b;});
        if(it!=slots.end())*it=FieldScriptButton{a.at(0),a.at(1),a.at(2),a.at(3),a.at(4),a.at(5),a.at(6),a.at(7)!=0,a.at(8)!=0};
        return true;
    }
    if(request.opcode==0x74) {
        static constexpr std::array<int,4> times{15,15,30,15},flags{8,15,15,15};
        const auto index=bounded(request.arguments.at(0),times.size(),"Encounter effect outside original table");
        // Original SetEncountEffect(int,int) ignores incoming duration in w2.
        encounterEffect=FieldEncounterEffect{int(index),0,times[index]*3/2,0,flags[index],0};return true;
    }
    if(request.opcode==0x35 || request.opcode==0x37) {
        const auto id=request.opcode==0x37 ? 0 : request.arguments.at(0);
        if(id<100) {
            reserveBgm(id,false);currentMapBgm=id;
        }
        return true; // ReserveBGM is asynchronous and does not wait for playback.
    }
    if(request.opcode==0x21 && request.arguments.at(0)==controlEventId) {
        controlVisible=request.arguments.at(1)!=0;return true;
    }
    return view.apply(request);
}
void FieldSceneServices::reserveBgm(int id,bool forceRestart) {
    if(observeMusic)observeMusic(0,id,forceRestart);
    FieldSoundReservation reservation{id,0,false,std::nullopt};
    if(forceRestart) reservation.restart=true;
    else if(playingBgm) reservation.restart=*playingBgm!=id;
    soundReservation=reservation;
}
FieldEventLoop::FieldEventLoop(std::vector<FieldEvent> events,FieldActors* actors,const FieldTileMap* map,unsigned observers)
    :events_(std::move(events)),shared_(std::make_shared<const std::vector<FieldEvent>>(events_)),roots_(events_.size()),
     dormantRecords_(events_.size()),actors_(actors),map_(map),appearanceObservers_(observers) {
    for(const auto& e:events_) {
        if(e.header[7]==0 && (!actors_ || !actors_->find(e.id())))
            throw Unsupported("Field loop needs native NPC appearance state for type-zero event");
        unsigned bit=1;
        for(auto offset:{9,14,19,28,31,34}) {if(e.header[offset]) appearanceObservers_|=bit;bit<<=1;}
    }
    for(std::size_t i=0;i<events_.size();++i) for(std::size_t j=0;j<i;++j)
        if(events_[i].id()==events_[j].id()) throw Unsupported("Field root dispatch with duplicate IDs is not integrated");
}
FieldDispatch FieldEventLoop::tick(FieldBanks& banks,const std::vector<FieldTrigger>& triggers,FieldSceneServices& services) {
    return dispatch(banks,triggers,services,{});
}
std::int32_t FieldEventLoop::commonResult(int id,FieldBanks& banks,FieldSceneServices& services) {
    const auto found=std::find_if(events_.begin(),events_.end(),[&](const FieldEvent& e){return e.id()==id;});
    if(found==events_.end())throw Unsupported("Engine common event is missing: "+std::to_string(id));
    const auto i=std::size_t(found-events_.begin());
    if(roots_[i] || found->header[8]==4 || found->header[8]==5)
        throw Unsupported("Engine common event requires active/automatic root stacking: "+std::to_string(id));
    roots_[i].emplace(shared_,id);
    const auto result=dispatch(banks,{},services,i);
    if(result.service){const auto& request=*result.service;throw Unsupported("Engine common service requires native owner at event "+std::to_string(request.location.event)+" block "+std::to_string(request.location.block)+" offset "+std::to_string(request.location.sourceOffset)+" opcode "+std::to_string(request.opcode));}
    return banks.variable(2,0);
}
void FieldEventLoop::callItemEvent(int itemEvent,const Bytes& constants,FieldBanks& banks,FieldSceneServices& services) {
    const int base=constants.sbe16(0x0c),immediate=base|constants.u8(0x18),deferred=base|constants.u8(0x17);
    const auto rootIndex=[&](int id) {
        const auto found=std::find_if(events_.begin(),events_.end(),[&](const FieldEvent& e){return e.id()==id;});
        if(found==events_.end()||roots_[std::size_t(found-events_.begin())])
            throw Unsupported("Item field event requires an inactive common root "+std::to_string(id));
        return std::size_t(found-events_.begin());
    };
    const auto before=rootIndex(immediate),after=rootIndex(deferred);
    if(executingRoot_||before==after||events_[before].header[8]!=0)
        throw Unsupported("Item field event requires its original separate common roots");
    FieldMachine queued(shared_,deferred);
    banks.setFlag(0,constants.u8(0x23),true);
    banks.setFlag(0,constants.u8(0x25)+itemEvent,true);
    commonResult(immediate,banks,services);
    roots_[after].emplace(std::move(queued));
}
FieldDispatch FieldEventLoop::dispatch(FieldBanks& banks,const std::vector<FieldTrigger>& triggers,FieldSceneServices& services,std::optional<std::size_t> singleRoot) {
    if(!singleRoot) {
        if(services.mapChange && services.mapChange->load)
            throw Unsupported("Map "+std::to_string(services.mapChange->load->at(0))+" initialization pending: scene teardown and actor/control ownership are not implemented");
        if(services.eventMode) {
            auto& m=*services.eventMode;
            if((std::uint32_t(m.current)^std::uint32_t(m.next))>65535) throw Unsupported("Cross-scene event mode transition is not implemented");
            m.current=m.next;m.currentParameter=m.nextParameter;
        }
        if(actors_) {
            if(services.palette || (services.actorPalette && services.actorPalette!=&actors_->palette()))
                throw Unsupported("Actor event loop requires its live resource palette, not a separate snapshot");
            services.actorPalette=&actors_->palette();
            actors_->update(events_,banks); // MoveEvent entry, before root dispatch.
        }
    }
    auto* palette=services.paletteState();
    bool permitSync=true,anyWait=false;
    if(!singleRoot) {
        trace_.clear();
        // Tail-generated triggers survive to the next pass; range triggers append.
        frameTriggers_=std::move(services.nextFrameTriggers);services.nextFrameTriggers.clear();
        for(const auto& t:triggers) if(frameTriggers_.size()<32) frameTriggers_.push_back(t);
        if(banks.controlMotion) banks.controlMotion->endedThisPass=std::any_of(frameTriggers_.begin(),frameTriggers_.end(),[](const FieldTrigger& t){return t.type==0x13 && t.parameter==0;});
    }
    auto& frameTriggers=frameTriggers_;
    // MoveEvent starts roots in file order; a synchronous wait gates later
    // synchronous roots, but boot5 parallel roots keep running.
    for(std::size_t i=0;i<events_.size();++i) {
        if(singleRoot && i!=*singleRoot)continue;
        if(!singleRoot && !roots_[i] && (!map_||!(map_->scriptFlags&0x2000U)) && fieldEventStarts(events_,i,banks,frameTriggers,false))
            roots_[i].emplace(shared_,events_[i].id());
        if(!roots_[i]) continue;
        const bool parallel=events_[i].header[8]==5;
        const auto requestWaitMode=[&] {
            if(!parallel && services.eventMode) {services.eventMode->next=0x20100;services.eventMode->nextParameter=int(i);}
        };
        if(!permitSync && !parallel) {roots_[i]->dropTopRecord();if(roots_[i]->finished()){dormantRecords_[i]=roots_[i]->record(0);roots_[i].reset();}continue;}
        auto& vm=*roots_[i];
        if(vm.waiting() && vm.tickWait(palette ? &palette->controllers : nullptr,&frameTriggers,&banks,services.heldKeys ? &*services.heldKeys : nullptr,actors_,services.musicPlaying)) { anyWait=true;permitSync=parallel && permitSync;continue; }
        bool stopped=false;
        for(unsigned budget=0;budget<10000;++budget) {
            unsigned opcode=0;
            if(actors_) {
                const auto p=vm.location();
                const auto e=std::find_if(events_.begin(),events_.end(),[&](const FieldEvent& v){return v.id()==p.event;});
                if(e!=events_.end() && p.block<e->commands.size() && !e->commands[p.block].bytes.empty())
                    opcode=e->commands[p.block].bytes[0];
            }
            trace_.push_back(vm.location());FieldOutcome outcome;
            executingRoot_=i;
            try {outcome=vm.step(banks,services.retainMapNameBoundary,services.retainDialogueControlBoundary,services.retainFlashBoundary,services.retainYesNoBoundary,services.retainFillRectBoundary,services.retainShopBoundary,services.retainScreenFilterBoundary,services.retainActorParametersBoundary,services.retainOpcodeBoundary);} catch(const Unsupported& e) {
                executingRoot_.reset();
                const auto p=vm.location();throw Unsupported(std::string(e.what())+" at event "+std::to_string(p.event)+" block "+std::to_string(p.block)+" offset "+std::to_string(p.sourceOffset));
            }
            catch(...) {executingRoot_.reset();throw;}
            executingRoot_.reset();
            // IsUpdateEventAppear / MoveEventScript: refresh immediately after
            // an observed bank mutation, before the next instruction/root.
            unsigned mask=0;
            if(opcode==3 || opcode==0x6b) mask=4;
            else if(opcode==4) mask=3;
            else if(opcode==6) mask=32;
            else if(opcode==8) mask=8;
            else if(opcode==0x17 || opcode==0x18) mask=16;
            else if(opcode==0x6f || opcode==0x71) mask=24;
            if(actors_ && outcome!=FieldOutcome::service && (mask&appearanceObservers_)) actors_->update(events_,banks);
            if(outcome==FieldOutcome::finished) {dormantRecords_[i]=vm.record(0);roots_[i].reset();stopped=true;break;}
            if(outcome==FieldOutcome::service) {
                if(vm.service()->opcode==0x7a && actors_) {
                    const auto slot=vm.applyActorParametersService(*actors_);
                    if(slot && actors_->at(*slot)[FieldActor::id]==services.controlEventId)
                        services.controlVisible=(actors_->at(*slot)[FieldActor::flags]&0x400)!=0;
                    continue;
                }
                if(vm.service()->opcode==0x5a&&services.actorAppearance){services.actorAppearance(*vm.service());vm.completeService();continue;}
                if(vm.service()->opcode==0x50 && services.battle && services.messageConstants && services.eventMode) {
                    vm.applyBattleService(*services.battle,banks,*services.messageConstants,banks.variable(5,0),battlePartySlotCount,services.formationSource,*services.eventMode,int(i));
                    // MoveEvent's scene-change check drops only the current
                    // popped record. Its callers remain until reload rebuilds.
                    vm.dropTopRecord();if(vm.finished()){dormantRecords_[i]=vm.record(0);roots_[i].reset();}
                    return {FieldOutcome::transition,{}};
                }
                if(vm.service()->opcode==0x43 && vm.service()->arguments.at(1)!=0 && !services.view.retainLegacyTimedOblique &&
                    services.view.selectionWork && services.view.constants) {
                    vm.applyObliqueService(*services.view.selectionWork,*services.view.constants);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x72 && services.view.selectionWork && services.view.constants) {
                    vm.applyMapZoomService(*services.view.selectionWork,*services.view.constants);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x51 && services.saveSceneOwned && services.eventMode) {
                    vm.applySaveSceneService(*services.eventMode);
                    return {FieldOutcome::waiting,{}};
                }
                if(vm.service()->opcode==0x76 && !services.helpCatalog.columns.empty() && services.eventMode) {
                    vm.applyHelpService(services.helpInput,services.helpCatalog,*services.eventMode);
                    return {FieldOutcome::waiting,{}};
                }
                if(vm.service()->opcode==0x71 && services.partyConfig) {
                    vm.applyPartyConfigService(services.partyConfig,[&] {
                        if(actors_ && (appearanceObservers_&24)) actors_->update(events_,banks);
                    });continue;
                }
                if(vm.service()->opcode==0x6f && services.mergePartyData) {
                    // MoveEventScript observes appear bits 3..4 after op 0x6f.
                    vm.applyMergePartyService(services.mergePartyData,[&] {
                        if(actors_ && (appearanceObservers_&24)) actors_->update(events_,banks);
                    });continue;
                }
                if((vm.service()->opcode==0x16 || vm.service()->opcode==0xaa) && services.eventMode) {
                    vm.applyMenuService(*services.eventMode);
                    return {FieldOutcome::waiting,{}}; // Family change stops the pass before later roots.
                }
                if(vm.service()->opcode==0x55 && services.movePlayer && services.eventMode) {
                    vm.applyMovePlayerService(services.movePlayer,*services.eventMode);
                    return {FieldOutcome::waiting,{}};
                }
                if(vm.service()->opcode==0x54 && services.eventMode) {
                    // IsUpdateNextSceneChange: mode 0x100000 is outside the pause families, so MoveEvent
                    // drops the popped record (its callers remain) and MoveEvent stops.
                    vm.applyFieldEndService(*services.eventMode);
                    vm.dropTopRecord();if(vm.finished()){dormantRecords_[i]=vm.record(0);roots_[i].reset();}
                    return {FieldOutcome::transition,{}};
                }
                if(vm.service()->opcode==0x29 && palette) {
                    // UpdatePaletteChange(1, ...): SetPaletteChangeTarget, then the empty
                    // PaletteCtrlClass::ChangeOriginalPalette per selected slot: no palette change.
                    const auto& a=vm.service()->arguments;
                    palette->targets.select(a.at(0),a.at(1),palette->controllers);
                    vm.completePaletteKeepService();continue;
                }
                if(vm.service()->opcode==0x1a && services.memberAppearance) {
                    const auto& a=vm.service()->arguments;
                    services.memberAppearance(a.at(0),a.at(1),a.at(2));vm.completeMemberAppearanceService();continue;
                }
                if(vm.service()->opcode==0x28 && palette) {
                    const auto& a=vm.service()->arguments;
                    // As op 0x27: mask bit 2 selects texture-manager slots, including effect textures.
                    if(services.effects && !services.effects->textureReferences.empty() && a.at(0)==0 && (a.at(1)&4) &&
                       !services.effects->acquireTexture)
                        throw Unsupported("Palette update over effect textures requires their texture owner");
                    vm.applyPaletteUpdateService(*palette);continue;
                }
                if(vm.service()->opcode==0x7b && services.partyMemory) {
                    vm.applyPartyMemoryService(services.partyMemory);continue;
                }
                if(vm.service()->opcode==0x2e && services.layerScrollSpeed) {
                    vm.applyLayerScrollService(services.layerScrollSpeed);continue;
                }
                if((vm.service()->opcode==0x61 || vm.service()->opcode==0x53) && services.connect && services.eventMode) {
                    vm.applyConnectService(*services.connect,*services.eventMode);
                    return {FieldOutcome::waiting,{}}; // Family change stops the pass before later roots.
                }
                if(vm.service()->opcode==0x4f&&services.prepareShop&&services.eventMode) {
                    vm.applyShopService(services.prepareShop,*services.eventMode);
                    return {FieldOutcome::waiting,{}};
                }
                if(vm.service()->opcode==0x6c && services.names && services.nameText && services.eventMode) {
                    vm.applyNameService(services.nameInput,*services.names,services.nameText,*services.eventMode);
                    return {FieldOutcome::waiting,{}}; // Family change stops the pass before later roots.
                }
                if(vm.service()->opcode==0 && services.messageConstants && services.messageLayout) {
                    const bool system=vm.service()->arguments.at(0)!=0;
                    vm.applyMessageService(services.message,*services.messageConstants,services.messageLayout);
                    services.scriptMessageOwned|=system;
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x78 && services.messageConstants) {
                    vm.applyMessageWaitService(services.message,services.eventMode?&*services.eventMode:nullptr,int(i),parallel);
                    services.scriptMessageOwned=true;
                    if(vm.waiting()) {anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x77 && services.eventMode && services.resetTextboxClock && services.musicPlaying) {
                    vm.applyTextboxService(*services.eventMode,int(i));
                    services.resetTextboxClock();
                    services.textboxWaitUsed=true;services.scriptMessageOwned=true;
                    if(services.eventMode->next==0x60000)return {FieldOutcome::waiting,{}};
                    anyWait=true;permitSync=parallel && permitSync;stopped=true;break;
                }
                if(vm.service()->opcode==0x3b && services.messageConstants && services.messageLayout && services.choiceMeasure && services.eventMode) {
                    vm.applyYesNoService(services.message,services.yesNo,*services.messageConstants,services.choiceMeasure,services.messageLayout);
                    services.scriptMessageOwned=true;
                    services.eventMode->next=0x20101;services.eventMode->nextParameter=int(i);
                    anyWait=true;permitSync=parallel&&permitSync;stopped=true;break;
                }
                if(vm.service()->opcode==0x3c && services.names && services.nameText && services.choiceMeasure && services.eventMode) {
                    vm.applyMultiChoiceService(services.message,services.yesNo,services.choiceMeasure,
                        [&](int id){return services.nameText(id,*services.names);});
                    services.scriptMessageOwned=true;
                    services.eventMode->next=0x20101;services.eventMode->nextParameter=int(i);
                    anyWait=true;permitSync=parallel&&permitSync;stopped=true;break;
                }
                if(vm.service()->opcode==0x07 && services.money) {vm.applyMoneyService(*services.money);continue;}
                if(vm.service()->opcode==0x09 && services.equipItem) {
                    vm.applyEquipService(services.equipItem);continue;
                }
                if(vm.service()->opcode==0x08 && services.addItem) {
                    vm.applyItemService(services.addItem);
                    if(actors_&&(appearanceObservers_&8))actors_->update(events_,banks);
                    continue;
                }
                if(vm.service()->opcode==0x12 && services.partyMembers) {vm.applyMemberConditionService(*services.partyMembers);continue;}
                if((vm.service()->opcode==0x10||vm.service()->opcode==0x11) && services.partyMembers) {vm.applyMemberVitalService(*services.partyMembers);continue;}
                if(vm.service()->opcode==0x13 && services.partyMembers) {vm.applyFullHealService(*services.partyMembers);continue;}
                if(vm.service()->opcode==0x17 && services.partyTable) {
                    vm.applyPartyLineupService(*services.partyTable,[&] {
                        if(actors_ && (appearanceObservers_&16)) actors_->update(events_,banks);
                    });continue;
                }
                if(vm.service()->opcode==0x18 && services.partyTable) {
                    vm.applyPartyMemberService(*services.partyTable,[&] {
                        if(actors_ && (appearanceObservers_&16)) actors_->update(events_,banks);
                    });continue;
                }
                if(vm.service()->opcode==0x5e) {vm.applyDungeonService(services.dungeon);continue;}
                if(vm.service()->opcode==0x1f && actors_ && services.view.constants) {
                    vm.applySpeedService(*actors_,*services.view.constants,services.playerAnimationDuration);continue;
                }
                if(vm.service()->opcode==0x69 && actors_) {
                    vm.applyActorWaitService(*actors_);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x68 && services.actorCommands) {
                    vm.applyActorCommandsService(*services.actorCommands);continue;
                }
                if(vm.service()->opcode==0x24 && actors_) {
                    vm.applyCollisionService(*actors_);continue;
                }
                if(vm.service()->opcode==0x20 && actors_ && map_) {
                    vm.applyPositionService(*actors_,*map_);continue;
                }
                if((vm.service()->opcode==0x22 || vm.service()->opcode==0x23) && actors_) {
                    vm.applyOffsetService(*actors_);continue;
                }
                if(vm.service()->opcode==0x41 && services.mapChange && services.eventMode) {
                    vm.applyMapChangeService(*services.mapChange,*services.eventMode);
                    return {FieldOutcome::transition,std::nullopt}; // End event dispatch; the old frame tail still runs.
                }
                if(vm.service()->opcode==0x34 && services.bgmFade) {
                    vm.applyBgmFadeService(*services.bgmFade);
                    if(services.observeMusicFade)services.observeMusicFade(*services.bgmFade);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x67 && services.heldKeys && services.eventMode) {
                    vm.applyKeyService(*services.eventMode,int(i),parallel);
                    anyWait=true;permitSync=parallel && permitSync;stopped=true;break;
                }
                if((vm.service()->opcode==0x25 || vm.service()->opcode==0x26) && services.effects) {
                    vm.applyEffectService(*services.effects);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==1 && services.sentenceLayout) {
                    vm.applySentenceService(services.sentences,services.sentenceLayout);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x2c && services.shake) {
                    vm.applyShakeService(*services.shake,actors_);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x2a) {
                    vm.applyFadeService(services.fade);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x2b) {
                    vm.applyFlashService(services.fade);services.scriptFlashOwned=true;
                    requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;
                }
                if(vm.service()->opcode==0x27 && palette) {
                    const auto& a=vm.service()->arguments;
                    // Mask bit 2 selects texture-manager slots with more than one reference, which
                    // includes field effect textures; they are tracked when acquireTexture owns them.
                    if(services.effects && !services.effects->textureReferences.empty() && a.at(6)==0 && (a.at(7)&4) &&
                       (!services.effects->acquireTexture||services.effects->retainLegacyEffectPaletteBoundary))
                        throw Unsupported(fieldEffectPaletteLegacyBoundary);
                    vm.applyPaletteService(*palette);
                    if(vm.waiting()) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
                    continue;
                }
                if(vm.service()->opcode==0x21 && actors_) {
                    const auto& a=vm.service()->arguments;const bool visible=a.at(1)!=0;
                    if(actors_->setVisible(a.at(0),visible) && a.at(0)==services.controlEventId)
                        services.controlVisible=visible;
                    // Original missing-ID path diagnoses and returns without mutation.
                    vm.completeService();continue;
                }
                if(!services.apply(*vm.service())) return {FieldOutcome::service,vm.service()};
                if((vm.service()->opcode==0x35 || vm.service()->opcode==0x37) && banks.map && services.currentMapBgm) banks.map->values[4]=*services.currentMapBgm;
                vm.completeService();continue;
            }
            if(outcome==FieldOutcome::waiting) {requestWaitMode();anyWait=true;permitSync=parallel && permitSync;stopped=true;break;}
        }
        if(!stopped) throw Unsupported("Field root exceeded instruction budget before yield");
    }
    return {anyWait ? FieldOutcome::waiting : FieldOutcome::running,std::nullopt};
}
bool FieldEventLoop::awaitingKey() const {
    return std::any_of(roots_.begin(),roots_.end(),[](const auto& root){return root && root->keyWait().has_value();});
}
const char* FieldMachine::waitDescription() const {
    if(service_)return "Engine operation pending";
    if(battleWait_)return "Waiting for battle to return";
    if(keyWait_)return "Waiting for input";
    if(!multiChoiceBlocks_.empty()||choiceNoBlock_)return "Waiting for a choice";
    if(messageWaitTrigger_||sentenceWait_)return "Waiting for dialogue";
    if(actorWait_)return "Waiting for actor movement";
    if(fadeWait_)return "Waiting for a fade";
    if(wait_)return "Waiting for a timer";
    if(menuWait_||connectWait_)return "Waiting for a menu";
    if(bgmWait_)return "Waiting for music";
    if(waiting())return "Waiting for a field effect";
    return nullptr;
}
const char* FieldEventLoop::synchronousWaitDescription() const {
    for(std::size_t i=0;i<roots_.size();++i)
        if(roots_[i]&&events_[i].header[8]!=5)
            if(const auto* wait=roots_[i]->waitDescription())return wait;
    return nullptr;
}
bool FieldEventLoop::synchronousActive() const {
    for(std::size_t i=0;i<roots_.size();++i) if(roots_[i] && events_[i].header[8]!=5) return true;
    return false;
}
bool FieldEventLoop::eventActive(int id) const {
    return std::any_of(roots_.begin(),roots_.end(),[&](const auto& r){return r && r->activeEvent(id);});
}
std::int32_t FieldEventLoop::eventActiveState(const FieldBanks& banks,int id,int controlId) const {
    return fieldEventActiveState(banks,id,controlId,events_,actors_,frameTriggers_,[this](int event) {
        for(std::size_t i=0;i<roots_.size();++i) if(roots_[i] && roots_[i]->activeEvent(event,!executingRoot_ || *executingRoot_!=i)) return true;
        return false;
    });
}
std::int32_t FieldEventLoop::recordReference(std::size_t event,int index) const {
    std::optional<std::size_t> runningEvent;
    if(executingRoot_){const auto& vm=*roots_.at(*executingRoot_);runningEvent=vm.record(vm.depth()-1)[0];}
    return fieldEventRecordReference(events_,event,index,executingRoot_,runningEvent,
        [this](std::size_t root){return roots_.at(root)?roots_[root]->depth():0;},
        [this](std::size_t root,std::size_t slot){return roots_.at(root)?roots_[root]->record(slot):dormantRecords_.at(root);});
}
std::int32_t FieldEventLoop::eventReference(const FieldBanks& banks,int id,int type,int index,int controlId,const FieldResources* resources) const {
    return fieldEventReference(banks,id,type,index,controlId,events_,actors_,map_,resources,
        [this](std::size_t event,int query){return recordReference(event,query);});
}
bool FieldEventLoop::rootWaiting(int index) const {
    if(index<0 || std::size_t(index)>=roots_.size()) throw Unsupported("Wait mode references an absent root");
    const auto& r=roots_[std::size_t(index)];return r && (r->waiting() || r->depth()>1);
}
std::size_t FieldEventLoop::rootCount() const {
    return std::size_t(std::count_if(roots_.begin(),roots_.end(),[](const auto& r){return bool(r);}));
}
std::vector<int> FieldEventLoop::flashWaitingRoots() const {
    std::vector<int> out;for(std::size_t i=0;i<roots_.size();++i)if(roots_[i]&&roots_[i]->flashWaiting())out.push_back(int(i));return out;
}
std::vector<std::array<int,2>> FieldEventLoop::messageWaitingRoots() const {
    std::vector<std::array<int,2>> out;
    for(std::size_t i=0;i<roots_.size();++i)
        if(roots_[i]&&roots_[i]->messageWaitTrigger())out.push_back({int(i),roots_[i]->messageWaitTrigger()});
    return out;
}
std::vector<std::array<int,2>> FieldEventLoop::choiceWaitingRoots() const {
    std::vector<std::array<int,2>> out;
    for(std::size_t i=0;i<roots_.size();++i)
        if(roots_[i])if(auto block=roots_[i]->choiceNoBlock())out.push_back({int(i),*block});
    return out;
}
std::vector<std::vector<int>> FieldEventLoop::multiChoiceWaitingRoots() const {
    std::vector<std::vector<int>> out;
    for(std::size_t i=0;i<roots_.size();++i)if(roots_[i] && !roots_[i]->multiChoiceBlocks().empty()) {
        out.push_back({int(i)});
        const auto& blocks=roots_[i]->multiChoiceBlocks();
        out.back().insert(out.back().end(),blocks.begin(),blocks.end());
    }
    return out;
}
void FieldEventLoop::release() {
    roots_.clear();dormantRecords_.clear();events_.clear();shared_.reset();trace_.clear();frameTriggers_.clear();executingRoot_.reset();appearanceObservers_=0;
}

std::vector<FieldOpcodeCapability> fieldOpcodeCapabilities() {
    std::vector<FieldOpcodeCapability> out;
    for(unsigned opcode=0;opcode<256;++opcode) {
        FieldCommand command{0,std::vector<std::uint8_t>(256)};
        command.bytes[0]=std::uint8_t(opcode);
        FieldEvent event{};
        event.commands={command};
        FieldOpcodeCapability capability{opcode,true,{}};
        try {
            FieldBanks banks(0);
            FieldMachine machine({event},event.id());
            machine.step(banks);
        } catch(const Unsupported& error) {
            const std::string text=error.what();
            if(text.rfind("Unimplemented field opcode",0)==0) capability.handled=false;
            else capability.note=text;
        } catch(const std::exception& error) {
            capability.note=error.what();
        }
        out.push_back(std::move(capability));
    }
    return out;
}
const std::vector<FieldPendingOwner>& fieldPendingOwners() {
    // Keep in step with FieldStoryRuntime's mode providers (field_story.cpp, modes.call / modes.end).
    // Empty since 0.1.309: op 0xaa's World Map (MenuInit 0x10) was the last one.
    static const std::vector<FieldPendingOwner> owners{};
    return owners;
}
std::string fieldCapabilitiesJson(std::string_view version) {
    auto escape=[](const std::string& text) {
        std::string out;
        for(const char c:text) {
            if(c=='"'||c=='\\') out+='\\';
            if(static_cast<unsigned char>(c)<0x20) out+=' '; else out+=c;
        }
        return out;
    };
    auto hex=[](unsigned v) {
        const char* digits="0123456789abcdef";
        return std::string("0x")+digits[v>>4]+digits[v&15];
    };
    std::string handled,missing,notes;
    for(const auto& c:fieldOpcodeCapabilities()) {
        auto& list=c.handled ? handled : missing;
        list+=(list.empty() ? "\"" : ",\"")+hex(c.opcode)+"\"";
        if(!c.note.empty()) notes+=(notes.empty() ? "\"" : ",\"")+hex(c.opcode)+"\":\""+escape(c.note)+"\"";
    }
    std::string pending;
    for(const auto& p:fieldPendingOwners())
        pending+=(pending.empty() ? "\"" : ",\"")+hex(p.opcode)+"\":\""+escape(p.owner)+"\"";
    return "{\"schema\":\"ffseraph.field-capabilities/1\",\"ffseraph\":\""+std::string(version)+
        "\",\"method\":\"FieldMachine::step probe, zero operands\",\"handled\":["+handled+
        "],\"unimplemented\":["+missing+"],\"notes\":{"+notes+"},\"pending_owners\":{"+pending+"}}";
}
}
