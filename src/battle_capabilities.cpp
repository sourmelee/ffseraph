#include "battle_capabilities.h"
#include "battle_script_runtime.h"
#include "seraph.h"
#include <functional>
#include <sstream>

namespace seraph {
namespace {
struct HookReached {};
template<class R,class... A> void trap(std::function<R(A...)>& f) {f=[](A...)->R{throw HookReached{};};}
State probeState() {
    State s;
    trap(s.randomWord);
    trap(s.queueAction);
    trap(s.selectTargets);
    trap(s.endAction);
    trap(s.actorFlagRead);
    trap(s.actorFlagWrite);
    trap(s.lastHit);
    trap(s.actorParameterRead);
    trap(s.actorParameterWrite);
    trap(s.commandChange);
    trap(s.clearCommand);
    trap(s.scriptShake);
    trap(s.scriptMove);
    trap(s.scriptPosition);
    trap(s.scriptEnemyModel);
    trap(s.scriptPlayerModel);
    trap(s.actorOrder);
    trap(s.actorAnimation);
    trap(s.paletteFade);
    trap(s.paletteNormal);
    trap(s.actorEffect);
    trap(s.loadBackground);
    trap(s.backgroundEffect);
    trap(s.reserveBgm);
    trap(s.secondarySound);
    trap(s.screenFade);
    trap(s.clearScreenFade);
    trap(s.topMessage);
    trap(s.bottomMessage);
    trap(s.closeBottomMessage);
    trap(s.closeTopMessage);
    trap(s.waitTopMessage);
    trap(s.externalValueRead);
    trap(s.otherValueWrite);
    trap(s.targetSave);
    trap(s.targetLoad);
    trap(s.attackModifiers);
    trap(s.clearAttackModifiers);
    trap(s.scriptMagicAttack);
    trap(s.scriptFormulaAttack);
    trap(s.scriptStealAttack);
    trap(s.scriptPhysicalAttack);
    trap(s.showActors);
    trap(s.eventStart);
    trap(s.eventStartRevive);
    trap(s.actorVariableRead);
    trap(s.actorVariableWrite);
    trap(s.scriptNormalMagicAttack);
    trap(s.scriptImpact);
    trap(s.scriptPower);
    trap(s.paletteEffect);
    trap(s.scriptDamagePhase);
    trap(s.scriptApplyPhase);
    trap(s.joinParty);
    s.bottomMessageWait=true;s.statusBits=true;s.escapePhaseOwned=true;s.rosterKnown=true;
    s.battleStartFlags=0;s.controlFlags=0;s.battleByteFlags=std::array<std::uint8_t,4>{};
    s.partySize=1;s.targetSlots=std::vector<int>{};s.ownerSlot=s.selectedSlot=0;
    return s;
}
std::string hex(unsigned n) {std::ostringstream o;o<<"0x"<<std::hex<<(n<16?"0":"")<<n;return o.str();}
std::string escape(const std::string& text) {
    std::string out;for(const char c:text){if(c=='"'||c=='\\')out+='\\';out+=static_cast<unsigned char>(c)<0x20?' ':c;}return out;
}
}
std::vector<BattleOpcodeCapability> battleScriptOpcodeCapabilities() {
    std::vector<BattleOpcodeCapability> out;
    for(unsigned op=0;op<256;++op) {
        Bytes bytes;bytes.data.assign(64,0);bytes.data[0]=std::uint8_t(op);
        BattleOpcodeCapability c;c.opcode=op;
        try {
            ScriptMachine machine(bytes,0,0,bytes.data.size());auto state=probeState();machine.step(state);c.interpreted=true;
        } catch(const HookReached&) {c.interpreted=true;}
        catch(const Unsupported& e) {
            const std::string why=e.what();
            c.interpreted=why!="Opcode "+std::to_string(op)+" has not been reconstructed";
            if(c.interpreted)c.note=why;
        } catch(const std::exception& e) {c.interpreted=true;c.note=e.what();}
        out.push_back(std::move(c));
    }
    return out;
}
std::string battleCapabilitiesJson(std::string_view version) {
    std::string interpreted,missing,notes;
    for(const auto& c:battleScriptOpcodeCapabilities()) {
        auto& list=c.interpreted?interpreted:missing;list+=(list.empty()?"\"":",\"")+hex(c.opcode)+"\"";
        if(!c.note.empty())notes+=(notes.empty()?"\"":",\"")+hex(c.opcode)+"\":\""+escape(c.note)+"\"";
    }
    const auto ids=[](const auto& values){std::string s;for(const auto v:values)s+=(s.empty()?"":",")+std::to_string(v);return "["+s+"]";};
    // Bank-1 action scripts that run through admitted owners (battle_script_runtime.h and the
    // frame predicates in battle_script_physical / _revival / battle_dragoon_jump).
    const std::string bank1="{\"shared\":"+ids(sharedBattleActionScripts)+",\"physical\":[158,159],\"strikes\":[161,164],"
        "\"boost_jump\":[162,845],\"dragoon_jump\":[822,823],\"mega_raise\":[202]}";
    return "{\"schema\":\"ffseraph.battle-capabilities/1\",\"ffseraph\":\""+std::string(version)+
        "\",\"method\":\"ScriptMachine::step probe, zeroed operands, every hook trapped; bank-1 admissions\","
        "\"interpreted\":["+interpreted+"],\"not_interpreted\":["+missing+"],\"notes\":{"+notes+"},"
        "\"bank1_admitted\":"+bank1+"}";
}
}
