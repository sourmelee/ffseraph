#include "battle_spells.h"
#include "battle_action_request.h"
#include "battle_revival.h"
#include <fstream>
#include <sstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void archivedSharedAction(){
  for(int id:{408,409,418,421,444,452}){
    BattleState b;BattlePersistentState game;
    auto actor=b.actor(0);auto magic=game.magic[id].view();
    actor.put32(0x14,1);actor.put8(0x628,1);actor.put32(0x46c,id);
    actor.put32(0x468,1);actor.put32(0x508,2);magic.put16(0x36,id);
    BattleActionServices action;action.setAnimation=[](unsigned,int){};
    BattleSpellServices spell;spell.message=[](const std::string&,int,int){};
    const auto before=b.words;
    spell.retainHPFamilyBoundary=true;
    std::string reason;
    try{execBattleSpellAction(b,game,5,0,action,spell);}catch(const Unsupported& e){reason=e.what();}
    check(reason=="Spell "+std::to_string(id)+" execution requires its native family owner"&&b.words==before&&!game.random.used(),
        "Archived shared action reproduces the pre-payment boundary");
    spell.retainHPFamilyBoundary=false;
    execBattleSpellAction(b,game,5,0,action,spell);
    check(actor.i32(0x510)==2,"Current shared action advances after the legacy guard is removed");
  }
}
void directTechniqueProfiles(){
    BattleState b;
    BattlePersistentState game;
    auto v=b.view();
    auto caster=b.actor(0),ally=b.actor(1);
    auto magic=game.magic[70].view();
    game.members[0];
    game.random.inject({0,0});
    caster.put8(0,1);
    caster.put64(8,1);
    caster.put8(0x628,1);
    caster.put8(0x62c,1);
    caster.put32(0x38,80);
    caster.put32(0x46c,70);
    caster.put32(0x468,1);
    caster.put32(0x508,2);
    v.put32(0x81c0,-1);
    magic.put8(0x10,4);
    magic.put8(0x18,1);
    magic.put8(0x19,15);
    magic.put16(0x1e,100);
    magic.put16(0x22,1);
    magic.put16(0x24,2);
    magic.put16(0x26,2);
    magic.put16(0x28,3);
    magic.put16(0x2a,30);
    magic.put8(0x44,1);
    magic.put16(0x46,62);
    magic.put16(0x56,1);
    BattleActionServices action;
    action.setAnimation=[](unsigned actor,int sequence){check(actor==0&&sequence==0,"Original technique cast pose");};
    BattleSpellServices spell;
    spell.message=[](const std::string&,int id,int duration){check(id==-2&&duration==-1,"Technique uses its native spell name");};
    spell.effect=[](int bank,int id,int,int,int,int,int,bool){check(bank==3&&id==3,"Ninjutsu cast-start effect");};
    spell.retainHPFamilyBoundary=true;
    const auto before=b.words;
    bool retained=false;
    try{execBattleSpellAction(b,game,5,0,action,spell);}catch(const Unsupported&){retained=true;}
    check(retained&&b.words==before&&!game.random.used(),"Archived technique guard stays before payment and RNG");
    spell.retainHPFamilyBoundary=false;
    execBattleSpellAction(b,game,5,0,action,spell);
    check(caster.i32(0x38)==65&&caster.i32(0x510)==2,"Direct Ninjutsu pays MP and advances into the spell action");
    ally.put32(0x2c,1000);
    ally.put32(0x150,100);
    calcBattlePlainMagicHPDamage(b,game,0,1);
    check(ally.i32(0xc8)==300&&game.random.used()==1,"Pill healing uses the target's maximum HP and the original spread draw");
    ally.put32(0x84,0x80);
    calcBattlePlainMagicHPDamage(b,game,0,1);
    check(!ally.i32(0xc8)&&game.random.used()==2,"Pill healing reverses against undead");

    // Tremor's shared enemy effect plays below the actor and shakes the field.
    auto tremor=game.magic[226].view();
    tremor.put8(0x10,4);
    tremor.put16(0x22,1);
    tremor.put16(0x24,1);
    tremor.put16(0x28,1);
    tremor.put8(0x44,0x88);
    tremor.put16(0x4a,42);
    tremor.put8(0x52,19);
    tremor.put16(0x56,0x203);
    caster.put32(0x46c,226);
    caster.put32(0x508,12);
    caster.put32(0x510,0);
    v.put32(0x7e9c,2);
    v.put64(0x7ea0,battleActorHandle(5));
    v.put64(0x7ea8,battleActorHandle(6));
    for(const unsigned slot:{5U,6U}){
        auto enemy=b.actor(slot);
        enemy.put32(0x14,1);
        enemy.put32(0xbc,0x11);
    }
    unsigned effects=0,palettes=0,restores=0;
    spell.effect=[&](int bank,int id,int base,int target,int,int priority,int,bool){
        check(bank==4&&id==41&&base==0&&target==5&&priority==0,"Original shared effect uses first enemy and lower draw priority");
        ++effects;
    };
    spell.targetPalette=[&](unsigned slot,unsigned color,int delay){
        check(slot==5+palettes&&color==18&&delay==0,"Shared target palette order");
        ++palettes;
    };
    action.restoreStatusPalette=[&](unsigned slot){
        check(slot==5+restores,"Status palette reset order");
        ++restores;
    };
    execBattleSpellAction(b,game,5,0,action,spell);
    check((v.u32(0x50)&0xfU)==3&&caster.i32(0x510)==1,"Original technique black prelude");
    execBattleSpellAction(b,game,5,0,action,spell);
    check(effects==1&&palettes==2&&v.u32(0xe4)==1&&v.u32(0x100)==1&&
        b.actor(5).u8(0x83d)&&b.actor(6).u8(0x83d),"Shared effect shakes both original screen layers and both targets");
    execBattleSpellAction(b,game,5,0,action,spell);
    check(restores==2&&!v.u32(0xe4)&&!v.u32(0x100)&&
        !b.actor(5).u8(0x83d)&&!b.actor(6).u8(0x83d),"Technique resets shake and restores palettes");
}
void directKOProfiles(){
    for(const auto category:{2U,4U,17U}){
        BattleState b;
        BattlePersistentState game;
        auto caster=b.actor(0),target=b.actor(5),v=b.view();
        auto magic=game.magic[10].view();
        caster.put32(0x46c,10);
        caster.put32(0x468,1);
        target.put32(0x14,1);
        target.put32(0x30,120);
        magic.put8(0x10,category);
        magic.put8(0x44,category==4?0x84:0x85);
        magic.put8(0x3e,1);
        magic.put16(0x40,0x80);
        magic.put16(0x46,10);
        magic.put16(0x56,1);
        for(unsigned blocked:{0U,0x80U,0x10000U}){
            target.put32(0x94,blocked&0x80U);
            target.put32(0xb8,blocked&0x10000U);
            target.put32(0xbc,1);
            target.put32(0xe0,0);
            applyBattleSpellTargetDamage(b,game,0,5);
            check(target.u32(0xe0)==(blocked?0U:0x80U)&&target.u32(0xbc)==(blocked?3U:0x81U),
                "Direct KO queues a status or miss using native immunity");
            check(target.i32(0x30)==120&&!target.i32(0xc8)&&!game.random.used(),
                "Direct KO waits for the apply phase and draws no extra RNG");
        }
        caster.put32(0x508,12);
        caster.put32(0x510,0);
        v.put32(0x7e9c,1);
        v.put64(0x7ea0,battleActorHandle(5));
        unsigned effects=0;
        BattleSpellServices spell;
        spell.effect=[&](int bank,int id,int source,int recipient,int,int priority,int,bool){
            check(bank==4&&id==9&&source==0&&recipient==5&&priority==7,"Direct KO uses its data-bound target effect");
            ++effects;
        };
        execBattleSpellAction(b,game,5,0,{},spell);
        check((v.u32(0x50)&15U)==3&&(v.u32(0x7df4)&0x10U),"Direct KO uses the authored dark prelude");
        execBattleSpellAction(b,game,5,0,{},spell);
        check(effects==1&&caster.i32(0x510)==100&&(v.u32(0x7df4)&8U),"Direct KO waits on the target effect");
    }
}
void fullRestoration(){
    BattleState b;
    BattlePersistentState game;
    auto source=b.actor(5),fallen=b.actor(6),other=b.actor(7),v=b.view();
    auto magic=game.magic[388].view();
    magic.put8(0x10,17);magic.put16(0x34,3);magic.put8(0x3e,2);
    magic.put16(0x40,0xffff);magic.put16(0x42,0x10);
    for(unsigned slot=5;slot<8;++slot){
        auto a=b.actor(slot);a.put8(0,1);a.put32(4,slot);a.put32(0x14,1);
    }
    source.put32(0x468,1);source.put32(0x46c,388);
    fallen.put32(0xb4,0x80);other.put32(0xb4,0x80);other.put32(0xb8,0x400);
    v.put32(0x7f78,1);v.put64(0x7f80,battleActorHandle(5));
    setBattleFallenTargetBuffer(b,5,true,7);
    check(v.u32(0x7f08)==1&&v.u64(0x7f10)==battleActorHandle(6)&&!v.u32(0x7f78)&&!v.u64(0x7f80),
        "Fallen-enemy targeting selects eligible KO actors and clears alternate/Cover state");
    fallen.put32(0xbc,1);
    applyBattleSpellTargetDamage(b,game,5,6);
    check(fallen.i32(0xc8)==9999&&fallen.i32(0xd0)==999&&fallen.u32(0xd8)==UINT32_MAX&&
        fallen.u32(0xbc)==0x79&&fallen.u32(0x1a4)==0x102&&!game.random.used(),
        "Full restoration queues HP, MP and signed ailment mask using the caster's side");
    fallen.put32(0x2c,240);fallen.put32(0xdc,UINT32_MAX);
    clearBattleKOStatus(b,game.random,6);
    check(fallen.i32(0x30)==240&&!game.random.used()&&fallen.u32(0xb4)==0x80,
        "Enemy KO restores full HP without RNG before revival clears KO");
    other.put32(0xb4,0x80007f7fU);other.put32(0xdc,UINT32_MAX);
    for(unsigned off:{0x1c4U,0x22cU,0x230U,0x234U})other.put32(off,99);
    clearBattleRestorationAilments(b,7);
    check(other.u32(0xb4)==0x80000000U&&(other.u32(0xbc)&0x4000U)&&
        !(other.u32(0x1c4)|other.u32(0x22c)|other.u32(0x230)|other.u32(0x234)),
        "Full living restoration clears the original ailment groups and preserves unknown status bits");
}
void scriptedMagicPayload(){
    BattleState b;
    BattlePersistentState game;
    auto caster=b.actor(0),target=b.actor(5),alternate=b.actor(6),v=b.view();
    auto magic=game.magic[48].view();
    magic.put8(0x10,2);
    magic.put16(0x22,1);
    magic.put16(0x24,1);
    magic.put16(0x28,1);
    magic.put16(0x36,48);
    magic.put16(0x42,0x44);
    caster.put32(0x418,5);
    caster.put32(0x38,90);
    caster.put8(0x154,1);
    caster.put32(0x158,-13001);
    target.put32(0x14,1);
    target.put32(0xbc,4);
    v.put32(0x7f08,1);
    v.put64(0x7f10,battleActorHandle(5));
    v.put64(0x7f80,battleActorHandle(6));
    applyBattleScriptMagicAttack(b,game,0,48,100);
    check(v.u32(0x7df0)&0x10000U,"Scripted payload owns its break-limit flag");
    check(target.i32(0xc8)==-11500&&!alternate.i32(0xc8)&&alternate.i32(0x4fc)==48,
        "Scripted cast stamps the resolved list but applies damage to the chosen list");
    check(caster.i32(0x46c)==48&&caster.i32(0xa8)==100&&caster.i32(0x38)==90&&!game.random.used(),
        "ATK_CAST reads the payload without starting or paying for another cast");
    caster.put32(0x508,2);
    caster.put32(0x510,100);
    execBattleSpellAction(b,game,5,0,{},{});
    check(caster.i32(0x510)==101&&v.u16(0x7db0)==0x101&&caster.i32(0x38)==90,
        "The scripted parent reaches damage apply after a child clears its source mode");
}
}
// SetAtkTargetBuf mode 0 from a monster (mask bit 0 clear): no usable chosen party member falls
// back to SetRandomTarget on the party side (FFOracle auto.set_atk_target_buf).
void randomTargetFallback(){
    const auto arrange=[](BattleState& b,BattlePersistentState& g,std::uint64_t chosen,unsigned magicStatus=0){
        for(unsigned k=0;k<13;++k)b.actor(k).put32(4,k);
        for(unsigned k:{0U,1U,2U}){auto t=b.actor(k);t.put8(0,1);t.put32(0x10,k);t.put32(0x14,0);t.put32(0xa0,k==1?1U:0U);g.members[int(k)];}
        auto a=b.actor(5);a.put8(0,1);a.put32(0x14,1);a.put32(0x46c,1);a.put32(0x41c,0);a.put32(0x434,0);a.put64(0x448,chosen);
        auto m=g.magic[1].view();m.put8(0x3e,magicStatus);m.put16(0x40,magicStatus==2?0xc0:0);
        auto v=b.view();v.put32(0x7e9c,2);v.put64(0x7ea0,battleActorHandle(7));v.put64(0x7f80,battleActorHandle(8));v.put64(0x7f74,3);
        g.random.inject({1,4,9,2,7});
    };
    const BattleActionServices actions;
    for(const bool fallen:{false,true}){
        BattleState b;BattlePersistentState g;arrange(b,g,fallen?battleActorHandle(1):0);
        if(fallen)b.actor(1).put32(0xb4,0x80);
        auto expected=b;auto expectedGame=g;
        check(setBattleRandomTarget(expected,expectedGame,5,0,0),"Reference random party draw");
        const auto winner=expected.view().u64(0x7ea0);
        setBattleSpellTargets(b,g,5,5,actions,{});
        const auto v=b.view();
        check(v.u32(0x7f08)==1&&v.u64(0x7f10)==winner&&g.random.used()==expectedGame.random.used()&&g.random.used()>0,
            "Monster spell without a usable chosen target draws the original random party member");
        check(!v.u32(0x7e9c)&&!v.u64(0x7f80)&&!v.u64(0x7f74)&&v.u32(0x7e98)==0,"Fallback leaves the resolved, alternate and Cover owners cleared");
        check(!fallen||winner!=battleActorHandle(1),"A fallen chosen member is not drawn without the KO mask bit");
    }
    {   // A usable chosen member is kept and draws nothing.
        BattleState b;BattlePersistentState g;arrange(b,g,battleActorHandle(2));
        setBattleSpellTargets(b,g,5,5,actions,{});
        check(b.view().u32(0x7f08)==1&&b.view().u64(0x7f10)==battleActorHandle(2)&&!g.random.used(),"A usable chosen target needs no fallback");
    }
    {   // Status-removal spells carry their Stone / KO bits into the mask and the draw.
        BattleState b;BattlePersistentState g;arrange(b,g,0,2);for(unsigned k:{0U,2U})b.actor(k).put8(0,0);b.actor(1).put32(0xb4,0x80);
        setBattleSpellTargets(b,g,5,5,actions,{});
        check(b.view().u32(0x7f08)==1&&b.view().u64(0x7f10)==battleActorHandle(1)&&b.view().u32(0x7e98)==6,"The removal mask admits the fallen member");
    }
    {   // Nobody eligible: an empty list, as SetRandomTarget returns none.
        BattleState b;BattlePersistentState g;arrange(b,g,0);for(unsigned k:{0U,1U,2U})b.actor(k).put32(0xb4,0x80);
        setBattleSpellTargets(b,g,5,5,actions,{});
        check(!b.view().u32(0x7f08)&&!b.view().u32(0x7e9c),"No candidate leaves the action list empty");
    }
    {   // A party caster's own-side spell has mask bit 0: no fallback and no draw.
        BattleState b;BattlePersistentState g;arrange(b,g,0);auto a=b.actor(0);a.put32(0x46c,1);a.put32(0x41c,0);a.put32(0x434,0);a.put64(0x448,0);
        setBattleSpellTargets(b,g,5,0,actions,{});
        check(!b.view().u32(0x7f08)&&b.view().u32(0x7e98)==1&&!g.random.used(),"Own-side casts never fall back to a random target");
    }
    {   // Archived stop.
        BattleState b;BattlePersistentState g;arrange(b,g,0);BattleSpellServices retained;retained.retainRandomFallback=true;bool stopped=false;
        try{setBattleSpellTargets(b,g,5,5,actions,retained);}catch(const Unsupported& e){stopped=std::string(e.what())=="Spell requires original random target fallback";}
        check(stopped&&!g.random.used(),"Archived random-fallback boundary is retained on request");
        check(std::string("BattleScene retained Spell requires original random target fallback: formation 154 from Map 2603").rfind(battleSpellRandomFallbackLegacyPrefix,0)==0,"Archived stop prefix");
    }
}
void randomAllyTarget(){
    const auto actor=[](BattleState& b,BattlePersistentState& g,unsigned k){
        auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x10,k);a.put32(0x14,k>=5);
        if(k<5)g.members[int(k)];
        return a;
    };
    for(unsigned scenario=0;scenario<4;++scenario){
        BattleState b;BattlePersistentState g;
        const unsigned caster=scenario==1?0:7;
        auto a=actor(b,g,caster);a.put32(0x46c,384);a.put32(0x41c,0);a.put32(0x434,12);
        a.put64(0x448,battleActorHandle(int(caster)));
        g.magic[384];
        actor(b,g,5).put32(0xb4,0x80);
        actor(b,g,6).put8(0,scenario<2);
        actor(b,g,8).put32(4,caster);
        actor(b,g,1);actor(b,g,2).put32(0xa0,1);
        auto v=b.view();v.put64(0x7e90,battleActorHandle(6));v.put32(0x7e9c,2);
        v.put64(0x7ea0,battleActorHandle(9));v.put64(0x7f80,battleActorHandle(9));v.put64(0x7f74,3);
        g.random.inject({4});

        BattleSpellServices services;
        services.retainTargetMode12=scenario==3;
        if(services.retainTargetMode12){
            bool stopped=false;
            try{setBattleSpellTargets(b,g,4,caster,{},services);}
            catch(const Unsupported& e){stopped=std::string(e.what())=="Spell action target mode 12 requires its native owner";}
            check(stopped&&!g.random.used(),"Archived random ally stop retains the original boundary");
            continue;
        }
        setBattleSpellTargets(b,g,4,caster,{},services);
        const unsigned count=scenario<2?1:0;
        const auto winner=count?battleActorHandle(scenario==0?6:2):0;
        check(v.u32(0x7f08)==count&&v.u64(0x7f10)==winner&&g.random.used()==count,
            "Same-side random target excludes the caster identity, honors KO and preserves the weighted draw");
        check(v.u32(0x7e98)==unsigned(caster>=5)&&!v.u64(0x7e90)&&!v.u32(0x7e9c)&&
            !v.u64(0x7ea0)&&!v.u64(0x7f80)&&!v.u64(0x7f74),"Random ally selection clears temporary target owners and retains the base mask");
    }
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original ARM fixture");randomTargetFallback();randomAllyTarget();std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_BATTLE_SPELLS_ARM_V1","Fixture version");unsigned cases=0;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;std::vector<std::int64_t> x;std::int64_t n;while(row>>n)x.push_back(n);
        BattleState b;BattlePersistentState g;auto a=b.actor(0),t=b.actor(5),v=b.view();auto m=g.magic[1].view(),p=g.members[0].view();a.put8(0,1);a.put64(8,1);a.put32(0xa8,100);a.put32(0x150,100);t.put32(0x150,100);t.put32(0x14c,32);a.put32(0x46c,1);a.put32(0x468,1);t.put8(0,1);t.put32(4,5);
        const auto set=[&](BattleImageView view,unsigned at,std::int64_t value){view.put32(at,value);};
        if(tag=='C'){check(x.size()==9,"Cost fixture width");a.put8(0,x[0]);set(a,0x14,x[1]);m.put8(0x18,x[2]);m.put8(0x19,x[3]);m.put8(0x10,x[4]);set(p,0x190,x[5]);set(p,0x154,x[6]);set(p,0x194,x[7]);check(battleMagicCost(g,a,m)==x[8],"Native MP cost");}
        else if(tag=='H'||tag=='D'){
            set(a,0x14,x[0]);set(t,0x14,x[1]);set(a,0x28,x[2]);set(a,0x44,x[3]);set(a,0x48,x[4]);set(t,0x44,x[5]);set(t,0x48,x[6]);set(t,0x60,x[7]);set(t,0x64,x[8]);set(a,0xb4,x[9]);set(t,0xb4,x[10]);set(t,0xb8,x[11]);m.put16(0x42,x[12]);m.put8(0x3d,x[13]);set(t,0x70,x[14]);set(t,0x74,x[15]);set(t,0x78,x[16]);set(t,0x7c,x[17]);set(p,0x198,x[18]);set(p,0x188,x[19]);set(t,0x150,x[20]);set(v,0x7f08,x[21]);m.put16(0x28,x[22]);g.random.inject({std::uint32_t(x[23])});
            m.put8(0x10,1);m.put8(0x1a,100);m.put16(0x2a,20);m.put16(0x24,2);for(int i=0;i<x[21];++i)v.put64(0x7f10+8*i,6);
            const int actual=tag=='H'?battleMagicHit(b,g,0,5):calcBattleMagicDamage(b,g,0,5);
            if(actual!=x[24]){std::cerr<<"CASE "<<cases<<" "<<tag<<" expected="<<x[24]<<" actual="<<actual<<'\n';throw std::runtime_error("Native spell numeric result");}
            check(g.random.used()==x[25],"Native spell random draw count");if(tag=='D')check(a.u32(0xb8)==x[26]&&a.u32(0xc0)==x[27]&&t.u32(0xbc)==x[28],"Native spell numeric side effects");
        }else if(tag=='P'){set(a,0xb4,x[0]);set(a,0xdc,x[1]);set(a,0x1d8,991);clearBattlePoisonStatus(b,0);check(a.u32(0xb4)==x[2]&&a.u32(0x1d8)==x[3],"Native poison pair clearing and timer preservation");}
        else if(tag=='E'){set(a,0xb4,x[0]);m.put8(0x10,x[1]);m.put8(0x20,x[2]);m.put8(0x18,x[3]);set(a,0x38,x[4]);m.put8(0x19,x[5]);p.put8(0x2b4,x[6]?2:0);set(a,0xc0,x[7]?0x40000000U:0);v.put64(0x6e20,1);set(v,0x6e18,2);set(v,0x6fc8,1);set(v,0x6fcc,1);checkBattleSpellMenu(b,g);check(v.u8(0x79cc)==x[8],"Native spell castable/sealed/cost enable");}
        else if(tag=='N'){BattleMemberTables tables;g.magicCount=32;g.commands[1].view().put16(0x1e,x[0]);g.commands[1].view().put32(0x20,x[1]);g.commands[1].view().put8(0x2c,x[2]);p.put32(0x5c,x[3]);p.put32(0x2b4,x[4]);
            for(int i=0;i<32;++i){g.magic[i].view().put8(0x10,x[6+i]);tables.initial.categories.push_back(std::uint8_t(x[6+i]));}
            const auto list=battleSpellCommandList(g,tables,0,1,{},[](int){return 0;},x[5]!=0);check(list.size()==x[38],"Native category list count");for(unsigned i=0;i<list.size();++i)check(list[i]==x[39+i],"Native category list placeholders/order/padding");
        }
        else throw std::runtime_error("Fixture row type");++cases;
    }
    check(cases==1280,"Complete native fixture");
    // Unsupported removals remain explicit, and do not clear an unrelated ailment.
    BattleState b;b.actor(0).put32(0xb4,8);b.actor(0).put32(0xdc,8);bool stopped=false;try{clearBattlePoisonStatus(b,0);}catch(const Unsupported&){stopped=true;}check(stopped&&b.actor(0).u32(0xb4)==8,"Unowned status clearing boundary");
    archivedSharedAction();
    directTechniqueProfiles();
    directKOProfiles();
    fullRestoration();
    scriptedMagicPayload();
    std::cout<<cases<<" original ARM spell profiles and direct technique regressions matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
