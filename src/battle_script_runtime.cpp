#include "battle_script_runtime.h"
#include "battle_action_request.h"
#include "battle_control.h"
#include "battle_equipment.h"
#include "battle_message.h"
#include "battle_script_formula.h"
#include "battle_script_revival.h"
#include "battle_script_physical.h"
#include "battle_script_visual.h"
#include "battle_spells.h"
#include "battle_startup.h"
#include "field_runtime.h"
#include <algorithm>

namespace seraph {
std::int32_t battleScriptVariable(const BattleState& b,int key) {
    if(key<0||key>=128)throw Unsupported("Battle variable index out of bounds");
    return b.view().i32(0x87cc+4*unsigned(key));
}
namespace {
constexpr unsigned frameBase=0x81cc,frameSize=0x2c;
constexpr std::array<unsigned,10> statusOffsets={0xb4,0xb8,0x70,0x74,0x78,0x7c,0x84,0x1a4,0x1a8,0x94};
constexpr std::array<unsigned,4> byteFlagOffsets={0x6e0c,0x6e7b,0x6e7c,0x6e7d};
struct ActorScalarField {
    std::uint32_t key;
    unsigned offset;
    bool writable=true;
};
// Original BSC_GetParamValue / BSC_SetParamValue plain BTLACT leaves.
// HP and row writes have owner callbacks. The enemy and slot words are read-only.
constexpr ActorScalarField actorScalarFields[]{
    {0,0x19c},{1,0x1a0},{2,0x28},{3,0x2c},{4,0x34},{5,0x30,false},{6,0x38},
    {11,0x4c},{12,0x54},{13,0x58},{14,0x5c},{15,0x60},{16,0x64},
    {17,0x3c},{18,0x40},{19,0x48},{20,0x44},{21,0x68},
    {22,0x148},{23,0x150},{24,0x138},{25,0x140},{26,0x144},{27,0x14c},
    {50,0xa0,false},{51,0x14,false},{53,0x174},{54,0xa4},{55,0x4,false},
    {100,0xc8},{101,0xd0},{102,0xcc},{103,0xd4}
};
const ActorScalarField* actorScalarField(std::uint32_t key) {
    for(const auto& field:actorScalarFields) if(field.key==key)return &field;
    return nullptr;
}
// BSC_GetOtherValue / BSC_SetOtherValue. The stolen item and gil are in
// reverse order in memory. The read-only cases below never write these words.
unsigned otherValueOffset(std::uint32_t key) {
    switch(key) {
    case 1:return 0x7e04;
    case 2:return 0x7e08;
    case 3:return 0x7e0c;
    case 4:return 0x7e14;
    case 5:return 0x7e10;
    case 0x33:return 0x7dc0;
    case 100:return 0x8bc4;
    default:return 0;
    }
}
std::int32_t averageLevel(const BattleState& b,unsigned begin,unsigned end) {
    std::int32_t total=0,count=0;
    for(unsigned slot=begin;slot<end;++slot) {
        const auto a=b.actor(slot);
        if(a.u8(0) && !(a.u8(0xb4)&0xc0)) {
            total=fieldCalculate(total,1,a.i32(0x28));++count;
        }
    }
    return count?total/count:0;
}
std::int32_t& wallet(FieldMoney* money) {
    if(!money || money->side>=money->wallets.size())throw Unsupported("BSC money requires the active wallet owner");
    return money->wallets[money->side];
}
int scriptItemId(const BattleState& b,int selected,std::uint32_t key) {
    const unsigned id=key>>16;
    if(id!=0x1000)return int(id);
    if(unsigned(selected)>=13)throw Unsupported("BSC current item requires its selected actor");
    return b.actor(unsigned(selected)).i32(0x470);
}
ConstBattleImageView stealMonster(const BattlePersistentState& game,int id) {
    const auto monster=game.monsters.find(id);
    if(monster!=game.monsters.end())return monster->second.view();
    // The original fixed monster table also has initialized, empty records.
    static const BattleMonsterImage empty;
    if(id>=0 && unsigned(id)<game.monsterCount)return empty.view();
    throw Unsupported("BSC steal requires its original monster record");
}
std::optional<std::int32_t> stealActorParameter(const BattleState& b,const BattlePersistentState& game,
    int selected,std::uint32_t key) {
    if(key!=275 && (key<110 || key>112))return {};
    if(std::uint32_t(selected)>=13)return 0;
    const auto actor=b.actor(unsigned(selected));
    if(key==275) {
        if(actor.i32(0x14)!=0 || !actor.u64(8))return 0;
        const auto id=actor.u64(8)-1;
        if(id>INT32_MAX || !game.members.count(int(id)))
            throw Unsupported("BSC steal modifier requires its persistent member");
        return game.members.at(int(id)).view().i32(0x19c);
    }
    if(actor.i32(0x14)==0)return 0;
    const auto monster=stealMonster(game,actor.i32(0x10));
    if(key==110)return monster.i16(0x44);
    if(key==111)return monster.u8(0x3f);
    return monster.i32(0x14);
}
void applyBattleScriptSteal(BattleState& b,const BattlePersistentState& game,int selected,int what,
    FieldMoney* money,const std::function<void(int,int)>& addItem) {
    if(std::uint32_t(selected)>=13 || (what!=1 && what!=2))return;
    auto v=b.view();
    const int count=v.i32(0x7e9c);
    if(count<0 || count>13)throw Unsupported("BSC steal target list exceeds its original owner");
    if(count==0)return;
    if(what==1)(void)wallet(money);
    else if(!addItem)throw Unsupported("BSC steal requires the active inventory owner");
    // Validate the whole resolved list before changing the result words or
    // handing any award to the persistent owners.
    std::array<int,13> awards{};
    for(int index=0;index<count;++index) {
        const auto target=battleActorSlot(v.u64(0x7ea0+8*unsigned(index)));
        if(!target || std::uint32_t(*target)>=13)throw Unsupported("BSC steal requires a resolved actor");
        const auto monster=stealMonster(game,b.actor(unsigned(*target)).i32(0x10));
        if(what==1)awards[index]=std::max(1,monster.i32(0x14)/4);
        else {
            const auto item=monster.i16(0x44);
            if(item<0 || item>=640 || !game.items.count(item))throw Unsupported("BSC steal requires its original item record");
            awards[index]=item;
        }
    }
    for(int index=0;index<count;++index) {
        const auto award=awards[index];
        if(what==1) {
            v.put32(0x7e10,award);
            money->add(award);
        } else {
            v.put32(0x7e14,award);
            addItem(award,1);
        }
    }
}
std::int32_t otherValue(const BattleState& b,unsigned partySlots,FieldMoney* money,std::uint32_t key) {
    const auto v=b.view();
    if(const auto offset=otherValueOffset(key))return v.i32(offset);
    switch(key) {
    case 0:return wallet(money);
    case 0x32:return v.i32(0x7de0);
    case 0x34:return v.i32(0x7de0)?std::int32_t(std::int64_t(v.i32(0x7dc0))/v.i32(0x7de0)):0;
    case 0x65:return v.i32(0x7e9c);
    case 0x66:return averageLevel(b,0,partySlots+1); // Original inclusive g_ActivePartyCount bound.
    case 0x67:return averageLevel(b,5,13);
    case 0x68:return v.i32(0x7dfc);
    case 0x69:return v.i32(0x7e00);
    default:return 0;
    }
}
void loaded(const BattleScriptBuffer& script) {
    if(!script.references || script.bytes.data.empty())
        throw Unsupported("Battle script requires the actual loaded BufferControl owner");
}
std::pair<std::size_t,std::size_t> section(const Bytes& bytes,unsigned bank) {
    const auto count=bytes.le32(0);
    if(bank>=count) throw Unsupported("Battle script bank outside loaded archive");
    const auto begin=bytes.le32(4+std::size_t(bank)*4),end=bytes.le32(8+std::size_t(bank)*4);
    if(begin>=end || end>bytes.data.size()) throw Unsupported("Battle script section bounds");
    return {begin,end};
}
// Source91120/91231: bit15 selects byte flags; the reached no-death key has
// low12=0. Invalid selected slots return0 / ignore writes in the original.
bool actorFlag(const BattleState& b,int selected,int key) {
    if(selected<0 || selected>=13) return false;
    if((std::uint32_t(key)&0x8000U) && !(key&0xfff))return b.actor(unsigned(selected)).u8(0x62f)!=0;
    throw Unsupported("Native BSC actor flag key "+std::to_string(key)+" is not implemented");
}
void setActorFlag(BattleState& b,int selected,int key,bool value) {
    if(selected<0 || selected>=13) return;
    (void)actorFlag(b,selected,key);b.actor(unsigned(selected)).put8(0x62f,value);
}
Actor snapshotActor(const BattleState& b,unsigned slot) {
    const auto a=b.actor(slot);
    if(a.i32(4)!=int(slot)) throw Unsupported("Native BSC actor slot identity differs from its owner");
    Actor actor{int(slot),a.i32(0x14),a.i32(0x10),true,{},{}};
    actor.vitals=Vitals{a.i32(0x28),a.i32(0x2c),a.i32(0x30),a.i32(0x34),a.i32(0x38)};
    actor.scriptStatus=std::array<std::uint32_t,10>{};
    for(unsigned k=0;k<10;++k) actor.scriptStatus->at(k)=a.u32(statusOffsets[k]);
    return actor;
}
std::optional<std::int32_t> readActorParameter(const BattleState& battle,const BattlePersistentState& game,
    int slot,std::uint32_t key,bool plainFields) {
    if(key!=56||!plainFields)return battleScriptActorParameter(battle,slot,key,plainFields);
    if(std::uint32_t(slot)>=13)return 0;
    const auto actor=battle.actor(unsigned(slot));
    if(actor.i32(0x14)!=0)return actor.i32(0x10);
    const auto handle=actor.u64(8);
    if(!handle)return 0;
    if(handle-1>INT32_MAX)throw Unsupported("BSC actor identity requires its persistent member");
    const auto member=game.members.find(int(handle-1));
    if(member==game.members.end())throw Unsupported("BSC actor identity requires its persistent member");
    return member->second.view().i8(0x30);
}
State snapshot(BattleState& b,const BattlePersistentState& game,unsigned partySlots,int top,bool actorFields,bool retainScalarBoundary) {
    if(partySlots>5) throw Unsupported("Native BSC party partition exceeds original five slots");
    const auto v=b.view();const unsigned at=frameBase+frameSize*unsigned(top);State s;
    s.rosterKnown=true;s.partySize=partySlots;
    s.ownerSlot=v.i32(at+0xc);s.selectedSlot=v.i32(at+0x10);s.scriptMode=v.i32(at+4);
    s.effectRoles={v.i32(at+0x1c),v.i32(at+0x20)};
    for(unsigned i=0;i<128;++i) {s.flags[i]=v.u8(0x874c+i);s.variables[i]=battleScriptVariable(b,int(i));}
    s.pending=v.u32(0x7df4);s.waitAmount=v.i32(0x7df8);s.controlFlags=v.u32(0x7dec);
    s.battleByteFlags=std::array<std::uint8_t,4>{};
    for(unsigned i=0;i<byteFlagOffsets.size();++i) s.battleByteFlags->at(i)=v.u8(byteFlagOffsets[i]);
    for(unsigned slot=0;slot<13;++slot) {
        if(!b.actor(slot).u8(0)) continue;
        s.actors.push_back(snapshotActor(b,slot));
    }
    const int targets=v.i32(0x7e9c);
    if(targets<0 || targets>13) throw Unsupported("Native BSC target list exceeds its original owner");
    s.targetSlots=std::vector<int>{};
    for(int i=0;i<targets;++i) {
        const auto handle=v.u64(0x7ea0+8*unsigned(i));
        s.targetSlots->push_back(handle?battleActorSlot(handle).value():-1);
    }
    s.actorFlagRead=[&b,actorFields](int selected,int key) {return actorFields?battleScriptActorFlag(b,selected,key):actorFlag(b,selected,key);};
    s.actorFlagWrite=[&b,actorFields](int selected,int key,bool value) {if(actorFields)setBattleScriptActorFlag(b,selected,key,value);else setActorFlag(b,selected,key,value);};
    s.actorParameterRead=[&b,&game,actorFields,retainScalarBoundary](int selected,std::uint32_t key)->std::optional<std::int32_t> {
        // Original BSC_GetParamValue source92882..92884 and frozen key table:
        // key0 is the selected actor's turn count, not a life-stat value.
        if(actorFields||key==0)return readActorParameter(b,game,selected,key,!retainScalarBoundary);
        return {};
    };
    if(actorFields)s.actorParameterWrite=[&b,retainScalarBoundary](int selected,std::uint32_t key,std::int32_t value){
        setBattleScriptActorParameter(b,selected,key,value,!retainScalarBoundary);
    };
    return s;
}
void sync(const State& s,const State& before,BattleState& b,unsigned at) {
    auto v=b.view();v.put32(at+0x10,std::uint32_t(s.selectedSlot));
    for(unsigned role=0;role<s.effectRoles.size();++role)
        if(s.effectRoles[role]!=before.effectRoles[role])v.put32(at+0x1c+4*role,std::uint32_t(s.effectRoles[role]));
    for(unsigned i=0;i<128;++i) {
        if(s.flags[i]!=before.flags[i]) v.put8(0x874c+i,s.flags[i]);
        if(s.variables[i]!=before.variables[i]) v.put32(0x87cc+4*i,std::uint32_t(s.variables[i]));
    }
    if(s.pending!=before.pending) v.put32(0x7df4,s.pending);
    if(s.waitAmount!=before.waitAmount) v.put32(0x7df8,std::uint32_t(s.waitAmount));
    if(s.battleStartFlags!=before.battleStartFlags)v.put32(0x7de8,*s.battleStartFlags);
    if(s.controlFlags!=before.controlFlags) v.put32(0x7dec,*s.controlFlags);
    for(unsigned i=0;i<byteFlagOffsets.size();++i)
        if(s.battleByteFlags->at(i)!=before.battleByteFlags->at(i))
            v.put8(byteFlagOffsets[i],s.battleByteFlags->at(i));
    if(s.schedulerTransition)
        for(unsigned i=0;i<4;++i) v.put32(0x6dfc+4*i,std::uint32_t(s.schedulerTransition->at(i)));
    // Matched by slot: JOIN_PARTY adds an actor during a step, and its image is already current.
    for(const auto& actor:s.actors) if(actor.scriptStatus) {
        const auto old=std::find_if(before.actors.begin(),before.actors.end(),[&](const Actor& x){return x.slot==actor.slot;});
        if(old==before.actors.end()||!old->scriptStatus) continue;
        for(unsigned k=0;k<10;++k) if(actor.scriptStatus->at(k)!=old->scriptStatus->at(k))
            b.actor(unsigned(actor.slot)).put32(statusOffsets[k],actor.scriptStatus->at(k));
    }
}
// Original inline FF/FE lifecycle, source70544..70567. The shared pop follows
// this branch. Mode 3 completes death without invoking the hook again.
void endAction(BattleState& b,unsigned at,unsigned opcode,const std::function<void(unsigned)>& initATBWait,
    const std::function<void(unsigned)>& finishScriptedDeath) {
    auto v=b.view();const auto mode=v.u32(at+4),bank=v.u32(at);const int owner=v.i32(at+0xc);
    if(opcode==0xfe || (mode!=100 && mode>1)) {
        if(owner<0 || owner>=13) throw Unsupported("END_ACTION requires its original owner actor");
    }
    if(opcode==0xfe) b.actor(unsigned(owner)).put32(0x19c,0);
    if(mode==100) return;
    if(bank==0 && mode>1 && !(b.actor(unsigned(owner)).u32(0xb8)&0x400U) && !(v.u32(0x7df0)&0x200U)) {
        if(!initATBWait) throw Unsupported("Native END_ACTION retained before InitATBWait");
        initATBWait(unsigned(owner));
    }
    if(mode==3){
        if(!finishScriptedDeath)throw Unsupported("Native END_ACTION retained before DeadBtlCharacter(owner,false)");
        finishScriptedDeath(unsigned(owner));
        auto a=b.actor(unsigned(owner));a.put32(0xc0,a.u32(0xc0)&~0x200U);
    }
}
}
bool joinBattleScriptParty(BattleState& b,unsigned partySlots,unsigned character,const BattleScriptJoinServices& s,
    const std::function<void(unsigned)>& initATBWait){
    if(partySlots>5)throw Unsupported("Battle party exceeds original five actor slots");
    for(unsigned k=0;k<partySlots;++k){const auto a=b.actor(k);if(a.u8(0)&&a.u32(0x10)==character)return false;}
    for(unsigned k=0;k<partySlots;++k){
        auto a=b.actor(k);if(a.u8(0))continue;
        if(!s||!initATBWait)throw Unsupported("JOIN_PARTY requires its native party, model and movement owners");
        s.setPartyMember(a.i32(4),int(character));
        s.setPlayerParam(k,int(character));
        auto v=b.view();v.put32(0x7dfc,v.u32(0x7dfc)+1);
        // ResetChrAction (libjniproxy_c.c 79965): clear the current record, pop one level. The
        // record address is unchecked in the original; only addresses inside this actor are owned.
        const int depth=a.i32(0x608);const std::int64_t record=0x508+0x20*std::int64_t(depth);
        if(record<0||record>0x840-0x20)throw Unsupported("JOIN_PARTY ResetChrAction record lies outside the actor image");
        for(unsigned i=0;i<32;i+=8)a.put64(unsigned(record)+i,0);
        a.put32(0x608,std::uint32_t(depth)-1);
        if(depth<1){a.put8(0x504,0);if(a.u8(0x506)){a.put8(0x506,0);v.put32(0x6ce8,v.u32(0x6ce8)-1);}}
        a.put32(0x638,0);
        s.waitAnimation(k);s.hideStatus(k);
        setBattlePlayerBasePosition(a,0);
        s.enter(k);
        initATBWait(k);
        return true;
    }
    return false;
}
bool battleScriptActorFlag(const BattleState& b,int selected,int key){
    if(std::uint32_t(selected)>=13)return false;const auto a=b.actor(unsigned(selected));
    if(std::uint32_t(key)&0x8000U){switch(key&0xfff){case 0:return a.u8(0x62f)!=0;case 1:return a.u8(0x630)!=0;case 2:return a.u8(0x631)!=0;case 3:return a.u8(0x15c)!=0;default:return false;}}
    const auto bank=key&0xf000;const unsigned off=bank==0x1000?0xb8:bank==0x2000?0xbc:0xc0;
    return (bank==0x1000||bank==0x2000||bank==0x3000)&&(a.u32(off)&(1U<<(key&31)));
}
std::int32_t battleScriptOtherValue(const BattleState& b,unsigned partySlots,FieldMoney* money,int key){
    return otherValue(b,partySlots,money,std::uint32_t(key));
}
void setBattleScriptActorFlag(BattleState& b,int selected,int key,bool value){
    if(std::uint32_t(selected)>=13)return;auto a=b.actor(unsigned(selected));
    if(std::uint32_t(key)&0x8000U){switch(key&0xfff){case 0:a.put8(0x62f,value);break;case 1:a.put8(0x630,value);break;case 2:a.put8(0x631,value);break;}return;}
    const auto bank=key&0xf000;if(bank!=0x1000&&bank!=0x2000&&bank!=0x3000)return;
    const unsigned off=bank==0x1000?0xb8:bank==0x2000?0xbc:0xc0;const auto mask=1U<<(key&31);a.put32(off,value?a.u32(off)|mask:a.u32(off)&~mask);
}
std::optional<std::int32_t> battleScriptActorParameter(const BattleState& b,int selected,std::uint32_t key,bool plainFields){
    if(std::uint32_t(selected)>=13)return 0;const auto a=b.actor(unsigned(selected));
    if(key==0)return a.i32(0x19c);
    if(key>=200&&key<244)return a.i32(0x1b0+4*(key-200));
    if(plainFields&&a.u8(0))if(const auto* field=actorScalarField(key))return a.i32(field->offset);
    return {};
}
void setBattleScriptActorParameter(BattleState& b,int selected,std::uint32_t key,std::int32_t value,bool plainFields){
    if(std::uint32_t(selected)>=13)return;
    auto a=b.actor(unsigned(selected));
    if(key>=200&&key<244){a.put32(0x1b0+4*(key-200),std::uint32_t(value));return;}
    if(key==50&&plainFields){
        // BSC_SetParamValue case 0x32 (libjniproxy.so_new.c:102938): row = value & 1 (a negative
        // value is 0), then SetPlayerBasePos only. Nothing walks the actor to the new base here.
        a.put32(0xa0,std::uint32_t(std::max<std::int32_t>(0,value))&1U);setBattlePlayerBasePosition(a,0);return;
    }
    if(const auto* field=actorScalarField(key);plainFields&&a.u8(0)&&field&&field->writable){
        a.put32(field->offset,std::uint32_t(key<100?std::max<std::int32_t>(0,value):value));return;
    }
    throw Unsupported("Native BSC actor parameter write "+std::to_string(key)+" requires its original handler");
}
bool battleScriptScalarLegacyBoundary(const std::string& reason){
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    if(reason.find(": Actor parameter 56: formation ")!=std::string::npos)return true;
    if(reason.find(": Native BSC actor parameter write 50 requires its original handler: formation ")!=std::string::npos)return true;
    for(const auto& field:actorScalarFields){
        const auto key=std::to_string(field.key);
        if((field.key==1||field.key>10)&&reason.find(": Actor parameter "+key+": formation ")!=std::string::npos)return true;
        if(field.writable&&reason.find(": Native BSC actor parameter write "+key+" requires its original handler: formation ")!=std::string::npos)return true;
    }
    return false;
}
bool battleScriptFormulaLegacyBoundary(const std::string& reason){
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=110 ")!=std::string::npos&&reason.find(": Opcode 110 has not been reconstructed: formation ")!=std::string::npos;
}
bool battleScriptEffectRoleLegacyBoundary(const std::string& reason){
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=30 ")!=std::string::npos&&reason.find(": Opcode 30 has not been reconstructed: formation ")!=std::string::npos;
}
namespace {
// The next table entry bounds a record; the bank's last script (bank 1 script 848) ends at the
// section end, where the table's following word points.
std::size_t scriptRecordEnd(const Bytes& b,unsigned bank,unsigned id){
    const auto e=mainEntry(b,bank,id);const std::size_t table=b.be32(e.section);
    if(std::size_t(id)+1>=table/4)return e.sectionEnd;
    return std::min(e.sectionEnd,e.section+std::size_t(b.be32(e.section+4*(std::size_t(id)+1))));
}
bool inBattleActionScriptFrame(const BattleState& b,const BattleScriptBuffer& script,std::initializer_list<unsigned> ids){
    const auto v=b.view();const int top=v.i32(0x81c0);
    if(top<0||top>=32||!script.references||script.bytes.data.empty())return false;
    const unsigned at=frameBase+frameSize*unsigned(top);
    if(v.u32(at)!=1||v.i32(at+4)!=4)return false;
    const auto pc=v.u32(at+0x14);
    for(unsigned id:ids)
        if(pc>=mainEntry(script.bytes,1,id).record+8&&pc<scriptRecordEnd(script.bytes,1,id))return true;
    return false;
}
}
bool battleScriptRecoveryFrame(const BattleState& b,const BattleScriptBuffer& script){
    return inBattleActionScriptFrame(b,script,{835,838});
}
bool battleScriptEscapeFrame(const BattleState& b,const BattleScriptBuffer& script){
    return inBattleActionScriptFrame(b,script,{12,75,829});
}
bool battleScriptEscapeLegacyBoundary(const std::string& reason){
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=9 ")!=std::string::npos&&reason.find(": BSC flag bank 5 key 4: formation ")!=std::string::npos;
}
bool startNativeBattleScript(BattleState& b,const BattleScriptBuffer& script,unsigned bank,
    unsigned actor,int mode,int id,const std::function<void(const char*)>& record) {
    auto v=b.view();const int top=v.i32(0x81c0);
    if(top>=31) return false;
    if(top<-1) throw Unsupported("Native BSC stack top below original empty value");
    loaded(script);if(record) record("BufferControl::Get");
    v.put64(0x81b8,nativeBattleScriptBufferHandle); // Get caches, never acquires.
    if(id==-1) return false;
    if(id<0 || actor>=13) throw Unsupported("Native StartBattleScript record/actor outside its owner");
    const auto a=b.actor(actor);const auto entry=mainEntry(script.bytes,bank,unsigned(id));
    const int effective=mode==4 && (a.u32(0xb4)&0x400U)?2:mode;
    std::size_t pc=entry.record+8;
    if(effective!=4 && effective!=100) {
        if(effective<0 || effective>3) throw Unsupported("Native StartBattleScript unknown hook mode");
        const auto word=entry.record+2*unsigned(effective);const int delta=script.bytes.sbe16(word);
        if(delta<0) return false;
        pc=word+unsigned(delta);
    }
    if(pc<entry.section || pc>=entry.sectionEnd) throw Unsupported("Native StartBattleScript entry outside its section");
    const unsigned at=frameBase+frameSize*unsigned(top+1);
    if(bank==0 && effective==4) b.actor(actor).put32(0x19c,a.u32(0x19c)+1U);
    v.put32(0x81c0,std::uint32_t(top+1));v.put32(at+0x14,pc);
    v.put32(at,bank);v.put32(at+4,std::uint32_t(mode));v.put32(at+0xc,a.u32(4));
    v.put32(at+0x10,a.u32(4));v.put32(at+0x18,255);v.put32(at+0x1c,a.u32(4));v.put32(at+0x20,a.u32(4));
    v.put32(0x8130,v.u32(0x8130)+1U);v.put64(at+0x24,UINT64_MAX);
    v.put32(at+8,v.u32(0x8130));v.put32(0x81c8,0);b.actor(actor).put32(0x174,UINT32_MAX);
    return true;
}
bool battleSharedActionScriptFrame(const BattleState& b,const BattleScriptBuffer& script) {
    const auto v=b.view();
    const auto top=v.i32(0x81c0);
    if(top<0||top>=32||!script.references||script.bytes.data.empty())return false;
    const auto at=frameBase+frameSize*unsigned(top);
    if(v.u32(at)!=1||v.i32(at+4)!=4)return false;
    const auto pc=v.u32(at+0x14);
    for(const auto id:sharedBattleActionScripts)
        if(pc>=mainEntry(script.bytes,1,id).record+8&&pc<scriptRecordEnd(script.bytes,1,id))return true;
    return false;
}
bool execNativeBattleScript(BattleScriptRuntimeWork& work,BattleState& b,const BattleScriptBuffer& script,
    BattlePersistentState& persistent,unsigned partySlots,const std::function<void(const char*)>& record,
    const std::function<void()>& checkEnemyPosition,const std::function<void(unsigned)>& initATBWait,const BattleScriptVisualServices& visuals) {
    if(work.retainedBoundary) throw Unsupported(*work.retainedBoundary);
    auto v=b.view();const int top=v.i32(0x81c0);
    if(top<0) return false;
    if(top>=32) throw Unsupported("Native BattleScriptExec stack outside original32 frames");
    const unsigned at=frameBase+frameSize*unsigned(top);
    if(v.i32(0x8130)>v.i32(at+8)) return false;
    loaded(script);
    if(!work.active) {
        work.top=top;work.sequence=v.i32(at+8);work.cursor=v.u32(at+0x14);
        if(!work.cursor) return false;
        const auto bounds=section(script.bytes,v.u32(at));
        work.state=snapshot(b,persistent,partySlots,top,visuals.actorFields,visuals.retainScalarBoundary);
        if(visuals.learned)work.state.learned=[&b,&persistent,learned=visuals.learned](int slot,unsigned kind,int id){
            const auto actor=b.actor(unsigned(slot));
            if(actor.i32(0x14)!=0)return false;
            const auto handle=actor.u64(8);
            if(!handle||handle-1>INT32_MAX||!persistent.members.count(int(handle-1)))
                throw Unsupported("BSC learned condition requires its persistent member");
            return learned(int(handle-1),kind,id);
        };
        work.state.externalValueRead=[&b,partySlots,money=visuals.money](unsigned bank,std::uint32_t key)->std::optional<std::int32_t>{
            if(bank!=6)return {};
            return otherValue(b,partySlots,money,key);
        };
        if(auto* bag=visuals.inventory){
            work.state.itemValueRead=[&b,&persistent,bag](int selected,std::uint32_t key)->std::int32_t{
                const int id=scriptItemId(b,selected,key);
                const auto item=persistent.items.find(id);
                if(unsigned(id)>=640||item==persistent.items.end())return 0;
                if((key&0xffffU)==1)return item->second.view().i16(0x38);
                return (key&0xffffU)==0?bag->counts.at(bag->activeBag).at(id):0;
            };
            work.state.itemValueWrite=[&b,&persistent,bag](int selected,std::uint32_t key,std::int32_t value){
                if(key&0xffffU)return;
                const int id=scriptItemId(b,selected,key);
                if(unsigned(id)>=640||!persistent.items.count(id))throw Unsupported("BSC inventory write requires its retail item record");
                // BSC_SetValue stores the count, then invokes AddItem(id, 0) to reconcile stock and the slot.
                bag->counts.at(bag->activeBag).at(id)=value;
                addEquipmentInventoryItem(*bag,persistent,id,0);
            };
        }
        work.state.bottomMessageWait=visuals.bottomMessageWait;
        work.state.bottomMessage=visuals.bottomMessage;
        work.state.closeBottomMessage=visuals.closeBottomMessage;
        work.state.statusBits=visuals.statusBits;
        work.state.retainStatusConditionBoundary=visuals.retainStatusConditionBoundary;
        if(!visuals.retainHitConditionBoundary)work.state.lastHit=[&b](unsigned slot) {
            const auto actor=b.actor(slot);
            return std::make_pair(actor.i32(0x4f8),actor.i32(0x4fc));
        };
        work.state.showActors=visuals.showActors;work.state.eventStart=visuals.eventStart;
        work.state.eventStartRevive=visuals.eventStartRevive;
        if(visuals.actorVariables){
            work.state.actorVariableRead=[&b](int k,std::uint32_t key){return b.actor(unsigned(k)).i32(0x270+4*key);};
            work.state.actorVariableWrite=[&b](int k,std::uint32_t key,std::int32_t value){b.actor(unsigned(k)).put32(0x270+4*key,std::uint32_t(value));};
        }
        work.state.otherValueWrite=[&b,money=visuals.money](std::uint32_t key,std::int32_t value) {
            if(key==0)wallet(money)=std::clamp<std::int32_t>(value,0,99999999);
            else if(const auto offset=otherValueOffset(key))b.view().put32(offset,std::uint32_t(value));
        };
        work.state.actorAnimation=visuals.animation;work.state.paletteFade=visuals.paletteFade;work.state.paletteNormal=visuals.paletteNormal;
        work.state.reserveBgm=visuals.reserveBgm;
        work.state.secondarySound=visuals.secondarySound;
        work.state.scriptMove=visuals.move;
        work.state.scriptPosition=visuals.position;
        work.state.scriptEnemyModel=visuals.enemyModel;
        work.state.scriptPlayerModel=visuals.playerModel;
        if(visuals.shake||visuals.boostJump==845||(visuals.sharedAction&&visuals.move))
            work.state.scriptShake=[&b](bool active,unsigned x,unsigned y,unsigned frequency){setBattleScriptShake(b,active,x,y,frequency);};
        if(visuals.topMessageText){
            work.state.topMessage=[&b,text=visuals.topMessageText](int id,int duration){
                startBattleTopMessage(b,text(id),duration);
            };
            work.state.closeTopMessage=[&b]{b.view().put8(0x7c6c,0);};
            work.state.waitTopMessage=[&b]{
                auto message=b.view();
                if(message.i32(0x7d70)==-1)
                    message.put32(0x7d70,std::uint32_t(battleTopMessageDuration(b,40)));
            };
        }
        if(visuals.loadBackground)work.state.loadBackground=[&b,load=visuals.loadBackground](unsigned image,unsigned variant){
            // BattleScriptExec case 0x34: ReadResourceImageForICP(texture 12), then the battlefield
            // element (BC+0x154 / +0x158 / +0x15c) is cleared.
            load(image,variant);auto v=b.view();v.put32(0x15c,0);v.put64(0x154,0);
        };
        if(visuals.backgroundEffect&&visuals.stopBackgroundEffect)
            work.state.backgroundEffect=[set=visuals.backgroundEffect,stop=visuals.stopBackgroundEffect](unsigned mode,unsigned slot,unsigned kind,int entry,unsigned variant){
                if(mode){stop(slot);return;}
                // DAT_004187c8 = {1,2,3,4,5,6}; later entries read unrelated .so data.
                if(kind>=6)throw Unsupported("BG_EFFECT kind past the original six-entry table");
                set(slot,kind+1,entry,variant);
            };
        if(visuals.effect)work.state.actorEffect=[&b,at,effect=visuals.effect](unsigned mode,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
            const auto frame=b.view();effect(frame.i32(at+0x1c),frame.i32(at+0x20),mode,hitOnly,kind,id,variant,priority);
        };
        if(visuals.impact||visuals.sharedAction||visuals.scriptedPhysical||visuals.scriptedStrikes){
            work.state.scriptImpact=[&b](bool active,unsigned kind,int entry,unsigned variant){setBattleScriptImpact(b,active,kind,entry,variant);};
            work.state.scriptPower=[&b](int k,int power){setBattleScriptPower(b,k,power);};
        }
        if(visuals.scriptedRevival||(visuals.impact&&(v.u32(at)==0||visuals.sharedAction)))
            work.state.actorParameterWrite=[&b,wait=visuals.waitAnimation,plain=!visuals.retainScalarBoundary](int k,std::uint32_t key,std::int32_t value){
                if(key==5)setBattleScriptRevivalHP(b,k,value,wait);
                else setBattleScriptActorParameter(b,k,key,value,plain);
            };
        if(visuals.sharedAction||visuals.scriptedRevival||visuals.scriptedPhysical||visuals.scriptedStrikes||visuals.boostJump||visuals.dragoonJump){
            if(visuals.scriptedRevival){
            work.state.actorParameterRead=[&b,&persistent,plain=!visuals.retainScalarBoundary](int k,std::uint32_t key)->std::optional<std::int32_t>{
                if(std::uint32_t(k)>=13)return 0;
                if(key==5)return b.actor(unsigned(k)).i32(0x30);
                return readActorParameter(b,persistent,k,key,plain);
            };
            work.state.targetSave=[&b](unsigned index){saveBattleScriptTargets(b,index);};
            work.state.targetLoad=[&b,&work](unsigned index){loadBattleScriptTargets(b,index);work.state.targetSlots=std::vector<int>{};const auto v=b.view();for(int i=0;i<v.i32(0x7e9c);++i){const auto h=v.u64(0x7ea0+8*unsigned(i));work.state.targetSlots->push_back(h?battleActorSlot(h).value():-1);}};
            }
            work.state.attackModifiers=[&b](int k,unsigned element,unsigned race,int status){setBattleScriptAttackModifiers(b,k,element,race,status);};
            work.state.clearAttackModifiers=[&b](int k){clearBattleScriptAttackModifiers(b,k);};
            if(visuals.scriptedRevival)work.state.scriptMagicAttack=[&b,&persistent](int k,int id,int power){applyBattleScriptRaiseAttack(b,persistent,unsigned(k),id,power);};
            else if(visuals.scriptedStrikes==161)work.state.scriptMagicAttack=[&b,&persistent](int k,int id,int power){applyBattleScriptPiercingAttack(b,persistent,unsigned(k),id,power);};
            else if(visuals.scriptedPhysical==158)work.state.scriptMagicAttack=[&b,&persistent](int k,int id,int power){applyBattleScriptThunderAttack(b,persistent,unsigned(k),id,power);};
            else if(visuals.sharedAction)work.state.scriptMagicAttack=[&b,&persistent,families=visuals.castPayloads](int k,int id,int power){applyBattleScriptMagicAttack(b,persistent,unsigned(k),id,power,families);};
            if(visuals.sharedAction&&visuals.normalMagic)work.state.scriptNormalMagicAttack=[&b,&persistent](int k,bool useInt,bool heal,int power,int base,unsigned element,unsigned race,int status){
                applyBattleScriptNormalMagicAttack(b,persistent,k,useInt,heal,power,base,element,race,status);};
            if(visuals.sharedAction||visuals.scriptedPhysical||visuals.boostJump==845||visuals.dragoonJump==823){
                work.state.scriptPhysicalAttack=[&b,&persistent](int k,int power,unsigned element,unsigned race,int status,bool heal){applyBattleScriptPhysicalAttack(b,persistent,k,power,element,race,status,heal);};
            }
            if(visuals.sharedAction||visuals.scriptedPhysical||visuals.scriptedStrikes){
                work.state.paletteEffect=visuals.paletteEffect;
            }
            if(visuals.scriptedStrikes==161||(visuals.sharedAction&&visuals.move))work.state.actorOrder=visuals.actorOrder;
            if(visuals.boostJump==162||visuals.dragoonJump==822||visuals.sharedAction)work.state.commandChange=visuals.commandChange;
            if(visuals.boostJump!=162&&visuals.dragoonJump!=822)work.state.scriptDamagePhase=[&b]{requestBattleScriptDamagePhase(b);};
            if(!visuals.boostJump&&!visuals.dragoonJump)work.state.scriptApplyPhase=[&b]{requestBattleScriptApplyPhase(b);};
        }
        if(visuals.sceneCast&&v.u32(at)==0&&!work.state.scriptMagicAttack)
            work.state.scriptMagicAttack=[&b,&persistent,families=visuals.castPayloads](int k,int id,int power){
                applyBattleScriptMagicAttack(b,persistent,unsigned(k),id,power,families);
            };
        if(visuals.scenePhysical&&v.u32(at)==0&&!work.state.scriptPhysicalAttack)
            work.state.scriptPhysicalAttack=[&b,&persistent](int k,int power,unsigned element,unsigned race,int status,bool heal){
                applyBattleScriptPhysicalAttack(b,persistent,k,power,element,race,status,heal);
            };
        if(visuals.sceneModifiers&&v.u32(at)==0&&!work.state.attackModifiers) {
            work.state.attackModifiers=[&b](int k,unsigned element,unsigned race,int status){setBattleScriptAttackModifiers(b,k,element,race,status);};
            work.state.clearAttackModifiers=[&b](int k){clearBattleScriptAttackModifiers(b,k);};
        }
        if(visuals.join&&v.u32(at)==0)
            work.state.joinParty=[&b,&work,partySlots,&join=visuals.join,&initATBWait](unsigned character){
                if(!joinBattleScriptParty(b,partySlots,character,join,initATBWait))return;
                // The decoder selects from its roster; add the newcomer in slot order.
                for(unsigned k=0;k<partySlots;++k){
                    if(!b.actor(k).u8(0)||b.actor(k).u32(0x10)!=character)continue;
                    auto& actors=work.state.actors;
                    actors.insert(std::find_if(actors.begin(),actors.end(),[k](const Actor& x){return x.slot>int(k);}),snapshotActor(b,k));
                    break;
                }
            };
        if(visuals.steal) {
            work.state.actorParameterRead=[&b,&persistent,base=std::move(work.state.actorParameterRead)](int slot,std::uint32_t key) {
                const auto value=stealActorParameter(b,persistent,slot,key);
                return value?value:base(slot,key);
            };
            work.state.scriptStealAttack=[&b,&persistent,money=visuals.money,addItem=visuals.addItem](int slot,int what) {
                applyBattleScriptSteal(b,persistent,slot,what,money,addItem);
            };
        }
        if(visuals.formulaAttack){
            work.state.scriptFormulaAttack=[&b,&persistent](int selected,const BattleScriptFormula& formula,
                const std::function<std::int32_t(int)>& value){
                applyBattleScriptFormula(b,persistent.random,selected,formula,value);
            };
        }
        if(visuals.formulaRecovery||visuals.sharedAction||(visuals.impact&&v.u32(at)==0)){
            // DamageActionExec can set a wait after BattleMain's IsBtlWait.
            // The scheduler may still resume the script during that pass.
            work.state.schedulerOwnsPending=true;
            work.state.paletteEffect=visuals.paletteEffect;
            work.state.scriptDamagePhase=[&b]{requestBattleScriptDamagePhase(b);};
        }
        if(visuals.impact&&v.u32(at)==0)work.state.scriptApplyPhase=[&b]{requestBattleScriptApplyPhase(b);};
        // Bank-5 low keys read and write the word owned by BattleInitiative.
        if(visuals.startFlags||visuals.scriptEscape||visuals.sharedAction)work.state.battleStartFlags=v.u32(0x7de8);
        if(visuals.scriptEscape)work.state.escapePhaseOwned=true;
        work.state.disableBattleAuto=visuals.disableBattleAuto;
        // Screen fade and fade wait are ordinary BattleScript family operations,
        // not exclusive to escape/shared-action scripts. The live BattleState
        // owns the 0x50/0xa8 fade words in all bank 0/1 script frames.
        work.state.screenFade=[&b,backgroundFade=visuals.backgroundFade](unsigned layer,unsigned color,unsigned from,unsigned to,unsigned frames,bool continuous){
            if(layer==2&&backgroundFade){backgroundFade(int(color),to,frames,false);return;}
            setBattleScriptScreenFade(b,layer,color,from,to,frames,continuous);
        };
        work.state.clearScreenFade=[&b,backgroundFade=visuals.backgroundFade](unsigned layer){
            if(layer==2&&backgroundFade){backgroundFade(-1,0,1,true);return;}
            clearBattleScriptScreenFade(b,layer);
        };
        work.state.randomWord=[&persistent]{return persistent.random.word();};
        if(visuals.genericTargets){
            work.state.targetSave=[&b](unsigned index){saveBattleScriptTargets(b,index);};
            work.state.targetLoad=[&b,&work](unsigned index){loadBattleScriptTargets(b,index);work.state.targetSlots=std::vector<int>{};const auto image=b.view();for(int i=0;i<image.i32(0x7e9c);++i){const auto h=image.u64(0x7ea0+8*unsigned(i));work.state.targetSlots->push_back(h?*battleActorSlot(h):-1);}};
        }
        work.state.endAction=[&b,at,initATBWait,death=visuals.finishScriptedDeath](unsigned opcode) {
            endAction(b,at,opcode,initATBWait,death);
        };
        if(visuals.clearWaitEffect&&initATBWait) {
            BattleControlServices control;
            control.clearWaitEffect=visuals.clearWaitEffect;
            control.initATBWait=initATBWait;
            work.state.clearCommand=[&b,control](unsigned slot){resetBattleCommandAndWait(b,slot,control);};
        }
        work.state.selectTargets=[&b,&persistent,partySlots,&work,generic=visuals.genericTargets,cursor=visuals.cursorEnemyTarget,scripted=visuals.scriptedRevival||visuals.scriptedPhysical||visuals.scriptedStrikes||visuals.boostJump||visuals.dragoonJump](unsigned mode) {
            if(generic)setBattleScriptTarget(b,persistent,partySlots,mode,cursor);
            else if(scripted)setBattleRevivalScriptTarget(b,persistent,partySlots,mode);else setBattleScriptRandomPartyTarget(b,persistent,partySlots,mode);
            work.state.targetSlots=std::vector<int>{};const auto image=b.view();
            for(unsigned k=0;k<image.u32(0x7e9c);++k)
                work.state.targetSlots->push_back(image.u64(0x7ea0+8*k)?*battleActorSlot(image.u64(0x7ea0+8*k)):-1);
        };
        work.state.queueAction=[&b,&persistent,at,checkEnemyPosition,physical=visuals.scriptedPhysical,strikes=visuals.scriptedStrikes,partyAttack=visuals.partyAttack,hide=visuals.partyActionHideStatus,retain=visuals.retainEnemyMagicRequestBoundary,retainDefault=visuals.retainDefaultTargetBoundary,&work](int type,int id) {
            if(physical==158||strikes==164){if(type!=0||id!=1)throw Unsupported("Scripted strike requires its native Attack child");return requestBattleScriptPartyAttack(b,persistent,checkEnemyPosition,hide);}
            const int selected=b.view().i32(at+0x10);
            if(partyAttack&&!retain&&type==0&&id==1&&std::uint32_t(selected)<13&&b.actor(unsigned(selected)).i32(0x14)==0)
                return requestBattleScriptPartyAttack(b,persistent,checkEnemyPosition,hide);
            if(partyAttack&&!retain&&(type==1||type==2)&&std::uint32_t(selected)<13&&b.actor(unsigned(selected)).i32(0x14)==0)
                return requestBattleScriptPartyUse(b,persistent,type,id,checkEnemyPosition,hide);
            return requestBattleScriptEnemyCommand(b,persistent,type,id,checkEnemyPosition,retain,
                [&work](unsigned mode){work.state.selectTargets(mode);},retainDefault);
        };
        work.machine=std::make_unique<ScriptMachine>(script.bytes,work.cursor,bounds.first,bounds.second);
        work.active=true;
    } else if(top!=work.top || v.i32(at+8)!=work.sequence)
        throw Unsupported("Native BattleScriptExec local cursor lost its original frame owner");
    // The reached target/action leaves bind actual persistent owners. Unsupported
    // branches retain their callee; no isolated fixture callbacks run in play.
    while(true) {
        const auto pc=work.machine->pc();const auto opcode=script.bytes.u8(pc);
        v.put32(at+0x18,opcode);work.cursor=pc;
        work.trace.push_back({pc,pc,opcode,work.state.ownerSlot,work.state.selectedSlot,work.state.selectedSlot,Outcome::running,false});
        auto& trace=work.trace.back();
        if(record) {const auto text="BattleScript pc="+std::to_string(pc)+" opcode="+std::to_string(opcode)+
            " owner="+std::to_string(trace.owner)+" selected="+std::to_string(trace.selected);record(text.c_str());}
        try {
            if(opcode==0xfe && work.state.scriptMode==100)
                throw Unsupported("Native mode100 END_TURN owner-turn reset is not integrated");
            if(visuals.retainOtherValueBoundary && opcode==8 && script.bytes.u8(pc+1)==6)
                throw Unsupported("BSC_SetValue type 6");
            if(visuals.retainEffectRoleBoundary&&opcode==0x1e)throw Unsupported("Opcode 30 has not been reconstructed");
            const auto before=work.state;const auto step=work.machine->step(work.state);
            sync(work.state,before,b,at);trace.next=step.next;trace.outcome=step.outcome;
            trace.selectedAfter=work.state.selectedSlot;trace.completed=true;++work.instructions;work.cursor=step.next;
            if(step.outcome==Outcome::finished) {
                v.put32(0x81c0,std::uint32_t(top-1));++work.completedFrames;work.active=false;work.machine.reset();return false;
            }
            if(step.outcome!=Outcome::running) {
                v.put32(at+0x14,step.next);work.active=false;work.machine.reset();return step.outcome==Outcome::yielded;
            }
        } catch(const Unsupported& e) {
            work.retainedBoundary="Native BattleScriptExec retained pc="+std::to_string(pc)+" opcode="+std::to_string(opcode)+
                " owner="+std::to_string(work.state.ownerSlot)+" selected="+std::to_string(work.state.selectedSlot)+": "+e.what();
            throw Unsupported(*work.retainedBoundary);
        }
    }
}
}
