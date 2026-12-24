#include "battle_spells.h"
#include "battle_field_param.h"
#include "battle_actors.h"
#include "battle_physical.h"
#include "battle_message.h"
#include "battle_action_request.h"
#include "battle_utility.h"
#include "battle_attack_factor.h"
#include "battle_ailments.h"
#include "battle_script_runtime.h"
#include <algorithm>

namespace seraph {
namespace {
int word(std::int64_t n) {const auto u=std::uint32_t(n);return int(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-0x100000000LL);}
int mul(int a,int b){return word(std::int64_t(a)*b);}
int asr(int n,unsigned k){return n>=0?n>>k:int(-1-(std::uint32_t(-1-std::int64_t(n))>>k));}
unsigned slotOf(std::uint64_t h){const auto s=battleActorSlot(h);if(!s||*s<0||*s>=13)throw Unsupported("Spell requires its actual actor owner");return unsigned(*s);}
unsigned record(ConstBattleImageView a){const int d=a.i32(0x608);if(d<0||d>=25)throw Unsupported("Spell action stack range");return 0x508+32*unsigned(d);}
void flag(BattleImageView v,unsigned p,unsigned bits){v.put32(p,v.u32(p)|bits);}
void wait(BattleState& b,unsigned f){flag(b.view(),0x7df4,f);}
ConstBattleImageView member(const BattlePersistentState& g,ConstBattleImageView a){if(!a.u64(8))throw Unsupported("Spell requires its persistent member");return g.members.at(int(a.u64(8)-1)).view();}
ConstBattleImageView magic(const BattlePersistentState& g,ConstBattleImageView a){return g.magic.at(a.i32(0x46c)).view();}
// Ninjutsu and Dragon Arts direct HP effects share the spell action owner.
bool directTechniqueHP(ConstBattleImageView magic){
    const auto category=magic.u8(0x10);
    if(category!=4&&category!=8)return false;
    const auto mode=magic.u16(0x24);
    const auto formula=magic.i16(0x28);
    const auto target=magic.u8(0x44);
    const bool damage=mode==1&&formula==1&&target==0x88;
    const bool healing=mode==2&&((formula==2&&target==2)||(formula==3&&target==1));
    return magic.u16(0x22)==1&&(damage||healing)&&!(magic.u16(0x42)&~0x108U)&&
        !magic.i16(0x34)&&!magic.i16(0x36)&&!magic.u32(0x38)&&!magic.u8(0x3e)&&!magic.u16(0x40)&&
        magic.i16(0x46)>=0&&magic.i16(0x48)>=0&&magic.i16(0x4a)>=0&&!magic.i16(0x4c)&&
        !(magic.u16(0x56)&~0x203U)&&magic.u8(0x52)<=27&&
        !magic.u8(0x53)&&!magic.u8(0x54)&&!magic.u8(0x55);
}
// Black Magic, Ninjutsu and enemy records with a direct KO payload.
bool directKOMagic(ConstBattleImageView m){
    const auto category=m.u8(0x10),target=m.u8(0x44);
    return (category==2||category==4||category==17)&&(target==0x84||target==0x85)&&
        !m.u16(0x22)&&!m.u16(0x24)&&(m.i16(0x28)==0||m.i16(0x28)==1)&&
        !m.i16(0x34)&&!m.i16(0x36)&&!m.u32(0x38)&&m.u8(0x3e)==1&&m.u16(0x40)==0x80&&
        !(m.u16(0x42)&~0x201U)&&m.i16(0x46)>0&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !m.u32(0x52)&&m.u16(0x56)==1;
}
bool sharedActionMagic(ConstBattleImageView m){
    return std::find(sharedBattleActionScripts.begin(),sharedBattleActionScripts.end(),m.u16(0x36))!=sharedBattleActionScripts.end();
}
// ATK_CAST reads the record's payload directly without starting its action script.
bool scriptedMagicHP(ConstBattleImageView m){
    return sharedActionMagic(m)&&(m.u8(0x10)==1||m.u8(0x10)==2)&&
        m.u16(0x22)==1&&m.u16(0x24)==1&&(m.i16(0x28)==1||m.i16(0x28)==2)&&
        !(m.u16(0x42)&~0x7fdU)&&!m.i16(0x34)&&!m.u32(0x38)&&
        !m.u8(0x3e)&&!m.u16(0x40)&&!(m.u16(0x56)&~0x400U);
}
// Barrier casts queue a magic record for the existing damage-apply owner.
bool barrierMagic(ConstBattleImageView magic){
    const auto category=magic.u8(0x10);
    const auto mode=magic.i16(0x24);
    const auto element=magic.u8(0x3d);
    const bool group=category==14&&mode==6&&magic.u8(0x44)==2&&magic.u16(0x42)==0x200U&&
        !magic.i16(0x48)&&!magic.i16(0x4a);
    const bool internal=category==19&&mode>=6&&mode<=8&&magic.u8(0x44)==1&&!magic.u16(0x42)&&
        magic.i16(0x48)>=0&&!magic.i16(0x4a);
    return (group||internal)&&magic.u16(0x22)==4&&magic.i16(0x28)==1&&magic.i16(0x2a)==1&&
        element&&!(element&(element-1U))&&!magic.i16(0x34)&&!magic.i16(0x36)&&!magic.u32(0x38)&&
        !magic.u8(0x3e)&&!magic.u16(0x40)&&magic.i16(0x46)>0&&!magic.i16(0x4c)&&
        magic.u16(0x56)==0x400U&&magic.u8(0x52)<=27&&
        !magic.u8(0x53)&&!magic.u8(0x54)&&!magic.u8(0x55);
}
bool sustainedFieldMagic(ConstBattleImageView m) {
    const auto category=m.u8(0x10);
    const auto mode=m.u16(0x24),side=m.u16(0x26);
    const bool song=category==10&&mode==2&&side==1&&m.u8(0x44)==0x20&&
        (m.u16(0x42)==0x104||m.u16(0x42)==0x904)&&m.u16(0x56)==0x400;
    const bool dance=category==11&&mode==1&&side==2&&m.u8(0x44)==0x88&&
        m.u16(0x42)==0x184&&m.u16(0x56)==0x401;
    return (song||dance)&&m.u16(0x22)==3&&!m.i16(0x28)&&m.i16(0x2a)>0&&
        m.u16(0x2e)&&!(m.u16(0x2e)&~0x3eU)&&!m.i16(0x34)&&!m.i16(0x36)&&
        !m.u32(0x38)&&!m.u8(0x3d)&&!m.u8(0x3e)&&!m.u16(0x40)&&
        !m.i16(0x46)&&m.i16(0x48)>0&&m.i16(0x4a)>0&&m.i16(0x4c)>0&&
        !m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55);
}
bool physicalMagicHP(ConstBattleImageView m) {
    return m.u16(0x22)==1&&m.u16(0x24)==1&&m.i16(0x28)==8&&!(m.u16(0x42)&~0x5bcU)&&
        !m.u32(0x38)&&!m.u8(0x3e)&&!m.i16(0x34)&&!m.i16(0x36)&&
        !m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55)&&!m.i16(0x4c);
}
bool sharedPhysicalMagic(ConstBattleImageView m) {
    const unsigned target=m.u8(0x44);
    return physicalMagicHP(m)&&m.u8(0x10)==17&&!m.u16(0x40)&&(target==2||target==8)&&m.i16(0x46)>=0&&
        m.i16(0x48)>0&&m.i16(0x4a)>0&&!(m.u16(0x56)&~2U);
}
// Battlefield element spells apply a global tint and multiplier, with no HP or status payload.
bool fieldElementMagic(ConstBattleImageView m) {
    const unsigned element=m.u8(0x3d);
    const auto category=m.u8(0x10);
    const auto flags=m.u16(0x42);
    const bool source=(category==15&&flags==4)||(category==17&&flags==0x84)||(category==19&&!flags);
    return source&&m.u8(0x44)==0x40&&m.u16(0x22)==5&&
        !m.u16(0x24)&&!m.u16(0x26)&&m.i16(0x28)==1&&m.i16(0x2a)>0&&m.i16(0x2c)>0&&
        element&&!(element&(element-1U))&&!m.i16(0x34)&&!m.i16(0x36)&&!m.u32(0x38)&&
        !m.u8(0x3e)&&!m.u16(0x40)&&!m.i16(0x46)&&
        m.i16(0x48)>0&&m.i16(0x4a)>0&&!m.i16(0x4c)&&
        !m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55)&&
        (m.u16(0x56)==0x400||m.u16(0x56)==0x600);
}
// These records dispatch their effects and result through the authored phase-5 script.
bool scriptedEscapeMagic(ConstBattleImageView m){
    const bool teleport=m.u8(0x10)==1&&m.i16(0x36)==12&&m.i16(0x34)==7&&m.u8(0x3c)==4&&
        m.i16(0x28)==2&&m.u16(0x42)==0x8000U&&m.i16(0x46)==51&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.u16(0x40)&&!m.u16(0x56);
    const bool smoke=m.u8(0x10)==4&&m.i16(0x36)==75&&!m.i16(0x34)&&!m.u8(0x3c)&&
        m.i16(0x28)==1&&!m.u16(0x42)&&!m.i16(0x46)&&m.i16(0x48)==68&&m.i16(0x4a)==68&&m.u16(0x40)==1&&m.u16(0x56)==1;
    return (teleport||smoke)&&m.u8(0x44)==2&&!m.u16(0x22)&&!m.u16(0x24)&&!m.u16(0x26)&&!m.i16(0x2a)&&!m.i16(0x2c)&&
        !m.u32(0x38)&&!m.u8(0x3d)&&!m.u8(0x3e)&&!m.i16(0x4c)&&!m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55);
}
bool supportContext(ConstBattleImageView m){return battleSupportFAbilityFamily(m)||battleFullCureMagicFamily(m);}
bool plainContext(ConstBattleImageView a,ConstBattleImageView m){const int id=a.i32(0x46c);return id!=1&&id!=2&&id!=3&&(battlePlainHPMagicFamily(m)||battleGroupHPMagicFamily(m)||battleSharedHPMagicFamily(m)||battleBlueHPMagicFamily(m)||battlePiercingBlastFamily(m)||directTechniqueHP(m)||(supportContext(m)&&m.u16(0x22)==1));}
bool statusContext(ConstBattleImageView a,ConstBattleImageView m){const int id=a.i32(0x46c);return id!=1&&id!=2&&id!=3&&battleStatusMagicFamily(m);}
bool ailmentContext(ConstBattleImageView a,ConstBattleImageView m){return a.i32(0x46c)!=1&&a.i32(0x46c)!=2&&a.i32(0x46c)!=3&&battleAilmentMagicFamily(m);}
bool incapacitationContext(ConstBattleImageView a,ConstBattleImageView m){return a.i32(0x46c)!=1&&a.i32(0x46c)!=2&&a.i32(0x46c)!=3&&battleIncapacitationMagicFamily(m);}
bool familyContext(ConstBattleImageView a,ConstBattleImageView m);
bool restorationMagic(ConstBattleImageView m) {
    return m.u8(0x10)==17&&m.i16(0x34)==3&&m.u8(0x3e)==2&&m.u16(0x40)==0xffff&&
        !m.u16(0x22)&&!m.u16(0x24)&&!m.u32(0x38)&&!m.i16(0x36)&&
        m.u16(0x42)==0x10&&!m.i16(0x46)&&!m.i16(0x48)&&!m.i16(0x4a)&&
        !m.i16(0x4c)&&!m.u32(0x52)&&!m.u16(0x56);
}
// Technique-category records outside every earlier family (songs, dances, monk, knight and
// ninja arts, Soul Despair). Their cast, use and effect steps follow the general original
// routines; tests/fixtures/technique_magic_arm.txt holds the original images for the retail
// records.
bool techniqueRecord(ConstBattleImageView m){
    const unsigned cat=m.u8(0x10),kind=m.u16(0x22),mode=m.u16(0x24);
    const bool shape=(!kind&&!mode)||(kind==1&&mode>=1&&mode<=3)||(kind==2&&mode==1);
    return (cat==4||cat==5||cat==6||cat==8||cat==9||cat==10||cat==11||cat==16||cat==17||cat==19)&&shape&&
        !m.i16(0x34)&&!m.i16(0x36)&&m.u8(0x3e)<=2&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool techniqueContext(ConstBattleImageView a,ConstBattleImageView m){
    return a.i32(0x46c)>3&&techniqueRecord(m)&&!battlePhysicalMagicFamily(m)&&!scriptedMagicHP(m)&&!familyContext(a,m);
}
bool ownedContext(ConstBattleImageView a,ConstBattleImageView m){return familyContext(a,m)||techniqueContext(a,m);}
bool familyContext(ConstBattleImageView a,ConstBattleImageView m){return plainContext(a,m)||statusContext(a,m)||battleRegenMagicFamily(m)||battleControlMagicFamily(m)||ailmentContext(a,m)||incapacitationContext(a,m)||battleRevivalMagicFamily(m)||battleShapeMagicFamily(m)||battleAutoMagicFamily(m)||battlePetrificationMagicFamily(m)||battleUtilityMagicFamily(m)||battleDrainMagicFamily(m)||battleFormulaMagicFamily(m)||battleWeaponStatusMagicFamily(m)||supportContext(m)||directKOMagic(m)||restorationMagic(m)||barrierMagic(m)||sustainedFieldMagic(m)||fieldElementMagic(m)||sharedPhysicalMagic(m)||(a.i32(0x468)==2&&battleConsumableMagicFamily(m));}
template<class F,class... A> void call(const F& f,const char* name,A... a){if(!f)throw Unsupported(std::string("Spell requires ")+name);f(a...);}
void clearResolved(BattleImageView v){v.put32(0x7e9c,0);for(unsigned p=0x7ea0;p<=0x7f00;p+=8)v.put64(p,0);}
void copyTargets(BattleState& b){auto v=b.view();clearResolved(v);v.put32(0x7e9c,v.u32(0x7f08));for(unsigned i=0;i<v.u32(0x7f08);++i)v.put64(0x7ea0+8*i,v.u64(0x7f10+8*i));}
void stamp(BattleState& b,unsigned k){auto v=b.view();const auto a=b.actor(k);if(v.u32(0x7df0)&0x200U)return;for(unsigned i=0;i<v.u32(0x7e9c);++i){auto t=b.actor(slotOf(v.u64(0x7ea0+8*i)));t.put64(0x4f0,battleActorHandle(int(k)));t.put32(0x4f8,a.u32(0x418));t.put32(0x4fc,a.u32(0x46c));}}
void allWait(BattleState& b,const BattleActionServices& s){for(unsigned i=0;i<13;++i)if(b.actor(i).u8(0)&&!b.actor(i).u8(0x504))call(s.waitAnimation,"SetChrWaitAnim",i);}
void applyRequest(BattleState& b){auto v=b.view();resolveBattleAttackTargets(b);v.put16(0x7db0,0x101);if(!v.u8(0x6e7c))v.put16(0x7db4,0x101);wait(b,8);}
}
void setBattleSpellTargets(BattleState& b,BattlePersistentState& g,unsigned partySlots,unsigned k,const BattleActionServices& s,const BattleSpellServices& p){
    auto v=b.view();const auto a=b.actor(k);const auto m=magic(g,a);const int pass=a.i32(0x41c);if(pass<0||pass>1)throw Unsupported("Spell target pass range");
    const auto mode=a.u32(0x434+4*pass);const auto chosen=a.u64(0x448+8*pass);unsigned mask=0;
    if(a.i32(0x468)==1&&(m.u16(0x42)&0x200U))for(unsigned i=0;i<13;++i){const auto t=b.actor(i);if(t.u8(0)&&(t.u32(0xb8)&0x10000000U)&&!(t.u32(0xb4)&0xc0U)&&!(t.u32(0xb8)&0x20400U))throw Unsupported("Spell Runic interception requires its native effect/refund owner");}
    if(m.u8(0x3e)==2&&(a.i32(0x14)!=0||mode<4))mask=(m.u16(0x40)>>5)&6;
    if((a.i32(0x14)==0&&mode<4)||(a.i32(0x14)==1&&mode>3))mask|=1;
    if(mode==2&&a.i32(0x14)==1&&!mask){setBattleActionTargetBuffer(b,g,partySlots,mode,0);return;}
    if((mode==3||mode==7)&&restorationMagic(m)){setBattleFallenTargetBuffer(b,partySlots,mode==7,mask);return;}
    // SetAtkTargetBuf mode 6: SetRandomTarget on the monster side (FFOracle auto.set_atk_target_buf,
    // ARM tgtbuf). Mask bit 0 plays no part in the draw; with no stone / KO bits it is the random
    // monster path already ported, and the mask is left in +0x7e98.
    if(mode==6&&!(mask&6U)&&!p.retainTargetMode6){setBattleActionTargetBuffer(b,g,partySlots,mode,0);v.put32(0x7e98,mask);return;}
    const bool allActors=mode==8&&(battleSupportFAbilityFamily(m)||fieldElementMagic(m));
    const bool randomAlly=mode==12&&!p.retainTargetMode12;
    if(mode!=0&&mode!=1&&mode!=4&&mode!=5&&mode!=9&&!allActors&&!randomAlly)throw Unsupported("Spell action target mode "+std::to_string(mode)+" requires its native owner");
    for(unsigned p=0x7f80;p<=0x7fe0;p+=8)v.put64(p,0);clearResolved(v);v.put32(0x7f04,0);v.put32(0x7f08,0);
    for(unsigned p=0x7f10;p<=0x7f68;p+=8)v.put64(p,0);v.put64(0x7f6c,0);v.put64(0x7f74,0);
    const auto cacheRandom=[&](int side,unsigned selectionMask,std::optional<unsigned> exclude={}){
        if(setBattleRandomTarget(b,g,partySlots,side,selectionMask,exclude)){
            v.put64(0x7f10,v.u64(0x7ea0));v.put32(0x7f08,1);
        }
        clearResolved(v);
    };
    const auto add=[&](unsigned i){const auto t=b.actor(i);if(!t.u8(0)||(t.u32(0xb8)&0x20400U)||(t.i32(0x14)==0&&(t.u32(0xb8)&0x800U))||(!(mask&2)&&(t.u32(0xb4)&0x40U))||(!(mask&4)&&(t.u32(0xb4)&0x80U)))return;const auto n=v.u32(0x7f08);v.put64(0x7f10+8*n,battleActorHandle(int(i)));v.put32(0x7f08,n+1);};
    if(randomAlly){
        // SetAtkTargetBuf case 12 excludes the caster by slot identity for this draw only.
        cacheRandom(a.i32(0x14)!=0,mask|8U,k);
        v.put64(0x7e90,0);
    }else if(sharedPhysicalMagic(m)&&(mode==1||mode==5)){
        for(unsigned i=mode==1?0:5;i<(mode==1?partySlots:13);++i)add(i);
    }else if(sustainedFieldMagic(m)&&mode==5){
        for(unsigned i=5;i<13;++i)add(i);
    }else if(allActors){
        for(unsigned i=0;i<13;++i)add(i);
    }else if(supportContext(m)&&(mode==1||mode==5)){
        const unsigned first=mode==5?5:0,last=mode==1?partySlots:13;
        for(unsigned i=first;i<last;++i)add(i);
    }
    else if(ownedContext(a,m)&&(mode==1||mode==5)){
        if(!p.targetList)throw Unsupported("Spell all-target execution requires original model target ordering");
        for(int i:p.targetList(partySlots,mode==1?0:4,mode==1?1U:4U)){if(i<0||i>=13)throw Unsupported("Spell target list returned an invalid actor");add(unsigned(i));}
    }else if(mode==1){for(unsigned i=0;i<partySlots;++i)add(i);}else if(mode==5){for(unsigned i=5;i<13;++i)add(i);}else if(chosen){const auto i=slotOf(chosen);if(mode==9||b.actor(i).i32(0x14)==int(mode==4))add(i);}
    if(!v.u32(0x7f08)&&!(mask&1)){
        if(mode==4&&a.i32(0x14)==0){if(!s.enemyFallback)throw Unsupported("Spell requires original enemy fallback");const auto next=s.enemyFallback(k);if(next){v.put64(0x7f10,battleActorHandle(int(*next)));v.put32(0x7f08,1);}}
        else if(mode==0||mode==4){
            if(p.retainRandomFallback)throw Unsupported("Spell requires original random target fallback");
            // SetAtkTargetBuf (FFOracle auto.set_atk_target_buf): without a usable chosen target and
            // with mask bit 0 clear, SetRandomTarget draws from the mode's side with the same mask.
            cacheRandom(mode==4?1:0,mask);
        }
    }
    v.put32(0x7e98,mask);
}
namespace {
void generalMagicDamage(BattleState& b,BattlePersistentState& g,unsigned k,unsigned n);
void targetDamage(BattleState& b,BattlePersistentState& g,unsigned k,unsigned n){
    auto v=b.view();auto a=b.actor(k),t=b.actor(n);const auto m=magic(g,a);if(!(t.u32(0xbc)&1U))return;
    if(techniqueContext(a,m)){generalMagicDamage(b,g,k,n);return;}
    bool reflected=false;for(unsigned i=0;i<v.u32(0x7f08);++i)if((b.actor(slotOf(v.u64(0x7f10+8*i))).u32(0xbc)&4U)&&v.u64(0x7f80+8*i)==battleActorHandle(int(n))){reflected=true;break;}
    const bool weaponStatus=battleWeaponStatusMagicFamily(m);
    const bool scriptedHP=scriptedMagicHP(m);
    const bool owned=battlePhysicalMagicFamily(m)||ownedContext(a,m)||scriptedHP||reflected;
    if(scriptedHP&&(m.u16(0x42)&0x40U))flag(v,0x7df0,0x10000U);
    if(ownedContext(a,m)&&a.i32(0x468)==1&&(m.u16(0x42)&0x200U)&&(t.u32(0xc0)&0x100000U))throw Unsupported("Spell Runic chant interruption requires its native refund owner");
    // The original attribution uses the source side. Retain the archived
    // early-spell image contract; newly owned contexts use native source.
    flag(t,0x1a4,owned&&m.u8(0x10)==3?6:2);const int side=owned?a.i32(0x14):t.i32(0x14);
    if(side==0||side==1)flag(t,0x1a4,side==0?0x80:0x100);t.put32(0x1a8,m.u8(0x3d));
    if(m.u16(0x56)&0x400U)flag(t,0xbc,0x200);
    if((battleUtilityMagicFamily(m)||supportContext(m))&&m.i16(0x34)==4)applyBattleDispel(b,n);
    if((battleConsumableMagicFamily(m)||restorationMagic(m))&&m.i16(0x34)==3){t.put32(0xc8,9999);t.put32(0xd0,999);flag(t,0xbc,0x39);}
    if((battleRevivalMagicFamily(m)||battleFullCureMagicFamily(m))&&m.i16(0x34)==1){t.put32(0xc8,9999);flag(t,0xbc,0x19);}
    if(battleConsumableMagicFamily(m)&&m.u16(0x22)){
        int d=calcBattleMagicDamage(b,g,k,n);if(!(t.u32(0x84)&0x80U))d=word(-std::int64_t(d));
        if(m.u16(0x22)==1){t.put32(0xc8,clampBattleHPDelta(b,word(std::int64_t(t.i32(0xc8))+d)));flag(t,0xbc,0x19);}
        else{t.put32(0xd0,word(std::int64_t(t.i32(0xd0))+d));t.put32(0xc8,std::clamp(t.i32(0xc8),-999,999));flag(t,0xbc,0x29);} // Original MP helper clamps C8, not D0.
        if(!a.u8(0x630))flag(t,0xbc,0x20000000U);
    }
    else if(battleFormulaMagicFamily(m))calcBattleFormulaHPDamage(b,g,k,n);
    else if(battleDrainMagicFamily(m))calcBattleTransferMagicDamage(b,g,k,n);
    else if(battlePhysicalMagicFamily(m)||weaponStatus)calcBattlePhysicalMagicHPDamage(b,g,k,n);
    else if(scriptedHP||plainContext(a,m)||(battleControlMagicFamily(m)&&m.u16(0x22)==1))calcBattlePlainMagicHPDamage(b,g,k,n);
    else if(m.u16(0x22)==1){if(m.u16(0x24)!=2||(m.u16(0x42)&2U))throw Unsupported("Spell HP mode/drain requires its native owner");
        const auto d=calcBattleMagicDamage(b,g,k,n);const auto pending=word(std::int64_t(t.i32(0xc8))+((t.u32(0x84)&0x80U)?d:-std::int64_t(d)));
        t.put32(0xc8,std::clamp(pending,-9999,9999));flag(t,0xbc,0x19);if(!a.u8(0x630))flag(t,0xbc,0x20000000);
    }else if(sustainedFieldMagic(m)){
        a.put32(0x500,a.u32(0x46c));flag(a,0xb8,0x200000U);flag(a,0xbc,0x800);
        calcBattleFieldParam(b,g);
    }else if(barrierMagic(m))t.put32(0x134,a.u32(0x46c));
    else if(fieldElementMagic(m)){v.put32(0x7db8,a.u32(0x46c));flag(v,0x7df0,2);}
    else if(m.u16(0x22)!=0)throw Unsupported("Spell damage family requires its native owner");
    if(m.u8(0x3e)==2){flag(t,0xd8,unsigned(std::int32_t(m.i16(0x40))));flag(t,0xbc,0x41);}else if(m.u8(0x3e)==1&&(weaponStatus||directKOMagic(m)||ailmentContext(a,m)||incapacitationContext(a,m)||battleShapeMagicFamily(m)||battleAutoMagicFamily(m)||battlePetrificationMagicFamily(m)||battleUtilityMagicFamily(m))){
        unsigned mask=unsigned(std::int32_t(m.i16(0x40)));if(t.i32(0x14)==1)mask&=~0x2000U;mask&=~t.u32(0x94);
        if(!(t.u32(0xb8)&0x10000U)&&mask){flag(t,0xe0,mask);flag(t,0xbc,0x81);}else flag(t,0xbc,2);
    }else if(m.u8(0x3e))throw Unsupported("Spell status addition requires its native owner");
    if(m.u32(0x38)){
        if(!weaponStatus&&!statusContext(a,m)&&!battleRegenMagicFamily(m)&&!battleControlMagicFamily(m)&&!ailmentContext(a,m)&&!battleUtilityMagicFamily(m)&&!battleBlueHPMagicFamily(m)&&!supportContext(m))throw Unsupported("Spell timed statuses require their native owners");
        unsigned count=1;if(!(m.u16(0x42)&0x100U)){count=0;for(unsigned j=0;j<v.u32(0x7f08);++j){const auto candidate=b.actor(slotOf(v.u64(0x7f10+8*j)));if(!(candidate.u32(0xb4)&0xc0U)&&!(candidate.u32(0xb8)&0xc00U))++count;}}
        for(unsigned kind=0;kind<18;++kind)if(m.u32(0x38)&(1U<<kind)){
            if(kind==6?queueBattleAttackFactor(b,n,m.i16(0x32),count):(kind==12||kind==13)?calcBattleUtilityMagicStatus(b,n,kind,m.i16(0x32),count):(kind==3||kind==5||kind==17)?calcBattleControlMagicStatus(b,n,kind,m.i16(0x32),count):kind==4?calcBattleRegenMagicStatus(b,n,m.i16(0x32),count):calcBattleFactorMagicStatus(b,n,kind,m.i16(0x32),count))t.put32(0xbc,(t.u32(0xbc)&~2U)|0x101U);
            else if(!(t.u32(0xbc)&1U))flag(t,0xbc,2);
        }
    }
}
void hitAndDamage(BattleState& b,BattlePersistentState& g,unsigned party,unsigned k,bool retainReflection){
    auto v=b.view();
    setBattleMagicHits(b,g,party,k,retainReflection);
    copyTargets(b);
    for(unsigned i=0;i<v.u32(0x7f08);++i){unsigned n=slotOf(v.u64(0x7f10+8*i));if(b.actor(n).u32(0xbc)&4U)n=slotOf(v.u64(0x7f80+8*i));targetDamage(b,g,k,n);}
    resolveBattleAttackTargets(b);stamp(b,k);
}
void effect(BattleState& b,const BattlePersistentState& g,unsigned k,const BattleSpellServices& s,bool casting){
    const auto a=b.actor(k);const auto m=magic(g,a);if(casting){call(s.effect,"PlayMagicStartEffect",3,int(m.u8(0x10))-1,int(k),-1,-1,7,a.i32(0x17c),a.u8(0x83c)!=0);return;}
    const bool directTechnique=directTechniqueHP(m);
    const bool hasSharedEffect=m.i16(0x48)>0||m.i16(0x4a)>0;
    const bool technique=techniqueContext(a,m);
    const bool shared=battleSharedHPMagicFamily(m)||sharedPhysicalMagic(m)||(hasSharedEffect&&
        (technique||supportContext(m)||battleBlueHPMagicFamily(m)||battleFormulaMagicFamily(m)||directTechnique||barrierMagic(m)||sustainedFieldMagic(m)||fieldElementMagic(m)));
    const unsigned flags=m.u16(0x56);
    if((!ownedContext(a,m)&&(m.u8(0x52)||m.u8(0x53)||m.u8(0x54)||m.u8(0x55)))||
       (flags&((shared||directTechnique||technique)?0U:(directKOMagic(m)||battleControlMagicFamily(m)||ailmentContext(a,m)||incapacitationContext(a,m)||battleShapeMagicFamily(m)||battleAutoMagicFamily(m)||battlePetrificationMagicFamily(m)||battleUtilityMagicFamily(m)||battleDrainMagicFamily(m)||battleFormulaMagicFamily(m)||battleBlueHPMagicFamily(m)||supportContext(m))?0x202U:(battleGroupHPMagicFamily(m)||battleRegenMagicFamily(m)||battleRevivalMagicFamily(m))?0x20aU:0x20bU))||
       (!shared&&(m.i16(0x48)||m.i16(0x4a))))throw Unsupported("Spell group/palette/shake effects require their native owners");
    const auto v=b.view();const auto count=v.u32(0x7e9c);
    if(s.retainReflectionBoundary&&shared)for(unsigned i=0;i<count;++i)if(b.actor(slotOf(v.u64(0x7ea0+8*i))).u32(0xbc)&4U)throw Unsupported("Spell reflected effect requires its native owner");
    unsigned reflected=0;for(unsigned i=0;i<count;++i)reflected+=bool(b.actor(slotOf(v.u64(0x7ea0+8*i))).u32(0xbc)&4U);
    bool perTarget=true;
    if(shared&&count){const auto first=slotOf(v.u64(0x7ea0));const int side=b.actor(first).i32(0x14);const int selected=side==0?1:side==1?2:0;
        if(selected&&m.i16(0x46+2*selected)>0&&(count>1||m.i16(0x46)<1)){
            if(reflected<count)call(s.effect,"shared target effect",4,m.i16(0x46+2*selected)-1,int(k),int(first),int(m.u8(0x4e +selected)),(flags&2U)?0:7,a.i32(0x17c),a.u8(0x83c)||((v.u32(0x7de8)&4U)&&(flags&4U)));
            if(reflected<count&&m.u8(0x52))for(unsigned i=0;i<count;++i){const auto target=slotOf(v.u64(0x7ea0+8*i));if(b.actor(target).u32(0xbc)&0x3f0U)call(s.targetPalette,"shared target palettes",target,unsigned(m.u8(0x52)-1),0);}
            perTarget=false;
        }
    }
    int stagger=0;for(unsigned i=0;i<count;++i){const unsigned target=slotOf(v.u64(0x7ea0+8*i));
        if(s.retainReflectionBoundary&&!shared&&(b.actor(target).u32(0xbc)&4U))throw Unsupported("Spell reflected effect requires its native owner");
        if(b.actor(target).u32(0xbc)&4U){const auto mirror=g.magic.at(21).view();const auto f=mirror.u16(0x56);
            call(s.effect,"Reflect target effect",4,mirror.i16(0x46)-1,int(k),int(target),int(mirror.u8(0x4e)),(f&2U)?0:7,a.i32(0x17c),a.u8(0x83c)||((b.actor(target).i32(0x14)==0)&&!(f&4U))||((v.u32(0x7de8)&4U)&&(f&4U)));continue;}
        if(perTarget&&m.i16(0x46)>0){call(s.effect,"PlayTargetMagicEffect",4,m.i16(0x46)-1,int(k),int(target),int(m.u8(0x4e)),(flags&2U)?0:7,a.i32(0x17c),a.u8(0x83c)||((b.actor(target).i32(0x14)==0)&&!(flags&4U))||((v.u32(0x7de8)&4U)&&(flags&4U)));
            const int delay=stagger;if((shared||technique||battleControlMagicFamily(m)||ailmentContext(a,m)||incapacitationContext(a,m)||battleUtilityMagicFamily(m)||battleDrainMagicFamily(m)||battleFormulaMagicFamily(m)||battleBlueHPMagicFamily(m)||supportContext(m))&&(flags&8U)){call(s.effectDelay,"staggered target effect elapsed",stagger);stagger+=3;}
            if(ownedContext(a,m)&&m.u8(0x52)&&(b.actor(target).u32(0xbc)&0x3f0U))call(s.targetPalette,"target palette rotation",target,unsigned(m.u8(0x52)-1),delay);
        }
    }
}
}
void setBattleMagicHits(BattleState& b,BattlePersistentState& g,unsigned party,unsigned k,bool retainReflection){
    auto v=b.view();auto a=b.actor(k);const auto m=magic(g,a);
    for(unsigned i=0;i<v.u32(0x7f08);++i){const auto n=slotOf(v.u64(0x7f10+8*i));auto t=b.actor(n);
        if(!battleMagicHit(b,g,k,n)){flag(t,0xbc,2);continue;}
        if(retainReflection&&!(a.u32(0xb8)&0x1000U)&&(m.u16(0x42)&1)&&(t.u32(0xb8)&0x20U)&&!(t.u32(0xb4)&0xc0U))throw Unsupported("Spell Reflect requires its native bounce owner");
        if(checkBattleMagicReflect(b,g,party,k,n)){auto d=b.actor(slotOf(v.u64(0x7f80+8*i)));if(battleMagicHit(b,g,k,slotOf(v.u64(0x7f80+8*i)),true))flag(d,0xbc,1);else d.put32(0xbc,(d.u32(0xbc)&~6U)|2U);}
        else flag(t,0xbc,1);
    }
}
void applyBattleSpellTargetDamage(BattleState& b,BattlePersistentState& g,unsigned caster,unsigned target){
    const auto a=b.actor(caster);const auto m=magic(g,a);if(a.i32(0x46c)>3&&!battlePhysicalMagicFamily(m)&&!ownedContext(a,m))throw Unsupported("SetMagicDamage requires its owned spell family");targetDamage(b,g,caster,target);
}
std::vector<int> battleSpellCommandList(const BattlePersistentState& g,const BattleMemberTables& tables,int id,int command,const std::array<std::int32_t,640>& bag,const std::function<int(int)>& count,bool memorandom){
    if(!command)return {};const auto c=g.commands.at(command).view(),m=g.members.at(id).view();std::array<std::uint8_t,32> bits{};const auto owner=g.members.at(m.i8(0x30)).view();for(unsigned i=0;i<32;++i)bits[i]=owner.u8(0x5c+i);
    const auto known=resolvedMagicKnowledge(tables.initial.categories,tables.initial.links,g.sharedMagic.at(g.bagSide),bits);
    const int cols=(c.u16(0x1e)&4U)?3:2;std::vector<int> out;std::size_t keep=0;
    for(unsigned cat=0;cat<20;++cat)if(c.u32(0x20)&(1U<<cat)){
        if(!cat){for(int item:bag)if(item>0&&count(item)>0&&battleItemSelectable(g,command,item,true))out.push_back(item);continue;}
        for(unsigned sid=0;sid<g.magicCount;++sid){if(g.magic.at(int(sid)).view().u8(0x10)!=cat)continue;
            if(sid>=known.size()||!known[sid]){if(!(c.u8(0x2c)&8U))out.push_back(0);}
            else if(memorandom||!(c.u16(0x1e)&0x2000U)||(m.u8(0x2b4+sid/8)&(1U<<(sid&7)))){out.push_back(int(sid));keep=std::max(keep,out.size());}
            if(out.size()>640)throw Unsupported("Spell category list exceeds original scratch owner");
        }
        while(keep%cols)++keep;out.resize(keep,0);
    }
    return out;
}
int battleMagicCost(const BattlePersistentState& g,ConstBattleImageView a,ConstBattleImageView m){
    const auto type=m.u8(0x18);if(type!=1&&type!=2)return 0;
    if(g.boosts.on(StoryBoosts::freeMagic)&&a.u8(0)&&a.i32(0x14)==0)return 0;
    const int base=m.u8(0x19);int v=base;
    if(a.u8(0)&&a.i32(0x14)==0){const auto p=member(g,a);v=std::max(0,mul(std::clamp(word(std::int64_t(p.i32(0x190))+100),0,200),v)/100);v=std::max(0,mul(std::clamp(word(100LL-p.i32(0x154)),0,100),v)/100);}
    if(base)v=std::max(1,v);
    if((m.u8(0x10)==1||m.u8(0x10)==2)&&a.u8(0)&&a.i32(0x14)==0)v=std::max(0,mul(std::clamp(word(std::int64_t(member(g,a).i32(0x194))+100),0,200),v)/100);
    return v;
}
bool battleMagicSealedOK(ConstBattleImageView a,ConstBattleImageView m){return (m.u8(0x10)>16&&!(a.u32(0xb4)&0x20U))||((!(a.u32(0xb4)&8U)||!(m.u8(0x20)&0x20U))&&(!(a.u32(0xb4)&0x20U)||(m.u8(0x20)&0x40U)));}
void checkBattleSpellMenu(BattleState& b,const BattlePersistentState& g,const std::function<void()>& update){
    auto v=b.view();const auto a=b.actor(slotOf(v.u64(0x6e20)));const auto owner=g.members.at(member(g,a).i8(0x30)).view();const int n=v.i32(0x6fc8);if(n<0||n>640)throw Unsupported("Spell list count range");
    for(int i=0;i<n;++i){const int id=v.i32(0x6fcc+4*i);bool on=false;if(id>0){const auto m=g.magic.at(id).view();const int ct=m.u8(0x18);on=((a.u32(0xc0)&0x40000000U)||(owner.u8(0x2b4+id/8)&(1U<<(id&7))))&&battleMagicSealedOK(a,m)&&(ct==0||((ct==1||ct==2)&&battleMagicCost(g,a,m)<=a.i32(0x38)));}v.put8(0x79cc+i,on);}
    if(update)update();
}
void startBattleSpellMenu(BattleState& b,const BattlePersistentState& g,const BattleMenuServices& s,bool build,bool keep){
    auto v=b.view();const auto c=g.commands.at(v.i32(0x6e28)).view();const auto a=b.actor(slotOf(v.u64(0x6e20)));const int depth=a.i32(0x478),cols=(c.u16(0x1e)&4U)?3:2;
    if(depth<0||depth>=4)throw Unsupported("Spell widget depth range");v.put32(0x6fc4,cols);
    if(build){for(unsigned p=0x6fc8;p<0x79cc;++p)v.put8(p,255);for(unsigned p=0x79cc;p<0x7c4c;++p)v.put8(p,0);v.put32(0x6e14,std::int32_t(c.i16(0x1e)));
        if(!s.makeItemList)throw Unsupported("Spell menu requires MakeListToCommand");const auto raw=s.makeItemList();int n=0;
        for(unsigned i=0;i<raw.size();){if(i+unsigned(cols)<raw.size()&&i%cols==0&&!raw[i]&&!raw[i+1]&&!raw[i+2]){i+=cols;continue;}v.put32(0x6fcc+4*n++,raw[i++]);}
        const int size=std::max(cols,n),padded=((size%cols)+(size/cols))*cols;if(padded>640)throw Unsupported("Rounded spell list range");v.put32(0x6fc8,padded);
    }
    v.put32(0x6e18,2);if(build)call(s.prepareItemList,"spell list widgets",false);checkBattleSpellMenu(b,g,s.updateItemRows);
    if(build&&v.u8(0x6e2d)&&!keep)call(s.firstItemRow,"remembered spell cursor",int(member(g,a).i16(0x4a0+2*depth)));
}
void clearBattlePoisonStatus(BattleState& b,unsigned slot){auto a=b.actor(slot);const auto removed=a.u32(0xdc)&a.u32(0xb4);if(removed&~3U)throw Unsupported("ClsStatus requires its native non-poison owner");if(removed&3U)a.put32(0xb4,a.u32(0xb4)&~3U);}
bool battleMagicHit(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target,bool reflected){
    const auto a=b.actor(attacker),t=b.actor(target);const auto m=magic(g,a);const auto flags=m.u16(0x42);const auto st=t.u32(0xb4);
    if(((a.u32(0xc0)&0x2000U)&&t.i32(0xa4))||((a.u32(0xc0)&0x4000U)&&(st&0x2000U))||((t.u32(0xb8)&0xc10U)&&!(flags&0x80U)))return false;
    if((st&0x80U)&&(m.u8(0x3e)!=2||!(m.u16(0x40)&0x80U)))return false;if((st&0x40U)&&(m.u8(0x3e)!=2||!(m.u16(0x40)&0x40U)))return false;
    if((t.i32(0xa4)&&!(m.u8(0x20)&8U))||((flags&8U)&&(st&0x2000U)))return false;
    if(m.i16(0x34)==5||(flags&4U)||(a.u32(0xb8)&0x2000U)||a.i32(0x14)==t.i32(0x14)||(!reflected&&(t.u32(0xb8)&0x20U)&&(flags&1U)))return true;
    int stat=battleCharacterParam(b,a,0,0);const int f=m.i16(0x28);if(f==1||f==2)stat=battleCharacterParam(b,a,4,f==1?3:4);
    const auto h=word(std::int64_t(m.u8(0x1a))-asr(t.i32(0x64),(st>>2)&1));return g.random.rand(9999)<=word(std::int64_t(mul(h,100))+mul(h,stat)/2);
}
int calcBattleMagicDamage(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target){
    auto a=b.actor(attacker);const auto t=b.actor(target);const auto m=magic(g,a);if(a.u8(0x631))return word(1LL-t.i32(0x30));if(a.u8(0x154))return a.i32(0x158);
    const auto flags=m.u16(0x42);if(flags&0x400U)flag(a,0xb8,0x8000);if(flags&0x10U)flag(a,0xb8,0x4000);if(flags&0x20U)flag(a,0xc0,0x2000000);
    const int e=calcBattleElementPoint(b,target,m.u8(0x3d),true),f=m.i16(0x28);const bool extended=f>=3&&f<=7;if(f<1||f>8)throw Unsupported("Spell damage formula "+std::to_string(f)+" requires its native owner");
    int d,mult=64;
    if(extended){const auto source=m.u16(0x26)==2?t:a;int base=0;
        if(f==3)base=mul(source.i32(0x2c),m.i16(0x2a))/100;
        else if(f==4)base=mul(source.i32(0x30),m.i16(0x2a))/100;
        else if(f==5)base=mul(word(std::int64_t(source.i32(0x2c))-source.i32(0x30)),m.i16(0x2a))/100;
        else if(f==6)base=mul(m.i16(0x2c),m.i16(0x2a));
        else base=word(std::int64_t(g.random.rand(std::max(0,int(m.i16(0x2a)))))+m.i16(0x2c));
        d=mul(base,64);if(!(flags&0x20U)&&!(a.u32(0xc0)&0x2000000U))d=word(std::int64_t(g.random.rand(std::max(128,d/20)))+d);
    }else if(f==8){const MemberStatusImage* p=nullptr;if(a.u64(8))p=&g.members.at(int(a.u64(8)-1));setBattleUseWeaponParam(a,p,g,a.i32(0x174));
        const int physical=calcBattlePhysicalAttackDamage(b,g,attacker,target,m.i16(0x2a));d=physical<0?word(-std::int64_t(physical)):physical;
        if(m.i16(0x2c)>0)d=mul(d,m.i16(0x2c))/100;d=mul(d,64);
    }else{d=word(std::int64_t(mul(std::max(1,int(m.i16(0x2c))),m.i16(0x2a)))*64);const auto stat=battleCharacterParam(b,a,4,f==1?3:4);
        mult=a.i32(0x14)==0?word(std::int64_t(mul(word(std::int64_t(battleCharacterParam(b,a,0,0))+mul(stat,2)),64)/9)+64):mul(std::max<int>(stat,1),16);
        if(!(flags&0x20U)&&!(a.u32(0xc0)&0x2000000U))d=word(std::int64_t(g.random.rand(std::max(128,d/20)))+d);
    }
    d=asr(mul(mul(d,e<0?-e:e)/16,mult),6);
    if(f!=6&&f!=8&&a.i32(0x14)!=t.i32(0x14)&&!(flags&0x10U)&&!(a.u32(0xb8)&0x4000U)&&m.u16(0x24)!=3){
        const int md=(t.u32(0xb4)&0x20U)?0:t.i32(0x60);d=mul(255-std::min(255,md),d)/255;
        if(!(e<0&&t.i32(0x14c)<101))d=mul(d,t.i32(0x14c))/32;
        if(t.i32(0x14)==0)d=mul(std::max(0,word(512LL-battleCharacterParam(b,t,4,3)-battleCharacterParam(b,t,4,4))),d)/512;
    }
    if(!extended&&f!=8&&m.u8(0x10)&&a.i32(0x468)!=2){d=calcBattleRevisionDamage(b,g,attacker,d,false);if((m.u8(0x10)==1||m.u8(0x10)==2)&&a.u8(0)&&a.i32(0x14)==0)d=std::max(0,mul(std::clamp(word(std::int64_t(member(g,a).i32(0x198))+100),0,200),d)/100);}
    if(f!=8&&a.i32(0x14)!=t.i32(0x14))d=asr(d,(t.u32(0xb8)>>20)&1);int value=asr(d,6);
    if(!(flags&0x100U)){unsigned n=0;const auto v=b.view();for(unsigned i=0;i<v.u32(0x7f08);++i){const auto x=b.actor(slotOf(v.u64(0x7f10+8*i)));if(!(x.u32(0xb4)&0xc0U)&&!(x.u32(0xb8)&0xc00U))++n;}if(n>1)value=mul(t.i32(0x14)==0?500:700/int(n)+300,value)/1000;}
    value=mul(std::max(0,value),t.i32(0x150))/100;return e<0?value:word(-std::int64_t(value));
}
bool battlePhysicalMagicFamily(ConstBattleImageView m){
    return sharedPhysicalMagic(m)||(physicalMagicHP(m)&&!(m.u16(0x56)&0x20bU)&&!m.i16(0x48)&&!m.i16(0x4a));
}
bool battleWeaponStatusMagicFamily(ConstBattleImageView m){
    if(m.u8(0x10)!=17||m.u16(0x22)!=1||m.u16(0x24)!=1||m.i16(0x28)!=8||
       (m.u16(0x42)&~0x5bcU)||m.i16(0x34)||m.i16(0x36)||
       m.u8(0x52)>27||m.u8(0x53)||m.u8(0x54)||m.u8(0x55)||
       (m.u16(0x56)&~0x404U)||m.i16(0x48)||m.i16(0x4a)||m.i16(0x4c))return false;
    const auto mask=m.u16(0x40);
    const auto timed=m.u32(0x38);
    // Existing basic, automatic and incapacitation status owners, or Slow/Stop.
    if(m.u8(0x3e)==1)return mask&&!(mask&~0x1e0fU)&&!timed;
    return !m.u8(0x3e)&&!mask&&timed&&!(timed&~0x24U);
}
bool battlePlainHPMagicFamily(ConstBattleImageView m){
    return (m.u8(0x10)==1||m.u8(0x10)==2)&&m.u16(0x22)==1&&(m.u16(0x24)==1||m.u16(0x24)==2)&&
        (m.i16(0x28)==1||m.i16(0x28)==2)&&!(m.u16(0x42)&~0x7bdU)&&
        !m.u32(0x38)&&!m.u8(0x3e)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x4c)&&
        !m.i16(0x48)&&!m.i16(0x4a)&&!(m.u16(0x56)&~0x404U)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleGroupHPMagicFamily(ConstBattleImageView m){
    return (m.u8(0x10)==1||m.u8(0x10)==2)&&m.u16(0x22)==1&&(m.u16(0x24)==1||m.u16(0x24)==2)&&
        (m.i16(0x28)==1||m.i16(0x28)==2)&&!(m.u16(0x42)&~0x7bdU)&&
        !m.u32(0x38)&&!m.u8(0x3e)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x4c)&&
        !m.i16(0x48)&&!m.i16(0x4a)&&(m.u16(0x56)&1U)&&!(m.u16(0x56)&~0x405U)&&
        m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleSharedHPMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);return (cat==1||cat==2||cat==17)&&m.u16(0x22)==1&&(m.u16(0x24)==1||m.u16(0x24)==2)&&
        (m.i16(0x28)==1||m.i16(0x28)==2)&&!(m.u16(0x42)&~0x7bdU)&&!m.u32(0x38)&&!m.u8(0x3e)&&
        !m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x4c)&&m.i16(0x48)>=0&&m.i16(0x4a)>=0&&
        (m.i16(0x48)>0||m.i16(0x4a)>0)&&!(m.u16(0x56)&~0x60fU)&&
        m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleBlueHPMagicFamily(ConstBattleImageView m){
    const bool shared=m.i16(0x48)>0||m.i16(0x4a)>0;
    return m.u8(0x10)==16&&m.u16(0x22)==1&&m.u16(0x24)==1&&
        (m.i16(0x28)==1||m.i16(0x28)==2)&&!(m.u16(0x42)&~0x7bdU)&&!(m.u32(0x38)&~8U)&&
        !m.u8(0x3e)&&!m.u16(0x40)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x4c)&&
        m.i16(0x46)>=0&&m.i16(0x48)>=0&&m.i16(0x4a)>=0&&!(m.u16(0x56)&~(shared?0x60fU:0x40dU))&&
        m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleSupportFAbilityFamily(ConstBattleImageView m){
    const auto timed=m.u32(0x38);const bool heal=m.u16(0x22)==1&&m.u16(0x24)==2&&m.i16(0x28)==2&&!timed&&!m.u8(0x3e)&&!m.u16(0x40)&&!m.i16(0x34);
    const bool noHP=!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)>=0&&m.i16(0x28)<=2;
    const bool factors=noHP&&timed&&!(timed&~0x542U)&&!m.u8(0x3e)&&!m.u16(0x40)&&!m.i16(0x34);
    const bool cure=noHP&&!timed&&m.u8(0x3e)==2&&m.u16(0x40)&&!(m.u16(0x40)&~0x5f7fU)&&!m.i16(0x34);
    const bool dispel=noHP&&!timed&&!m.u8(0x3e)&&!m.u16(0x40)&&m.i16(0x34)==4;
    return m.u8(0x10)==16&&(heal||factors||cure||dispel)&&!(m.u16(0x42)&~0x7bdU)&&!m.i16(0x36)&&!m.i16(0x4c)&&
        m.i16(0x46)>=0&&m.i16(0x48)>=0&&m.i16(0x4a)>=0&&!(m.u16(0x56)&~0x40dU)&&
        m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleFullCureMagicFamily(ConstBattleImageView m){
    return m.u8(0x10)==16&&m.u16(0x22)==1&&m.u16(0x24)==2&&m.u16(0x26)==2&&m.i16(0x28)==3&&
        m.i16(0x2a)==100&&!m.i16(0x2c)&&m.i16(0x34)==1&&!m.i16(0x36)&&!m.u32(0x38)&&
        m.u8(0x3e)==2&&m.u16(0x40)==0x5f7f&&!(m.u16(0x42)&~0x7bdU)&&!m.i16(0x4c)&&
        m.i16(0x46)>=0&&m.i16(0x48)>=0&&m.i16(0x4a)>=0&&!(m.u16(0x56)&~0x40dU)&&
        m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleMegaRaiseMagicFamily(ConstBattleImageView m){
    return m.u8(0x10)==16&&m.u16(0x22)==1&&m.u16(0x24)==2&&m.u16(0x26)==2&&m.i16(0x28)==3&&m.i16(0x2a)==50&&
        !m.i16(0x2c)&&!m.i16(0x34)&&m.i16(0x36)==202&&!m.u32(0x38)&&!m.u8(0x3e)&&!m.u16(0x40)&&m.u16(0x42)==0x134&&
        !m.i16(0x46)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&!m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55)&&!m.u16(0x56);
}
bool battleScriptedPhysicalFamily(ConstBattleImageView m){
    const int script=m.i16(0x36);return m.u8(0x10)==16&&script>=157&&script<=159&&m.u8(0x44)==(script==159?0x88:0x84)&&
        !m.u16(0x22)&&!m.u16(0x24)&&!m.u16(0x26)&&!m.u16(0x28)&&!m.u16(0x2a)&&!m.u16(0x2c)&&!m.i16(0x34)&&!m.u32(0x38)&&!m.u8(0x3e)&&!m.u16(0x40)&&!m.u16(0x42)&&
        !m.i16(0x46)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&!m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55)&&!m.u16(0x56);
}
bool battleBoostJumpMagicFamily(ConstBattleImageView m){
    return m.u8(0x10)==16&&m.i16(0x36)==162&&m.u8(0x44)==0x84&&!m.u16(0x22)&&!m.u16(0x24)&&!m.u16(0x26)&&m.i16(0x28)==1&&!m.i16(0x2a)&&!m.i16(0x2c)&&
        !m.i16(0x34)&&!m.u32(0x38)&&!m.u8(0x3d)&&!m.u8(0x3e)&&!m.u16(0x40)&&!m.u16(0x42)&&!m.i16(0x46)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55)&&!m.u16(0x56);
}
bool battlePiercingBlastFamily(ConstBattleImageView m){return battleScriptedStrikeFamily(m)&&m.i16(0x36)==161;}
bool battleScriptedStrikeFamily(ConstBattleImageView m){
    const int id=m.i16(0x36);return m.u8(0x10)==16&&(id==161||id==164)&&m.u8(0x44)==0x84&&
        m.u16(0x22)==(id==161?1:0)&&m.u16(0x24)==(id==161?1:0)&&!m.u16(0x26)&&m.i16(0x28)==1&&m.i16(0x2a)==(id==161?43:0)&&!m.i16(0x2c)&&
        !m.i16(0x34)&&!m.u32(0x38)&&!m.u8(0x3d)&&!m.u8(0x3e)&&!m.u16(0x40)&&!m.u16(0x42)&&!m.i16(0x46)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !m.u8(0x52)&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55)&&!m.u16(0x56);
}
bool battleStatusMagicFamily(ConstBattleImageView m){
    return (m.u8(0x10)==1||m.u8(0x10)==2)&&!m.u16(0x22)&&!m.u16(0x24)&&
        (m.i16(0x28)==1||m.i16(0x28)==2)&&!(m.u16(0x42)&~0x7bdU)&&
        m.u32(0x38)&&!(m.u32(0x38)&~0x506U)&&!m.u8(0x3e)&&!m.u16(0x40)&&
        !m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x4c)&&!m.i16(0x48)&&!m.i16(0x4a)&&
        !(m.u16(0x56)&~0x404U)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleRegenMagicFamily(ConstBattleImageView m){
    return (m.u8(0x10)==1||m.u8(0x10)==2)&&!m.u16(0x22)&&!m.u16(0x24)&&
        (m.i16(0x28)==1||m.i16(0x28)==2)&&!(m.u16(0x42)&~0x7bdU)&&m.u32(0x38)==0x10&&
        !m.u8(0x3e)&&!m.u16(0x40)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x4c)&&!m.i16(0x48)&&!m.i16(0x4a)&&
        !(m.u16(0x56)&~0x405U)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleControlMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);const bool hp=(!m.u16(0x22)&&!m.u16(0x24))||(m.u16(0x22)==1&&m.u16(0x24)==1);
    return (cat==1||cat==2||cat==17)&&hp&&(m.i16(0x28)==1||m.i16(0x28)==2)&&!(m.u16(0x42)&~0x7bdU)&&
        m.u32(0x38)&&!(m.u32(0x38)&~0x20028U)&&!m.u8(0x3e)&&!m.u16(0x40)&&!m.i16(0x34)&&!m.i16(0x36)&&
        !m.i16(0x4c)&&!m.i16(0x48)&&!m.i16(0x4a)&&!(m.u16(0x56)&~0x40dU)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleAilmentMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);const int mode=m.u8(0x3e),mask=m.i16(0x40);
    const bool status=mode==1?(mask>0&&!(unsigned(mask)&~battleBasicAppliedAilments)):(mode==2&&mask>0&&(mask&0xf)&&!(mask&0x80));
    const bool curse=mode==1&&mask==0x4000;
    const bool category=cat==1||cat==2||cat==17||(cat==7&&curse);
    return category&&!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)>=0&&m.i16(0x28)<=2&&status&&
        !(m.u16(0x42)&~0x7bdU)&&(!m.u32(0x38)||(curse&&m.u32(0x38)==0x20))&&
        !m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !(m.u16(0x56)&~0x40dU)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleIncapacitationMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);const int mode=m.u8(0x3e),mask=m.i16(0x40);
    const bool status=mask>0&&(mask&0x1800)&&((mode==1&&!(unsigned(mask)&~0x180fU))||(mode==2&&!(mask&0x80)));
    return (cat==1||cat==2||cat==17)&&!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)>=0&&m.i16(0x28)<=2&&status&&
        !(m.u16(0x42)&~0x7bdU)&&!m.u32(0x38)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !(m.u16(0x56)&~0x40dU)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleShapeMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);const unsigned mask=m.u16(0x40);
    return (cat==1||cat==2)&&!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)>=0&&m.i16(0x28)<=2&&
        m.u8(0x3e)==1&&(mask&0x70U)&&!(mask&~0x70U)&&!(m.u16(0x42)&~0x7bdU)&&
        !m.u32(0x38)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !(m.u16(0x56)&~0x40dU)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleAutoMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);const unsigned mask=m.u16(0x40);
    return (cat==1||cat==2||cat==17)&&!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)>=0&&m.i16(0x28)<=2&&
        m.u8(0x3e)==1&&(mask&0x600U)&&!(mask&~0x600U)&&!(m.u16(0x42)&~0x7bdU)&&
        !m.u32(0x38)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !(m.u16(0x56)&~0x40dU)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battlePetrificationMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);const unsigned mask=m.u16(0x40);
    return (cat==1||cat==2||cat==17)&&!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)>=0&&m.i16(0x28)<=2&&
        m.u8(0x3e)==1&&(mask&0x100U)&&!(mask&~0x100U)&&!(m.u16(0x42)&~0x7bdU)&&
        !m.u32(0x38)&&!m.i16(0x34)&&!m.i16(0x36)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !(m.u16(0x56)&~0x40dU)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleUtilityMagicFamily(ConstBattleImageView m){
    const auto cat=m.u8(0x10);const auto timed=m.u32(0x38);const bool buff=!m.i16(0x34)&&!m.u8(0x3e)&&!m.u16(0x40)&&timed&&!(timed&~0x3000U);
    const bool dispel=m.i16(0x34)==4&&!timed&&m.u8(0x3e)==2&&!(m.u16(0x40)&~0x200U);
    return (cat==1||cat==2||cat==17)&&!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)>=0&&m.i16(0x28)<=2&&
        (buff||dispel)&&!(m.u16(0x42)&~0x7bdU)&&!m.i16(0x36)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !(m.u16(0x56)&~0x40dU)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleFormulaMagicFamily(ConstBattleImageView m){
    const int f=m.i16(0x28),mode=m.u16(0x24);return (m.u8(0x10)==2||m.u8(0x10)==16)&&m.u16(0x22)==1&&
        ((mode==1||mode==2)&&((f>=3&&f<=5)||f==7)||mode==3&&f==7)&&!(m.u16(0x42)&~0x7bdU)&&
        !m.i16(0x34)&&!m.i16(0x36)&&!m.u32(0x38)&&!m.u8(0x3e)&&!m.u16(0x40)&&
        m.i16(0x46)>=0&&m.i16(0x48)>=0&&m.i16(0x4a)>=0&&!m.i16(0x4c)&&!(m.u16(0x56)&~0x40dU)&&
        m.u8(0x52)<=27&&!m.u8(0x53)&&!m.u8(0x54)&&!m.u8(0x55);
}
void calcBattleFormulaHPDamage(BattleState& b,BattlePersistentState& g,unsigned caster,unsigned target){
    const auto source=b.actor(caster);const auto m=magic(g,source);if(!battleFormulaMagicFamily(m))throw Unsupported("HP-based magic requires its native formula owner");
    auto t=b.actor(target);int delta=calcBattleMagicDamage(b,g,caster,target);const auto mode=m.u16(0x24);
    if(mode==3){const int desired=std::max(1,delta<0?word(-std::int64_t(delta)):delta);
        if(desired<t.i32(0x30)){delta=word(std::int64_t(desired)-t.i32(0x30));t.put8(0x632,1);t.put32(0x634,desired);}else delta=0;
        flag(t,0xbc,0x20000019U);
    }else{if(mode==2&&!(t.u32(0x84)&0x80U))delta=word(-std::int64_t(delta));flag(t,0xbc,0x19U);}
    t.put32(0xc8,clampBattleHPDelta(b,word(std::int64_t(t.i32(0xc8))+delta)));if(!source.u8(0x630))flag(t,0xbc,0x20000000U);
}
bool battleDrainMagicFamily(ConstBattleImageView m){
    return m.u8(0x10)==2&&(m.u16(0x22)==1||m.u16(0x22)==2)&&m.u16(0x24)==1&&
        (m.i16(0x28)==1||m.i16(0x28)==2)&&(m.u16(0x42)&2U)&&!(m.u16(0x42)&~0x7bfU)&&
        !m.u32(0x38)&&!m.u8(0x3e)&&!m.u16(0x40)&&!m.i16(0x34)&&!m.i16(0x36)&&
        !m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&!(m.u16(0x56)&~0x40dU)&&
        m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
void calcBattleTransferMagicDamage(BattleState& b,BattlePersistentState& g,unsigned caster,unsigned target){
    const auto source=b.actor(caster),original=b.actor(target);const auto m=magic(g,source);
    if(!battleDrainMagicFamily(m))throw Unsupported("Magic transfer requires its native HP/MP drain owner");
    const bool mp=m.u16(0x22)==2;const unsigned pending=mp?0xd0:0xc8;
    const unsigned damaged=(original.u32(0x84)&0x80U)?caster:target,recovered=damaged==target?caster:target;
    auto loss=b.actor(damaged),gain=b.actor(recovered);int delta=calcBattleMagicDamage(b,g,caster,target);
    if(delta<0)delta=std::max(delta,word(-std::int64_t(std::max(0,word(std::int64_t(loss.i32(mp?0xd4:0xcc))+loss.i32(mp?0x38:0x30))))));
    const auto add=[&](BattleImageView a,int d){a.put32(pending,word(std::int64_t(a.i32(pending))+d));a.put32(0xc8,mp?std::clamp(a.i32(0xc8),-999,999):clampBattleHPDelta(b,a.i32(0xc8)));flag(a,0xbc,mp?0x29U:0x19U);};
    add(loss,delta);add(gain,word(-std::int64_t(delta)));
    if(!source.u8(0x630)){flag(loss,0xbc,0x20000000U);flag(gain,0xbc,0x20000000U);}
}
bool battleRevivalMagicFamily(ConstBattleImageView m){
    return m.u8(0x10)==1&&!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)==2&&m.u8(0x3e)==2&&m.u16(0x40)==0x80&&
        !(m.u16(0x42)&~0x7bdU)&&!m.u32(0x38)&&(m.i16(0x34)==0||m.i16(0x34)==1)&&!m.i16(0x36)&&
        !m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&!(m.u16(0x56)&~0x405U)&&
        m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleConsumableMagicFamily(ConstBattleImageView m){
    const bool fixed=(m.u16(0x22)==1||m.u16(0x22)==2)&&m.u16(0x24)==2&&m.i16(0x28)==6&&!m.i16(0x34)&&!m.u8(0x3e)&&!m.u16(0x40);
    const bool full=!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)==1&&m.i16(0x34)==3&&!m.u8(0x3e)&&!m.u16(0x40);
    const bool revive=!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)==1&&!m.i16(0x34)&&m.u8(0x3e)==2&&m.u16(0x40)==0x80;
    const unsigned mask=m.u16(0x40);
    const bool cure=!m.u16(0x22)&&!m.u16(0x24)&&m.i16(0x28)==1&&!m.i16(0x34)&&m.u8(0x3e)==2&&!(mask&0x80U)&&(mask&0x597fU);
    return !m.u8(0x10)&&(fixed||full||revive||cure)&&!(m.u16(0x42)&~0x134U)&&!m.u32(0x38)&&!m.i16(0x36)&&!m.i16(0x48)&&!m.i16(0x4a)&&!m.i16(0x4c)&&
        !(m.u16(0x56)&~0x404U)&&m.u8(0x52)<=27&&m.u8(0x53)<=27&&m.u8(0x54)<=2;
}
bool battleConsumableLegacyOwned(const BattleState& b,const BattlePersistentState& g){
    // ChrActionExec stamps the exact failing actor before calling its owner.
    const auto slot=battleActorSlot(b.view().u64(0x6d70));if(!slot||*slot<0||*slot>=13)return false;
    const auto a=b.actor(unsigned(*slot));const int d=a.i32(0x608);if(d<0||d>=25||a.i32(0x468)!=2)return false;
    const unsigned off=0x508+32*unsigned(d);if(a.i32(off)!=2||a.i32(off+8)>1)return false;
    const auto it=g.items.find(a.i32(0x46c));if(it==g.items.end())return false;const auto item=it->second.view();const auto m=g.magic.find(item.u16(0x1c));
    return !item.u8(0x10)&&(item.u16(0x20)&4U)&&m!=g.magic.end()&&battleConsumableMagicFamily(m->second.view());
}
bool calcBattleControlMagicStatus(BattleState& b,unsigned target,unsigned kind,int duration,unsigned count){
    if(target>=13||(kind!=3&&kind!=5&&kind!=17))throw Unsupported("Timed control queue requires its native status owner");
    auto a=b.actor(target);if(a.u32(0x98)&(1U<<kind))return false;
    a.put32(0xe8,a.u32(0xe8)|(1U<<kind));a.put32(0xec+4*kind,kind!=17&&count>=2?duration/2:duration);return true;
}
bool calcBattleRegenMagicStatus(BattleState& b,unsigned target,int duration,unsigned liveTargets){
    if(target>=13)throw Unsupported("Regen queue requires its native target owner");auto t=b.actor(target);if(t.u32(0x98)&0x10U)return false;
    t.put32(0xe8,t.u32(0xe8)|0x10U);t.put32(0xfc,liveTargets>=2?duration/2:duration);return true;
}
bool calcBattleFactorMagicStatus(BattleState& b,unsigned target,unsigned kind,int duration,unsigned liveTargets){
    if(target>=13||(kind!=1&&kind!=2&&kind!=8&&kind!=10))throw Unsupported("Timed spell queue requires its native factor owner");
    auto t=b.actor(target);const auto bit=1U<<kind;if(t.u32(0x98)&bit)return false;
    t.put32(0xe8,t.u32(0xe8)|bit);t.put32(0xec+4*kind,liveTargets>=2?duration/2:duration);return true;
}
namespace {
// Scripted Self-Destruct uses SetActionMagicAttack for the HP payload.
// Special 10 is handled by ChrActionMagicUse only on the unscripted path.
bool selfDestructPayload(ConstBattleImageView m){
    return m.i16(0x34)==10&&m.u16(0x22)==1&&m.u16(0x24)==4&&
        m.i16(0x28)==5&&!(m.u16(0x42)&~0x1b4U)&&!m.u32(0x38)&&!m.u8(0x3e);
}
// ATK_CAST can carry HP damage, recovery or a set-HP payload, and status
// records with the original full-recovery deltas (specials 1–3).
bool scriptPayloadRecord(ConstBattleImageView m){
    const auto kind=m.u16(0x22),mode=m.u16(0x24),special=m.u16(0x34);
    return selfDestructPayload(m)||(m.u8(0x3e)<=2&&
        ((kind==0&&special<=3)||(kind==1&&mode>=1&&mode<=3&&!special&&!(m.u16(0x42)&2U))));
}
// SetMagicDamage for those records (FFOracle ffd/battle/magic.py set_magic_damage; original
// ARM images in tests/fixtures/script_payload_arm.txt).
// CalcMagicHpDamage in full: damage, healing (undead reversed), set-HP and the drain variants.
void generalMagicHP(BattleState& b,BattlePersistentState& g,unsigned k,unsigned n){
    auto a=b.actor(k),t=b.actor(n);const auto m=magic(g,a);int value=calcBattleMagicDamage(b,g,k,n);
    std::optional<unsigned> first,second=n,drainer;const bool drain=m.u16(0x42)&2U;
    if(drain){drainer=k;if(t.u32(0x84)&0x80U){drainer=n;second=k;}
        if(value<0){const auto x=b.actor(*second);value=std::max(value,-std::max(0,word(std::int64_t(x.i32(0xcc))+x.i32(0x30))));}}
    first=second;const unsigned mode=m.u16(0x24);bool skipFirst=false,single=false;unsigned bits=0;
    if(mode==1){bits=0x19;second=drainer;}
    else if(mode==2){bits=0x19;first=drainer;if(!drainer)skipFirst=single=true;}
    else if(mode==3){bits=0x20000019U;auto x=b.actor(*second);const int want=std::max(value<0?word(-std::int64_t(value)):value,1);
        value=word(std::int64_t(want)-x.i32(0x30));if(want<x.i32(0x30)){x.put8(0x632,1);x.put32(0x634,std::uint32_t(want));}else value=0;
        second=drainer;}
    else if(mode==4){second=drainer?drainer:std::optional<unsigned>(k);flag(a,0xbc,0x801);flag(t,0xbc,0x19);}
    else second=drainer;
    if(!skipFirst){auto x=b.actor(*first);x.put32(0xc8,clampBattleHPDelta(b,word(std::int64_t(x.i32(0xc8))+value)));flag(x,0xbc,bits);
        if(!second){if(!a.u8(0x630))flag(x,0xbc,0x20000000U);return;}}
    auto y=b.actor(*second);
    const bool subtract=(drain&&!skipFirst)||(!(y.u32(0x84)&0x80U)&&mode!=4);
    y.put32(0xc8,word(std::int64_t(y.i32(0xc8))+(subtract?-std::int64_t(value):std::int64_t(value))));flag(y,0xbc,bits);
    y.put32(0xc8,clampBattleHPDelta(b,y.i32(0xc8)));
    if(a.u8(0x630))return;
    if(!single)flag(b.actor(*first),0xbc,0x20000000U);
    flag(y,0xbc,0x20000000U);
}
// CalcMagicMpDamage. The original clamps the pending HP delta (+0xc8), not the MP one.
void generalMagicMP(BattleState& b,BattlePersistentState& g,unsigned k,unsigned n){
    auto a=b.actor(k),t=b.actor(n);const auto m=magic(g,a);int value=calcBattleMagicDamage(b,g,k,n);
    const auto clamp=[](BattleImageView x){x.put32(0xc8,std::uint32_t(std::clamp(x.i32(0xc8),-999,999)));};
    unsigned victim=n;std::optional<unsigned> first,other;const bool drain=m.u16(0x42)&2U;
    if(drain){first=k;if(t.u32(0x84)&0x80U){first=n;victim=k;}
        if(value<0){const auto x=b.actor(victim);value=std::max(value,-std::max(0,word(std::int64_t(x.i32(0xd4))+x.i32(0x38))));}}
    other=first;const unsigned mode=m.u16(0x24);bool direct=false,single=false;unsigned bits=0;
    if(mode==1){bits=0x29;first=victim;}
    else if(mode==2){bits=0x29;other=victim;if(!first)direct=single=true;}
    else if(mode==3){const auto x=b.actor(victim);const int want=std::max(value<0?word(-std::int64_t(value)):value,1);
        value=x.i32(0x38)<=want?0:word(std::int64_t(want)-x.i32(0x38));bits=0x20000029U;first=victim;}
    else if(mode==4){other=first?first:std::optional<unsigned>(k);flag(a,0xbc,1);flag(t,0xbc,0x29);first=victim;}
    else first=victim;
    if(!direct){auto x=b.actor(*first);x.put32(0xd0,word(std::int64_t(x.i32(0xd0))+value));flag(x,0xbc,bits);clamp(x);
        if(!other){if(!a.u8(0x630))flag(x,0xbc,0x20000000U);return;}
        victim=*other;}
    auto y=b.actor(victim);
    const bool add=(drain&&!direct)?mode==4:((y.u8(0x84)&0x80U)||mode==4);
    y.put32(0xd0,word(std::int64_t(y.i32(0xd0))+(add?std::int64_t(value):-std::int64_t(value))));flag(y,0xbc,bits);clamp(y);
    if(a.u8(0x630))return;
    if(!single)flag(b.actor(*first),0xbc,0x20000000U);
    flag(y,0xbc,0x20000000U);
}
// SetMagicDamage for records no family owns (FFOracle ffd/battle/magic.py set_magic_damage).
void generalMagicDamage(BattleState& b,BattlePersistentState& g,unsigned k,unsigned n){
    auto v=b.view();auto a=b.actor(k),t=b.actor(n);const auto m=magic(g,a);const auto flags=m.u16(0x42);
    const auto special=m.u16(0x34);
    if((special&&!(special<=3&&!m.u16(0x22))&&!selfDestructPayload(m))||m.u16(0x22)>2||m.u8(0x3e)>2)
        throw Unsupported("Spell damage family requires its native owner");
    if(flags&0x40U)flag(v,0x7df0,0x10000U);
    if(a.i32(0x468)==1&&(flags&0x200U)&&(t.u32(0xc0)&0x100000U))throw Unsupported("Spell Runic chant interruption requires its native refund owner");
    flag(t,0x1a4,m.u8(0x10)==3?6:2);if(a.i32(0x14)==0)flag(t,0x1a4,0x80);else if(a.i32(0x14)==1)flag(t,0x1a4,0x100);
    if(m.u16(0x56)&0x400U)flag(t,0xbc,0x200);
    t.put32(0x1a8,m.u8(0x3d));
    if(special==1||special==3){t.put32(0xc8,9999);flag(t,0xbc,0x19);}
    if(special==2||special==3){t.put32(0xd0,999);flag(t,0xbc,0x29);}
    if(m.u16(0x22)==1)generalMagicHP(b,g,k,n);
    else if(m.u16(0x22)==2)generalMagicMP(b,g,k,n);
    if(m.u8(0x3e)==1){
        unsigned mask=unsigned(std::int32_t(m.i16(0x40)));if(t.i32(0x14)==1)mask&=~0x2000U;mask&=~t.u32(0x94);
        if(!(t.u32(0xb8)&0x10000U)&&mask){flag(t,0xe0,mask);flag(t,0xbc,0x81);}else flag(t,0xbc,2);
    }else if(m.u8(0x3e)==2){flag(t,0xd8,unsigned(std::int32_t(m.i16(0x40))));flag(t,0xbc,0x41);}
    if(!m.u32(0x38))return;
    unsigned count=1;
    if(!(flags&0x100U)){count=0;for(unsigned j=0;j<v.u32(0x7f08);++j){const auto candidate=b.actor(slotOf(v.u64(0x7f10+8*j)));if(!(candidate.u32(0xb4)&0xc0U)&&!(candidate.u32(0xb8)&0xc00U))++count;}}
    const int time=m.i16(0x32),half=count>=2?time/2:time;
    for(unsigned kind=0;kind<18;++kind){
        const auto bit=1U<<kind;if(!(m.u32(0x38)&bit))continue;
        bool queued=!(t.u32(0x98)&bit);int value=half;
        if(queued&&kind==17)value=time; // Doom keeps its full count.
        else if(queued&&kind==16){queued=g.random.rand(100)<=time;if(queued)flag(t,0xbc,0x40000000U);}
        else if(queued&&kind==0)queued=t.i32(0x14)!=1&&!(t.u32(0x94)&0x2000U);
        if(queued){flag(t,0xe8,bit);t.put32(0xec+4*kind,std::uint32_t(value));t.put32(0xbc,(t.u32(0xbc)&~2U)|0x101U);}
        else if(!(t.u32(0xbc)&1U))flag(t,0xbc,2);
    }
}
void resolveScriptMagicAttack(BattleState& b,BattlePersistentState& g,unsigned k,int id,int power,bool payloadRecord=false){
    auto a=b.actor(k);a.put32(0x46c,std::uint32_t(id));a.put32(0xa8,std::uint32_t(power));resolveBattleAttackTargets(b);stamp(b,k);auto v=b.view();
    for(unsigned i=0;i<v.u32(0x7f08);++i){const auto n=slotOf(v.u64(0x7f10+8*i));auto t=b.actor(n);if(battleMagicHit(b,g,k,n,false)){flag(t,0xbc,1);if(payloadRecord)generalMagicDamage(b,g,k,n);else targetDamage(b,g,k,n);}else flag(t,0xbc,2);}
    a.put32(0xa8,100);
}
}
void applyBattleScriptMagicAttack(BattleState& b,BattlePersistentState& g,unsigned k,int id,int power,bool ownedFamilies){
    // SetActionMagicAttack resolves the payload through the same hit and damage owners as a
    // direct cast (FFOracle battle_scripts.md, ATK_CAST). Admit the families those owners hold.
    const auto m=g.magic.at(id).view();bool owned=scriptedMagicHP(m),payloadRecord=false;
    if(!owned&&ownedFamilies){auto a=b.actor(k);const auto prior=a.u32(0x46c);a.put32(0x46c,std::uint32_t(id));owned=ownedContext(a,m);a.put32(0x46c,prior);}
    if(!owned&&ownedFamilies)owned=payloadRecord=scriptPayloadRecord(m);
    if(!owned)throw Unsupported("Script ATTACK magic requires its native damage payload owner");
    resolveScriptMagicAttack(b,g,k,id,power,payloadRecord);
}
namespace {
// CalcNormalMagicAttackDmg (FFOracle ffd/battle/magic.py; original ARM images in
// tests/fixtures/script_magic_arm.txt): a stat-scaled hit of fixed base power with the
// element / race masks the ATTACK operands left in +0xac / +0xb0.
int normalMagicAttackDamage(BattleState& b,BattlePersistentState& g,unsigned k,unsigned n,bool useInt,int base){
    auto a=b.actor(k);const auto t=b.actor(n);
    if(a.u8(0x631))return word(std::int64_t(t.i32(0x30))-1);
    if(a.u8(0x154))return a.i32(0x158);
    const int stat=battleCharacterParam(b,a,4,useInt?3:4);
    const int mult=a.i32(0x14)==0?word(std::int64_t(mul(word(std::int64_t(battleCharacterParam(b,a,0,0))+mul(stat,2)),64)/9)+64):mul(std::max(stat,1),16);
    const auto raceMask=a.u32(0xb0);const int e=calcBattleElementPoint(b,n,a.u32(0xac),true);
    int d=mul(base,64);
    if(!(a.u32(0xc0)&0x2000000U))d=word(std::int64_t(g.random.rand(std::max(128,d/20)))+d);
    d=mul(d,e<0?-e:e)/16;
    d=mul(d,((t.u32(0x84)&raceMask)?24:16)>>((t.u32(0x88)&raceMask)?1:0))/16;
    int v=asr(mul(d,mult),6);
    if(a.i32(0x14)!=t.i32(0x14)&&!(a.u32(0xb8)&0x4000U)){
        const int md=(t.u32(0xb4)&0x20U)?0:t.i32(0x60);v=mul(255-std::min(255,md),v)/255;
        if(e>=0||t.i32(0x14c)>100)v=mul(v,t.i32(0x14c))/32;
        if(t.i32(0x14)==0)v=mul(std::max(0,word(512LL-battleCharacterParam(b,t,4,3)-battleCharacterParam(b,t,4,4))),v)/512;
    }
    v=calcBattleRevisionDamage(b,g,k,v,false);
    const int result=mul(v>63?asr(v,6):0,t.i32(0x150))/100;return e<0?result:word(-std::int64_t(result));
}
// SetNormalMagicAttack: only pending HP (+0xc8) and result bits change.
void normalMagicAttack(BattleState& b,BattlePersistentState& g,unsigned k,unsigned n,bool useInt,bool heal,int base){
    auto a=b.actor(k),t=b.actor(n);
    if(((a.u32(0xc0)&0x2000U)&&t.i32(0xa4))||((a.u32(0xc0)&0x4000U)&&(t.u32(0xb4)&0x2000U))||(t.u8(0xb9)&0xcU)){flag(t,0xbc,2);return;}
    flag(t,0x1a4,2);if(a.i32(0x14)==0)flag(t,0x1a4,0x82);else if(a.i32(0x14)==1)flag(t,0x1a4,0x102);
    const int value=normalMagicAttackDamage(b,g,k,n,useInt,base);int change=value;
    if(heal||(a.u32(0xc0)&0x40U))change=(t.u8(0x84)&0x80U)?value:word(-std::int64_t(value));
    unsigned victim=n;std::optional<unsigned> drainer;
    if(a.u32(0xac)&0x100U){ // Drain: roles swap against undead.
        if(t.u32(0x84)&0x80U){victim=k;drainer=n;}else drainer=k;
        auto x=b.actor(*drainer);flag(x,0xbc,change>=1?0x19:0x11);x.put32(0xc8,clampBattleHPDelta(b,word(std::int64_t(x.i32(0xc8))-change)));
    }
    auto y=b.actor(victim);flag(y,0xbc,change<0?0x19:0x11);y.put32(0xc8,clampBattleHPDelta(b,word(std::int64_t(y.i32(0xc8))+change)));
    if(a.u8(0x630))return;
    flag(y,0xbc,0x20000000U);if(drainer)flag(b.actor(*drainer),0xbc,0x20000000U);
}
}
void applyBattleTargetNormalMagicAttack(BattleState& b,BattlePersistentState& g,unsigned k,bool useInt,bool heal,int base){
    resolveBattleAttackTargets(b);stamp(b,k);auto v=b.view();
    for(unsigned i=0;i<v.u32(0x7e9c);++i)normalMagicAttack(b,g,k,slotOf(v.u64(0x7ea0+8*i)),useInt,heal,base);
}
void applyBattleScriptRaiseAttack(BattleState& b,BattlePersistentState& g,unsigned k,int id,int power){
    if(id!=9||!battleRevivalMagicFamily(g.magic.at(id).view()))throw Unsupported("Script ATTACK magic requires its admitted Raise owner");
    resolveScriptMagicAttack(b,g,k,id,power);
}
void applyBattleScriptThunderAttack(BattleState& b,BattlePersistentState& g,unsigned k,int id,int power){
    if(id!=27||(!battlePlainHPMagicFamily(g.magic.at(id).view())&&!battleGroupHPMagicFamily(g.magic.at(id).view())))throw Unsupported("Thunder Slash requires its admitted Thundara owner");
    resolveScriptMagicAttack(b,g,k,id,power);
}
void applyBattleScriptPiercingAttack(BattleState& b,BattlePersistentState& g,unsigned k,int id,int power){
    if(id!=161||!battlePiercingBlastFamily(g.magic.at(id).view()))throw Unsupported("Piercing Blast requires its exact direct attack owner");
    resolveScriptMagicAttack(b,g,k,id,power);
}
void calcBattlePlainMagicHPDamage(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target){
    const auto a=b.actor(attacker);const auto m=magic(g,a);if(!scriptedMagicHP(m)&&!battlePlainHPMagicFamily(m)&&!battleGroupHPMagicFamily(m)&&!battleSharedHPMagicFamily(m)&&!battleBlueHPMagicFamily(m)&&!battlePiercingBlastFamily(m)&&!directTechniqueHP(m)&&!(supportContext(m)&&m.u16(0x22)==1)&&!(battleControlMagicFamily(m)&&m.u16(0x22)==1))throw Unsupported("Plain magic HP requires its native White/Black family owner");
    const int delta=calcBattleMagicDamage(b,g,attacker,target);auto t=b.actor(target);
    const auto signedDelta=m.u16(0x24)==2&&!(t.u32(0x84)&0x80U)?-std::int64_t(delta):std::int64_t(delta);
    const int pending=word(std::int64_t(t.i32(0xc8))+signedDelta);
    // Native MATH_ABS keeps INT_MIN; preserve this newly verified Full Cure
    // case without changing the retained clamp contracts of earlier families.
    t.put32(0xc8,battleFullCureMagicFamily(m)&&pending==INT32_MIN?pending:clampBattleHPDelta(b,pending));flag(t,0xbc,0x19);
    if(!a.u8(0x630))flag(t,0xbc,0x20000000);
}
void calcBattlePhysicalMagicHPDamage(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target){
    const auto a=b.actor(attacker);const auto m=magic(g,a);
    if(!battlePhysicalMagicFamily(m)&&!battleWeaponStatusMagicFamily(m))throw Unsupported("Physical magic HP requires its plain native family owner");
    const int damage=calcBattleMagicDamage(b,g,attacker,target);auto t=b.actor(target);
    t.put32(0xc8,clampBattleHPDelta(b,word(std::int64_t(t.i32(0xc8))+damage)));flag(t,0xbc,0x19);
    if(!a.u8(0x630))flag(t,0xbc,0x20000000);
}
void execBattleSpellAction(BattleState& b,BattlePersistentState& g,unsigned partySlots,unsigned k,const BattleActionServices& s,const BattleSpellServices& p){
    auto v=b.view(),a=b.actor(k);const unsigned r=record(a);const int action=a.i32(r),step=a.i32(r+8);const int mid=a.i32(0x46c);
    const bool rawItem=action==2&&(step==0||step==1)&&a.i32(0x468)==2;
    // Command-triggered Fusion preserves the original command's source mode.
    const bool spellSource=a.i32(0x468)==1||(a.i32(0x468)==0&&(a.u32(0xc0)&0x8000000U));
    const bool legacy=p.retainConsumableBoundary||p.retainHPFamilyBoundary;
    const BattleItemImage* item=nullptr;bool consumable=false;
    if(rawItem&&!legacy){const auto found=g.items.find(mid);if(found!=g.items.end()){item=&found->second;const auto i=item->view();const auto mapped=g.magic.find(i.u16(0x1c));
        consumable=!i.u8(0x10)&&(i.u16(0x20)&4U)&&mapped!=g.magic.end()&&battleConsumableMagicFamily(mapped->second.view());}
        if(consumable&&(!p.itemCount||!p.consumeItem))throw Unsupported("Item-borne magic requires its original inventory owner");}
    if(mid<1){resetBattleAction(b,k);return;}const auto m=consumable?g.magic.at(item->view().u16(0x1c)).view():magic(g,a);
    // The archived early spells and the fully owned physical-backed HP family
    // share this sequence. Reject every other family before payment or RNG.
    const bool directTechnique=directTechniqueHP(m);
    const bool directKO=spellSource&&directKOMagic(m)&&!p.retainHPFamilyBoundary;
    // A weapon child clears the source mode before the parent reaches its apply/return steps.
    const bool scriptedAction=action==2&&(spellSource||step==100||step==101)&&
        sharedActionMagic(m)&&(m.u16(0x36)!=186||p.destinationAnchors)&&!p.retainHPFamilyBoundary;
    const bool physicalMagic=battlePhysicalMagicFamily(m)&&
        (!sharedPhysicalMagic(m)||(a.i32(0x468)==1&&!p.retainHPFamilyBoundary));
    // ATK_CAST leaves its payload id in +0x46c (SetActionMagicAttack never restores it). The apply and
    // return steps of the parent cast read no field of the record, whichever family it belongs to.
    const bool payloadTail=action==2&&(step==100||step==101)&&!p.retainHPFamilyBoundary;
    const bool technique=techniqueContext(a,m)&&!p.retainHPFamilyBoundary;
    if((!spellSource||!restorationMagic(m)||legacy)&&!technique&&!payloadTail&&!scriptedAction&&!directKO&&mid!=1&&mid!=2&&mid!=3&&!physicalMagic&&(!directTechnique||p.retainHPFamilyBoundary)&&(!barrierMagic(m)||p.retainHPFamilyBoundary)&&(!fieldElementMagic(m)||p.retainHPFamilyBoundary)&&(!sustainedFieldMagic(m)||p.retainHPFamilyBoundary)&&(!scriptedEscapeMagic(m)||a.i32(0x468)!=1||p.retainHPFamilyBoundary)&&(!battleWeaponStatusMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battlePlainHPMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battleGroupHPMagicFamily(m)||p.retainGroupFamilyBoundary)&&(!battleStatusMagicFamily(m)||p.retainStatusFamilyBoundary)&&(!battleRegenMagicFamily(m)||p.retainRegenFamilyBoundary)&&(!battleControlMagicFamily(m)||p.retainControlFamilyBoundary)&&(!battleSharedHPMagicFamily(m)||p.retainSharedFamilyBoundary)&&(!battleAilmentMagicFamily(m)||p.retainAilmentFamilyBoundary)&&(!battleIncapacitationMagicFamily(m)||p.retainIncapacitationFamilyBoundary)&&(!battleShapeMagicFamily(m)||p.retainShapeFamilyBoundary)&&(!battleAutoMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battlePetrificationMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battleUtilityMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battleDrainMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battleFormulaMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battleBlueHPMagicFamily(m)||p.retainHPFamilyBoundary)&&(!supportContext(m)||p.retainHPFamilyBoundary)&&(!battleMegaRaiseMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battleScriptedPhysicalFamily(m)||p.retainHPFamilyBoundary)&&(!battleScriptedStrikeFamily(m)||p.retainHPFamilyBoundary)&&(!battleBoostJumpMagicFamily(m)||p.retainHPFamilyBoundary)&&(!battleRevivalMagicFamily(m)||p.retainRevivalFamilyBoundary)&&(!battleConsumableMagicFamily(m)||legacy||a.i32(0x468)!=2||(rawItem&&!consumable)))throw Unsupported("Spell "+std::to_string(mid)+" execution requires its native family owner");
    if(action==2){
        if(step==0||step==1){if(!spellSource&&!consumable)throw Unsupported("Item-borne magic requires its native consumption owner");
            if(step==0){a.put32(r+8,1);if(!a.u8(0x628)){call(s.flashPalette,"StartFlushPalette",k);v.put32(0x7df8,std::max(6,v.i32(0x7df8)));wait(b,2);return;}}else if(!a.u8(0x628))call(s.restoreStatusPalette,"SetStatusPal",k);
            call(s.setAnimation,"SetAnimeID",k,0);
            if(consumable){const auto i=item->view();a.put32(0x470,mid);a.put32(0x46c,i.u16(0x1c));if(i.u16(0x26)&0x40U)flag(v,0x7df0,2);
                call(p.message,"item name",std::string{},-3,-1);const auto c=g.commands.at(a.i32(0x418)).view();
                if(v.i32(0x6dfc)!=2||(v.u32(0x7dec)&0x400U)){a.put32(r+8,100);return;}
                if(a.u32(0xb4)&unsigned(std::int32_t(c.i16(0x18)))){a.put32(0x638,0);a.put32(r+8,100);return;}
                if(v.i32(0x81c0)<0&&a.i32(0x14)==0){const auto own=member(g,a);if(p.itemCount(mid)<1&&own.i16(0x4e)!=mid&&own.i16(0x50)!=mid){a.put32(r+8,500);return;}if(i.u16(0x20)&0x10U)p.consumeItem(mid);}
                if(a.u8(0x62c)){call(s.setAnimation,"item animation",k,8);v.put32(0x7df8,std::max(10,v.i32(0x7df8)));wait(b,2);}a.put32(r+8,a.u32(r+8)+1);return;
            }
            call(p.message,"spell name",std::string{},-2,-1);
            if(v.i32(0x81c0)<0){if(!battleMagicSealedOK(a,m)){a.put32(r+8,100);return;}
                if(a.i32(0x14)==0&&!(a.u32(0xc0)&0x8000000U)){const int ct=m.u8(0x18),cost=battleMagicCost(g,a,m);if((ct!=0&&ct!=1&&ct!=2)||a.i32(0x38)<cost){a.put32(r+8,400);return;}a.put32(0x38,a.i32(0x38)-cost);}
            }else if(a.i32(0x14)==1&&!battleMagicSealedOK(a,m)){a.put32(r+8,100);return;}
            if(a.u8(0x62c)&&a.u8(0x628)&&m.u8(0x10)>=1&&m.u8(0x10)<=16){effect(b,g,k,p,true);wait(b,8);}
            a.put32(0x13c,mul(a.i32(0x13c),m.i16(0x1e))/100);if(m.i16(0x4c)>0){a.put32(0x190,1);a.put32(0x194,m.u16(0x4c)-1);a.put32(0x198,m.u8(0x51));}a.put32(r+8,a.u32(r+8)+1);return;
        }
        if(step==2){if(battleConsumableMagicFamily(m)){if(!m.u8(0x10)&&a.u8(0x628))call(s.setAnimation,"item effect animation",k,0);if(a.i32(0x468)==2)call(s.setAnimation,"item return animation",k,0);}call(s.waitAnimation,"SetChrWaitAnim",k);if(m.i16(0x36)>0)call(s.startScript,"StartBattleScript",1U,k,4,int(m.i16(0x36)));else setBattlePlayAction(b,g,k,11,s);a.put32(r+8,100);return;}
        if(step==100){applyRequest(b);a.put32(r+8,101);return;}
        if(step==101){allWait(b,s);resetBattleAction(b,k);if(v.u32(0x7df0)&0x20000U)v.put8(0x7c6c,0);return;}
        if(step==500){a.put32(r+8,100);return;}
        if(step==400){call(s.setAnimation,"SetAnimeID",k,8);call(p.message,"MP message",std::string{},0x10d,40);wait(b,0x100);a.put32(r+8,100);}return;
    }
    if(action==11){
        if(step==0||step==1){a.put32(r+8,1);setBattleSpellTargets(b,g,partySlots,k,s,p);if(!v.u32(0x7f08)){v.put32(0x7df8,std::max(8,v.i32(0x7df8)));wait(b,2);a.put32(r+8,100);return;}hitAndDamage(b,g,partySlots,k,p.retainReflectionBoundary);if(p.activateParameters)p.activateParameters(false);copyTargets(b);setBattlePlayAction(b,g,k,12,s);a.put32(r+8,2);return;}
        if(step==2){selectBattleReflectedTargets(b);if(v.u32(0x7e9c))setBattlePlayAction(b,g,k,12,s);a.put32(r+8,100);return;}
        if(step==100){resolveBattleAttackTargets(b);stamp(b,k);if(m.i16(0x34)==6)setBattlePlayAction(b,g,k,14,s);a.put32(r+8,200);return;}
        if(step==200){applyRequest(b);a.put32(r+8,201);return;}
        if(step==201){allWait(b,s);resetBattleAction(b,k);if(v.u32(0x7df0)&0x20000U)v.put8(0x7c6c,0);}return;
    }
    if(action==12){
        const bool shake=(technique||directTechnique||battleSharedHPMagicFamily(m)||battleBlueHPMagicFamily(m)||fieldElementMagic(m))&&
            (m.u16(0x56)&0x200U);
        if(step==0){if(a.i32(0xb8)<0){resetBattleAction(b,k);return;}
            if(battleGroupHPMagicFamily(m)||((technique||directTechnique||directKO||sustainedFieldMagic(m)||battleRegenMagicFamily(m)||battleControlMagicFamily(m)||battleSharedHPMagicFamily(m)||ailmentContext(a,m)||incapacitationContext(a,m)||battleRevivalMagicFamily(m)||battleUtilityMagicFamily(m)||battleDrainMagicFamily(m)||battleFormulaMagicFamily(m)||battleBlueHPMagicFamily(m)||supportContext(m))&&(m.u16(0x56)&1U))){
                v.put32(0x64,5);v.put32(0x68,5);v.put32(0x5c,0);v.put32(0x60,0x80);v.put32(0x54,0);v.put32(0x58,0);
                v.put32(0x50,(v.u32(0x50)&0xfffffff0U)|3U);wait(b,0x10);
            }
            if(ownedContext(a,m)&&m.u8(0x53)&&m.u8(0x54)&&m.u8(0x55)){
                static constexpr std::uint32_t colors[]={
#include "battle_script_colors.inc"
                };
                v.put32(0x64,m.u8(0x55));v.put32(0x68,m.u8(0x55));v.put32(0x54,colors[m.u8(0x53)-1]);v.put32(0x58,colors[m.u8(0x53)-1]);
                v.put32(0x50,m.u8(0x54)==2?v.u32(0x50)|7U:(v.u32(0x50)&0xfffffff0U)|3U);
                v.put32(0x5c,m.u8(0x10)==3?0x68:0);v.put32(0x60,m.u8(0x10)==3?0xc0:0x80);if(m.u8(0x54)!=2)wait(b,0x10);
            }
            a.put32(r+8,v.i32(0x7e9c)>0?1:100);return;}
        if(step==1){effect(b,g,k,p,false);wait(b,8);
            if(shake){
                for(unsigned base:{0xe4U,0x100U})for(unsigned off=0;off<28;off+=4)v.put32(base+off,0);
                v.put32(0x100,1);v.put32(0x10c,4);v.put32(0x118,2);v.put32(0xe4,1);v.put32(0xf0,8);v.put32(0xfc,3);
                for(unsigned i=0;i<v.u32(0x7e9c);++i){auto target=b.actor(slotOf(v.u64(0x7ea0+8*i)));if(target.u32(0xbc)&0x3f0U)target.put8(0x83d,1);}
            }
            a.put32(r+8,100);return;}
        if(step==100){if(ownedContext(a,m)){
                if(v.u32(0x50)&2U){v.put32(0x50,(v.u32(0x50)&0xffffffc0U)|3U);v.put32(0x5c,std::max(v.i32(0x5c),v.i32(0x60)));v.put32(0x60,0);v.put32(0x64,v.u32(0x68));}
                else v.put32(0x50,v.u32(0x50)&0xffffffceU);
                v.put32(0x50,v.u32(0x50)&0xffffffcfU);wait(b,0x10);
                if(m.u8(0x52))for(unsigned i=0;i<v.u32(0x7e9c);++i){const unsigned t=slotOf(v.u64(0x7ea0+8*i));if(b.actor(t).u8(0xbc)&1U)call(s.restoreStatusPalette,"SetStatusPal",t);}
            }else if(battlePhysicalMagicFamily(m))wait(b,0x10);
            if(shake){
                for(unsigned base:{0xe4U,0x100U})for(unsigned off=0;off<28;off+=4)v.put32(base+off,0);
                for(unsigned i=0;i<v.u32(0x7e9c);++i){auto target=b.actor(slotOf(v.u64(0x7ea0+8*i)));if(target.u32(0xbc)&0x3f0U)target.put8(0x83d,0);}
            }
            a.put32(r+8,101);return;}if(step==101){v.put32(0x50,v.u32(0x50)&0xffffffc0U);resetBattleAction(b,k);}return;
    }
    if(action==14){if(!v.u32(0x7e9c)){resetBattleAction(b,k);return;}auto t=b.actor(slotOf(v.u64(0x7ea0)));
        if(step==0){if(!(t.u32(0xbc)&1)){resetBattleAction(b,k);return;}flag(t,0xbc,0x800);call(p.message,"Libra HP message",t.i32(0xa4)?std::string("????/????"):std::to_string(t.i32(0x30))+"/"+std::to_string(t.i32(0x2c)),-1,40);wait(b,0x100);a.put32(r+12,0);a.put32(r+8,1);return;}
        if(step==1){if(!t.u32(0x70)){call(p.message,"Libra weakness message",std::string{},0x10f,40);wait(b,0x100);}else for(int i=a.i32(r+12);i<9;++i)if(t.u32(0x70)&(1U<<i)){a.put32(r+12,i+1);call(p.message,"Libra weakness message",std::string{},0x110+i,40);wait(b,0x100);return;}resetBattleAction(b,k);}return;
    }
    throw Unsupported("Spell action requires its native handler");
}
}
