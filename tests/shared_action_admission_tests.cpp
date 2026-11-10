#include "battle_script_runtime.h"
#include "battle_spells.h"
#include <algorithm>
#include <iostream>
#include <vector>

// 0.1.207 / 0.1.208 contracts: BSC opcode 0x50 MOVE, the audited shared action script list, the widened
// ATK_CAST payload guard and the predicates that keep archived stops replayable.
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
template<class F> std::string stopped(F f){try{f();}catch(const Unsupported& e){return e.what();}return {};}
}
int main(){try{
    // Retail bytes of the enemy script that stopped at pc 6022 (formation 152, Map 1009).
    const Bytes retail{{0x50,0,0,3,0,0,2,0xff}};
    {
        State s;s.selectedSlot=5;std::vector<int> got;
        s.scriptMove=[&](int k,unsigned mode,int x,int y,unsigned frames){got={k,int(mode),x,y,int(frames)};};
        ScriptMachine vm(retail,0,0,retail.data.size());const auto step=vm.step(s);
        check(step.next==7&&step.opcode==0x50,"MOVE is seven bytes");
        check(got==std::vector<int>{5,0,3,0,2},"MOVE passes mode, signed x/y and frames for the selected actor");
    }
    {
        const Bytes negative{{0x50,3,0xff,0xfe,0x80,0x00,9,0xff}};State s;s.selectedSlot=0;std::vector<int> got;
        s.scriptMove=[&](int k,unsigned mode,int x,int y,unsigned frames){got={k,int(mode),x,y,int(frames)};};
        ScriptMachine vm(negative,0,0,negative.data.size());vm.step(s);
        check(got==std::vector<int>{0,3,-2,-32768,9},"MOVE coordinates are big-endian s16");
    }
    for(const auto& [slot,mode]:{std::pair<int,int>{13,1},{-1,1},{2,4}}){
        const Bytes ignored{{0x50,std::uint8_t(mode),0,1,0,1,1,0xff}};State s;s.selectedSlot=slot;bool called=false;
        s.scriptMove=[&](int,unsigned,int,int,unsigned){called=true;};
        ScriptMachine vm(ignored,0,0,ignored.data.size());
        check(vm.step(s).next==7&&!called,"MOVE ignores an invalid selection or mode but still advances");
    }
    {
        State s;s.selectedSlot=5;ScriptMachine vm(retail,0,0,retail.data.size());
        check(stopped([&]{vm.step(s);})=="Opcode 80 has not been reconstructed","MOVE keeps its archived stop without a service");
    }

    check(std::is_sorted(sharedBattleActionScripts.begin(),sharedBattleActionScripts.end())&&
        std::adjacent_find(sharedBattleActionScripts.begin(),sharedBattleActionScripts.end())==sharedBattleActionScripts.end(),
        "Shared action scripts are listed once, in order");
    const auto admitted=[](unsigned id){return std::binary_search(sharedBattleActionScripts.begin(),sharedBattleActionScripts.end(),id);};
    for(unsigned id:{48U,92U,95U,111U,145U})check(admitted(id),"0.1.204 shared scripts stay admitted");
    // Audited out: a follow-up owner is still missing on a reachable path (stun effect, instant-death
    // action, ATK_MAGIC, an animation asset, a status palette or a wait that never ends;
    // reports/player-abilities-milestone-208.md).
    for(unsigned id:{62U,97U,110U,147U,165U,185U,186U})check(!admitted(id),"Scripts with an unowned reachable path stay guarded");

    const std::string where=": formation 3 from Map 1";
    const std::string script="BattleScene retained Native BattleScriptExec retained pc=6022 opcode=";
    check(battleScriptMoveLegacyBoundary(script+"80 owner=5 selected=5: Opcode 80 has not been reconstructed"+where),"Archived MOVE stop");
    check(battleScriptMoveLegacyBoundary(script+"230 owner=0 selected=0: Opcode 230 has not been reconstructed"+where),"Archived ACTOR_ORDER stop");
    check(!battleScriptMoveLegacyBoundary(script+"250 owner=0 selected=0: Opcode 250 has not been reconstructed"+where),"EVENT_START is not part of the move boundary");
    check(battleScriptCastLegacyBoundary(script+"110 owner=0 selected=0: Script ATTACK magic requires its native damage payload owner"+where),"Archived ATK_CAST payload stop");
    check(!battleScriptCastLegacyBoundary(script+"110 owner=0 selected=0: Battle script ATTACK sub-operation requires its native owner"+where),"Other ATTACK stops keep their own boundary");

    {
        // A payload outside every family and outside the plain payload shape (here: a drain) stops
        // before anything is resolved, in both modes.
        BattleState b;BattlePersistentState game;auto record=game.magic[300].view();record.put16(0x22,1);record.put16(0x24,1);record.put16(0x42,2);auto a=b.actor(0);a.put32(0x46c,7);
        const auto before=b.view().bytes().data;
        const std::string reason="Script ATTACK magic requires its native damage payload owner";
        check(stopped([&]{applyBattleScriptMagicAttack(b,game,0,300,100);})==reason,"Archived payload guard");
        check(stopped([&]{applyBattleScriptMagicAttack(b,game,0,300,100,true);})==reason,"Unowned payload stays guarded");
        check(b.view().bytes().data==before,"A guarded payload leaves the battle image untouched");
    }
    std::cout<<"shared action admission, MOVE and ATK_CAST guard contracts matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
