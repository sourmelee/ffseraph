#include "seraph.h"
#include "battle_script_formula.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t signed32(std::uint32_t x) {
    return x <= 0x7fffffffU ? std::int32_t(x) : std::int32_t(std::int64_t(x)-0x100000000LL);
}
std::int32_t calculate(unsigned op, std::int32_t a, std::int32_t b) {
    auto ua=std::uint32_t(a), ub=std::uint32_t(b);
    switch (op) {
    case 0: return b;
    case 1: return signed32(ua+ub);
    case 2: return signed32(ua-ub);
    case 3: return signed32(ua*ub);
    case 4: return b ? signed32(std::uint32_t(std::int64_t(a)/b)) : 0;
    case 5: return b ? std::int32_t(std::int64_t(a)%b) : 0;
    case 6: return std::min(a,b);
    case 7: return std::max(a,b);
    case 8: return b < 0 ? signed32(0U-ub) : b;
    default: return a; // FFOracle ARM vectors: original rewrites destination unchanged.
    }
}
bool compare(unsigned op, std::int32_t a, std::int32_t b) {
    switch (op) {
    case 0: return a==b; case 1: return a!=b;
    case 2: return a<b; case 3: return a<=b;
    case 4: return a>b; case 5: return a>=b;
    default: return false; // FFOracle if_cmp vectors include comparison modes 6/7.
    }
}
std::uint32_t randomBelow(State& s,std::uint32_t n) {
    if(n==0) return 0;
    if(!s.randomWord) throw Unsupported("BSC random value requires an explicit RNG service");
    return (s.randomWord()&0x7fffffffU)%n;
}
}
ScriptMachine::ScriptMachine(const Bytes& b, std::size_t pc, std::size_t begin, std::size_t end)
    : bytes_(b), pc_(pc), begin_(begin), end_(end) {
    if (begin > end || end > b.data.size()) throw std::runtime_error("Invalid VM bounds");
    require(pc,1);
}
void ScriptMachine::require(std::size_t at, std::size_t n) const {
    if (at < begin_ || at > end_ || n > end_-at)
        throw std::runtime_error("Script access outside section at " + std::to_string(at));
}
std::size_t ScriptMachine::branch(std::size_t operand) const {
    require(operand,2);
    auto delta=bytes_.sbe16(operand);
    if(delta<0 && std::size_t(-delta)>operand)
        throw std::runtime_error("Branch before buffer start");
    auto target=delta<0 ? operand-std::size_t(-delta) : operand+std::size_t(delta);
    require(target,1); return target;
}
std::int32_t ScriptMachine::value(State& s, unsigned type, std::uint32_t key, std::optional<int> selected) const {
    if (type==0) return signed32(key);
    if (type==2) {
        if(!s.rosterKnown) throw Unsupported("Actor parameter read requires an explicit roster");
        const int slot=selected.value_or(s.selectedSlot);
        if(slot<0 || slot>=13) return 0; // BSC_GetValue invalid-selection guard
        if(s.actorParameterRead) if(const auto value=s.actorParameterRead(slot,key)) return *value;
        for(const auto& actor:s.actors) if(actor.slot==slot) return actorParameter(actor,key);
        throw Unsupported("Selected actor slot has not been reconstructed");
    }
    if (type==1 && s.actorVariableRead) {
        const int slot=selected.value_or(s.selectedSlot);
        if(slot<0 || slot>=13) return 0; // BSC_GetValue invalid-selection guard
        if(key>=16) throw Unsupported("BSC actor variable "+std::to_string(key)+" lies outside the script words");
        return s.actorVariableRead(slot,key);
    }
    if (type==3) {
        if (key>=s.variables.size()) throw std::runtime_error("Battle variable index out of bounds");
        return s.variables[key];
    }
    if(type==4&&s.itemValueRead)return s.itemValueRead(selected.value_or(s.selectedSlot),key);
    if(type==5) {
        auto lo=key>>16,hi=key&0xffffU;
        return std::int32_t(hi<lo ? lo : lo+randomBelow(s,hi-lo+1));
    }
    if(s.externalValueRead)if(const auto v=s.externalValueRead(type,key))return *v;
    throw Unsupported("BSC_GetValue type " + std::to_string(type) + " key " + std::to_string(key));
}
int ScriptMachine::findActor(const State& s, unsigned kind, int id) const {
    if (!s.rosterKnown) throw Unsupported("Actor lookup requires an initialized roster");
    if(kind==0) return s.ownerSlot;
    if(kind==3) {
        if(!s.targetSlots) throw Unsupported("Actor lookup requires initialized target list");
        return id>=0 && std::size_t(id)<s.targetSlots->size() ? s.targetSlots->at(id) : -1;
    }
    if(kind>3) return -1;
    if(kind==1 && !s.partySize) throw Unsupported("Party lookup requires the initialized active slot count");
    if(kind==1 && *s.partySize>5) throw Unsupported("Party slot count exceeds original actor partition");
    const auto end=kind==1 ? int(*s.partySize) : 13;
    for(int slot=kind==1 ? 0 : 5;slot<end;++slot) {
        const auto a=std::find_if(s.actors.begin(),s.actors.end(),[&](const Actor& actor){return actor.slot==slot;});
        if(a!=s.actors.end() && a->contentId==id) return slot;
    }
    return -1;
}
bool ScriptMachine::flag(const State& s,unsigned kind,int key) const {
    if(kind==1 && s.actorFlagRead) return s.actorFlagRead(s.selectedSlot,key);
    if(kind==2) {
        if(key<0 || std::size_t(key)>=s.flags.size()) throw std::runtime_error("Flag index out of bounds");
        return s.flags[key]!=0;
    }
    if(kind==5 && (key&0xf000)==0x1000) {
        if(!s.controlFlags) throw Unsupported("Battle control flags are not initialized");
        return (*s.controlFlags&(1U<<(key&31)))!=0;
    }
    if(kind==5 && !(key&0xf000) && s.battleStartFlags)
        return (*s.battleStartFlags&(1U<<(key&31)))!=0;
    if(kind==5 && (key&0x8000) && (key&0xfff)<4) {
        if(!s.battleByteFlags) throw Unsupported("Battle byte flags are not initialized");
        // Source91118: Get tests the whole high nibble; Set below tests bit15.
        // Thus 0x9000..0xf003 aliases read false but still write their byte.
        return (key&0xf000)==0x8000 && s.battleByteFlags->at(key&0xfff)!=0;
    }
    throw Unsupported("BSC flag bank " + std::to_string(kind) + " key " + std::to_string(key));
}
void ScriptMachine::setFlag(State& s,unsigned kind,int key,bool value) const {
    if(kind==1 && !s.actorFlagWrite)
        throw Unsupported("BSC actor flag write requires the native actor owner");
    flag(s,kind,key); // validate before any write
    if(kind==1) {
        s.actorFlagWrite(s.selectedSlot,key,value);
        // IF_STATUS reads the local status snapshot; bank1's0x1000 word is
        // the same actor state word. Keep consecutive flag/condition packets coherent.
        if((key&0xf000)==0x1000)for(auto& actor:s.actors)
            if(actor.slot==s.selectedSlot && actor.scriptStatus){auto& state=actor.scriptStatus->at(1);const auto mask=1U<<(key&31);state=value?state|mask:state&~mask;}
    }
    else if(kind==2) s.flags[key]=value;
    else if(kind==5 && (key&0x8000)) s.battleByteFlags->at(key&0xfff)=std::uint8_t(value);
    else if(kind==5 && !(key&0xf000)) {
        const auto mask=1U<<(key&31);*s.battleStartFlags=value?*s.battleStartFlags|mask:*s.battleStartFlags&~mask;
    }
    else { auto mask=1U<<(key&31); *s.controlFlags=value ? *s.controlFlags|mask : *s.controlFlags&~mask; }
}
Step ScriptMachine::step(State& s) {
    if (finished_) throw std::runtime_error("Cannot step a completed script");
    if(s.schedulerTransition) throw Unsupported("Battle phase transition requires the original scheduler");
    if (s.pending&&!s.schedulerOwnsPending) throw Unsupported("Pending battle wait requires the original scheduler");
    if (s.actionQueued) throw Unsupported("Queued battle action requires the action executor");
    require(pc_,1);
    const auto p=pc_; auto op=bytes_.u8(p);
    Step out{p,p+1,op,Outcome::running,{}};
    // Citations and supported scope: docs/BATTLE_SCRIPT.md.
    switch(op) {
    case 0xfe: case 0xff:
        if(s.scriptMode!=100) {
            if(!s.endAction) throw Unsupported("Non-mode100 frame end requires death/ATB lifecycle service");
            s.endAction(op);
        }
        [[fallthrough]];
    case 0: case 0x13: // 0x13 has no original handler and takes the END path (ARM flow vector).
        out.outcome=Outcome::finished; out.detail="script frame finished"; break;
    case 1:
        out.next=branch(p+1); out.detail="relative branch"; break;
    case 2:
        require(p,2); out.next=p+2;
        s.waitAmount=std::max(s.waitAmount,int(bytes_.u8(p+1))); s.pending |= 2;
        out.outcome=Outcome::yielded; out.detail="battle wait requested; decoded scheduler service not integrated"; break;
    case 3: case 4:
        if(!s.reserveBgm)throw Unsupported("Opcode " + std::to_string(op) + " has not been reconstructed");
        out.next=p+(op==3?2:1);require(out.next,1);
        s.reserveBgm(op==3?bytes_.u8(p+1):0);
        out.detail="original battle music reservation";break;
    case 5: case 6:
        if(!s.secondarySound)throw Unsupported("Opcode " + std::to_string(op) + " has not been reconstructed");
        out.next=p+(op==5?2:1);require(out.next,1);
        s.secondarySound(op==5?bytes_.u8(p+1):0);
        out.detail="original secondary sound reservation";break;
    case 7: {
        require(p,5); auto kind=bytes_.u8(p+1); auto key=bytes_.sbe16(p+2); auto action=bytes_.u8(p+4);
        bool old=flag(s,kind,key);
        bool next=action==0 ? true : action==1 ? false : action==2 ? !old : old;
        out.next=p+5; require(out.next,1);
        setFlag(s,kind,key,next);
        out.detail="flag bank=" + std::to_string(kind) + " key=" + std::to_string(key) + " value=" + std::to_string(next); break;
    }
    case 8: {
        require(p,12); auto dstType=bytes_.u8(p+1); auto dst=bytes_.be32(p+2);
        auto operation=bytes_.u8(p+6); auto srcType=bytes_.u8(p+7); auto src=bytes_.be32(p+8);
        if (dstType!=3 && (dstType!=1 || !s.actorVariableWrite) && (dstType!=2 || !s.actorParameterWrite) &&
            (dstType!=4 || !s.itemValueWrite) && (dstType!=6 || !s.otherValueWrite))
            throw Unsupported("BSC_SetValue type " + std::to_string(dstType));
        auto a=value(s,dstType,dst), b=value(s,srcType,src);
        auto result=calculate(operation,a,b);
        if(dstType==3)s.variables[dst]=result;
        else if(dstType==1){
            if(dst>=16) throw Unsupported("BSC actor variable "+std::to_string(dst)+" lies outside the script words");
            if(std::uint32_t(s.selectedSlot)<13)s.actorVariableWrite(s.selectedSlot,dst,result);
        }
        else if(dstType==4)s.itemValueWrite(s.selectedSlot,dst,result);
        else if(dstType==6)s.otherValueWrite(dst,result);
        else s.actorParameterWrite(s.selectedSlot,dst,result);
        out.next=p+12; out.detail="battle variable " + std::to_string(dst) + " = " + std::to_string(result); break;
    }
    case 9: {
        require(p,2); auto kind=bytes_.u8(p+1); bool passed; std::size_t operand;
        if(kind==0) {
            require(p,9); auto bank=bytes_.u8(p+2); auto key=bytes_.sbe16(p+3);
            passed=flag(s,bank,key)!=(bytes_.u8(p+5)!=0); operand=p+7;
            if(bytes_.u8(p+6)) setFlag(s,bank,key,false);
        } else if (kind==1) {
            require(p,15); auto a=value(s,bytes_.u8(p+2),bytes_.be32(p+3));
            auto b=value(s,bytes_.u8(p+8),bytes_.be32(p+9));
            passed=compare(bytes_.u8(p+7),a,b); operand=p+13;
        } else if(kind==2) {
            require(p,11); auto field=bytes_.u8(p+2); auto mask=bytes_.be32(p+3);
            auto mode=bytes_.u8(p+7); operand=p+9;
            std::uint32_t* word=nullptr;
            if(std::uint32_t(s.selectedSlot)<13 && field<10) {
                auto actor=std::find_if(s.actors.begin(),s.actors.end(),[&](const Actor& a) { return a.slot==s.selectedSlot; });
                if(!s.rosterKnown || actor==s.actors.end() || !actor->scriptStatus)
                    throw Unsupported("BSC status condition requires initialized selected-actor status");
                word=&actor->scriptStatus->at(field);
            } else if(s.retainStatusConditionBoundary) {
                if(std::uint32_t(s.selectedSlot)>=13)
                    throw Unsupported("BSC status condition requires initialized selected-actor status");
                throw Unsupported("BSC status field " + std::to_string(field));
            }
            // BSC_GetStatus returns zero for an invalid slot or field.
            // BSC_SetStatus ignores the same operands.
            const auto status=word?*word:0U;
            passed=mode==0 ? (mask&~status)==0 : mode==1 ? (status&mask)!=0 : mode==2 ? (status&mask)==0 : false;
            if(word && bytes_.u8(p+8)) *word&=~mask;
        } else if(kind==3) {
            if(!s.lastHit) throw Unsupported("Battle condition subtype 3");
            require(p,7);
            const auto type=bytes_.u8(p+2);
            const auto id=bytes_.sbe16(p+3);
            operand=p+5;
            passed=false;
            if(std::uint32_t(s.selectedSlot)<13 && type<=2) {
                const auto [command,effect]=s.lastHit(unsigned(s.selectedSlot));
                passed=type==0 ? command==id : (type==1 || command==2) && effect==id;
            }
        } else if (kind==4) {
            require(p,8); int id=bytes_.sbe16(p+4);
            if (bytes_.u8(p+3)) id=value(s,3,std::uint32_t(id));
            auto slot=findActor(s,bytes_.u8(p+2),id);
            passed=false;
            for (const auto& actor:s.actors) if (actor.slot==slot) passed=actor.active;
            operand=p+6;
        } else if(kind==5&&s.learned){
            require(p,7);
            const unsigned type=bytes_.u8(p+2);
            passed=unsigned(s.selectedSlot)<13&&type<=1&&s.learned(s.selectedSlot,type,bytes_.sbe16(p+3));
            operand=p+5;
        } else throw Unsupported("Battle condition subtype " + std::to_string(kind));
        out.next=passed ? operand+2 : branch(operand);
        out.detail=passed ? "condition true: fall through" : "condition false: branch"; break;
    }
    case 0xa: {
        require(p,2);
        if(!s.selectTargets) throw Unsupported("BSC target selection requires its native owner service");
        s.selectTargets(bytes_.u8(p+1));out.next=p+2;out.detail="original target lists/frame updated";break;
    }
    case 0xb: {
        require(p,5); int id=bytes_.sbe16(p+3);
        if(bytes_.u8(p+2)) id=value(s,3,std::uint32_t(id));
        s.selectedSlot=findActor(s,bytes_.u8(p+1),id);
        out.next=p+5; out.detail="selected actor slot " + std::to_string(s.selectedSlot); break;
    }
    case 0x0c:
        if(!s.topMessage)throw Unsupported("Opcode 12 has not been reconstructed");
        out.next=p+4;require(out.next,1);
        s.topMessage(bytes_.sbe16(p+1),bytes_.u8(p+3)?-1:40);
        out.detail="original localized top message";break;
    case 0x0d:
        if(!s.closeTopMessage)throw Unsupported("Opcode 13 has not been reconstructed");
        require(out.next,1);s.closeTopMessage();
        out.detail="closed original top message";break;
    case 0x0e:
        if(s.waitTopMessage){require(out.next,1);s.waitTopMessage();}
        s.pending|=0x100;out.outcome=Outcome::yielded;
        out.detail=s.waitTopMessage?"original top-message wait":"message wait requested; message service required";break;
    case 0x0f:
        if(!s.bottomMessage)throw Unsupported("Opcode 15 has not been reconstructed");
        require(p,3);out.next=p+3;s.bottomMessage(bytes_.sbe16(p+1));
        out.detail="original localized bottom message";break;
    case 0x10:
        if(!s.closeBottomMessage)throw Unsupported("Opcode 16 has not been reconstructed");
        s.closeBottomMessage();out.detail="closed original bottom message";break;
    case 0x11:
        // BOTTOM_MSG_WAIT: wait bit 0x200, which BattleMain clears once no bottom message is open.
        if(!s.bottomMessageWait)throw Unsupported("Opcode 17 has not been reconstructed");
        s.pending|=0x200;out.outcome=Outcome::yielded;out.detail="original bottom-message wait";break;
    case 0x51: require(p,4); out.next=p+4; out.detail="original handler advances four bytes"; break;
    case 0x15:
        if(!s.actorAnimation)throw Unsupported("Opcode 21 has not been reconstructed");
        require(p,3);
        if(std::uint32_t(s.selectedSlot)>12){out.outcome=Outcome::finished;break;}
        s.actorAnimation(s.selectedSlot,bytes_.u8(p+1),bytes_.u8(p+2)!=0);
        out.next=p+3;out.detail="selected original actor animation/facing";break;
    case 0x37: {
        // STATUS_BITS, inline in BattleScriptExec (libjniproxy.so_new.c:74964): the selected
        // actor's status field (as IF STATUS) |= mask (mode 0) or &= ~mask (mode 1); another
        // mode writes the word back unchanged. No actor or a field above 9: nothing written.
        if(!s.statusBits)throw Unsupported("Opcode 55 has not been reconstructed");
        require(p,7);out.next=p+7;const auto field=bytes_.u8(p+1);const auto mask=bytes_.be32(p+2);const auto mode=bytes_.u8(p+6);
        if(std::uint32_t(s.selectedSlot)<13&&field<10){
            auto actor=std::find_if(s.actors.begin(),s.actors.end(),[&](const Actor& a){return a.slot==s.selectedSlot;});
            if(!s.rosterKnown||actor==s.actors.end()||!actor->scriptStatus)
                throw Unsupported("BSC status bits require initialized selected-actor status");
            auto& word=actor->scriptStatus->at(field);
            if(mode==1)word&=~mask;else if(mode==0)word|=mask;
        }
        out.detail="original selected-actor status bits";break;
    }
    case 0xdc:case 0xdd:
        // SHOW / HIDE: the scene object's draw byte (+0x8e) of the selector's present actors.
        if(!s.showActors)throw Unsupported("Opcode "+std::to_string(op)+" has not been reconstructed");
        require(p,2);s.showActors(s.selectedSlot,bytes_.u8(p+1),op==0xdc);out.next=p+2;out.detail="original actor draw flag";break;
    case 0xfa:case 0xfc:
        // EVENT_START_ON / _OFF: BSC_SetEventStartParam without revival.
        if(!s.eventStart)throw Unsupported("Opcode "+std::to_string(op)+" has not been reconstructed");
        require(p,2);s.eventStart(s.selectedSlot,bytes_.u8(p+1),op==0xfa);out.next=p+2;out.detail="original event-start flag";break;
    case 0xfb:
        if(!s.eventStartRevive)throw Unsupported("Opcode 251 has not been reconstructed");
        require(p,2);s.eventStartRevive(s.selectedSlot,bytes_.u8(p+1));out.next=p+2;out.detail="original event-start revival";break;
    case 0xe6:
        if(!s.actorOrder)throw Unsupported("Opcode 230 has not been reconstructed");
        require(p,2);s.actorOrder(s.selectedSlot,bytes_.u8(p+1));out.next=p+2;out.detail="original actor draw order";break;
    case 0xd2:
        if(!s.paletteFade)throw Unsupported("Opcode 210 has not been reconstructed");
        require(p,6);s.paletteFade(s.selectedSlot,bytes_.u8(p+1),bytes_.u8(p+2),bytes_.u8(p+3),bytes_.u8(p+4),bytes_.u8(p+5)!=0);
        out.next=p+6;out.detail="original actor/group palette fade";break;
    case 0x16:
        if(!s.paletteEffect)throw Unsupported("Opcode 22 has not been reconstructed");
        require(p,4);s.paletteEffect(s.selectedSlot,bytes_.u8(p+1),bytes_.u8(p+2),bytes_.u8(p+3));out.next=p+4;out.detail="original target palette effect";break;
    case 0x17:
        if(!s.paletteNormal)throw Unsupported("Opcode 23 has not been reconstructed");
        require(p,2);s.paletteNormal(s.selectedSlot,bytes_.u8(p+1));out.next=p+2;out.detail="restored original actor/group status palette";break;
    case 0x18:
        if(!s.screenFade)throw Unsupported("Opcode 24 has not been reconstructed");
        require(p,7);out.next=p+7;require(out.next,1);
        s.screenFade(bytes_.u8(p+1),bytes_.u8(p+2),bytes_.u8(p+3),bytes_.u8(p+4),bytes_.u8(p+5),bytes_.u8(p+6)!=0);
        out.detail="original screen fade";break;
    case 0x19:
        if(!s.clearScreenFade)throw Unsupported("Opcode 25 has not been reconstructed");
        require(p,2);s.clearScreenFade(bytes_.u8(p+1));out.next=p+2;break;
    case 0x1a: {
        if(!s.screenFade)throw Unsupported("Opcode 26 has not been reconstructed");
        require(p,2);out.next=p+2;require(out.next,1);
        constexpr std::array<unsigned,3> waits={0x10,0x20,0x400};
        const auto layer=bytes_.u8(p+1);if(layer<waits.size())s.pending|=waits[layer];
        out.outcome=Outcome::yielded;out.detail="original screen fade wait";break;
    }
    case 0x1b: {
        if(!s.actorEffect)throw Unsupported("Opcode 27 has not been reconstructed");
        require(p,8);const auto priority=bytes_.u8(p+7);
        s.actorEffect(bytes_.u8(p+1),bytes_.u8(p+2)!=0,bytes_.u8(p+3),bytes_.sbe16(p+4),bytes_.u8(p+6),priority>=128?7:priority);
        out.next=p+8;out.detail="original script effect dispatched to live owners";break;
    }
    case 0x34:
        if(!s.loadBackground)throw Unsupported("Opcode 52 has not been reconstructed");
        require(p,3);s.loadBackground(bytes_.u8(p+1),bytes_.u8(p+2));
        out.next=p+3;out.detail="original battle background load";break;
    case 0x36:
        if(!s.backgroundEffect)throw Unsupported("Opcode 54 has not been reconstructed");
        require(p,7);s.backgroundEffect(bytes_.u8(p+1),bytes_.u8(p+2),bytes_.u8(p+3),bytes_.sbe16(p+4),bytes_.u8(p+6));
        out.next=p+7;out.detail="original battle background effect";break;
    case 0x1c:
        if(!s.actorEffect)throw Unsupported("Opcode 28 has not been reconstructed");
        s.pending|=8;out.outcome=Outcome::yielded;out.detail="original effect wait";break;
    case 0x1e: {
        require(p,6);
        int id=bytes_.sbe16(p+4);
        if(bytes_.u8(p+3))id=value(s,3,std::uint32_t(id));
        const int slot=findActor(s,bytes_.u8(p+2),id);
        // BSC_SearchCharacter failure leaves the role unchanged.
        if(slot>=0)s.effectRoles[bytes_.u8(p+1)!=0]=slot;
        out.next=p+6;out.detail="original script effect actor role";break;
    }
    case 0x47: case 0x48:
        if(op==0x47?!s.targetSave:!s.targetLoad)throw Unsupported("Opcode "+std::to_string(op)+" has not been reconstructed");
        require(p,2);if(op==0x47)s.targetSave(bytes_.u8(p+1));else s.targetLoad(bytes_.u8(p+1));out.next=p+2;out.detail="native target list save/load";break;
    case 0x71:
        if(!s.attackModifiers)throw Unsupported("Opcode 113 has not been reconstructed");
        require(p,5);s.attackModifiers(s.selectedSlot,bytes_.u8(p+1),bytes_.u8(p+2),bytes_.sbe16(p+3));out.next=p+5;out.detail="native attack modifiers";break;
    case 0x72:
        if(!s.clearAttackModifiers)throw Unsupported("Opcode 114 has not been reconstructed");
        s.clearAttackModifiers(s.selectedSlot);out.detail="native attack modifier reset";break;
    case 0x66: case 0x67:
        if(!s.scriptImpact)throw Unsupported("Opcode "+std::to_string(op)+" has not been reconstructed");
        if(op==0x66){require(p,5);s.scriptImpact(true,bytes_.u8(p+1),bytes_.sbe16(p+2),bytes_.u8(p+4));out.next=p+5;}else s.scriptImpact(false,0,0,0);
        out.detail="original impact effect override";break;
    case 0x6f: case 0x70:
        if(!s.scriptPower)throw Unsupported("Opcode "+std::to_string(op)+" has not been reconstructed");
        if(op==0x6f){require(p,4);s.scriptPower(s.selectedSlot,bytes_.u8(p+1)==1?value(s,3,std::uint32_t(bytes_.sbe16(p+2))):bytes_.sbe16(p+2));out.next=p+4;}else s.scriptPower(s.selectedSlot,100);
        out.detail="original selected attack power";break;
    case 0x6e:{
        const bool formula=p+1<end_&&bytes_.u8(p+1)==4&&s.scriptFormulaAttack;
        if(!s.scriptMagicAttack&&!s.scriptPhysicalAttack&&!s.scriptNormalMagicAttack&&(!s.scriptStealAttack||p+1>=end_||bytes_.u8(p+1)!=5)&&!formula)
            throw Unsupported("Opcode 110 has not been reconstructed");
        require(p,7);const auto sub=bytes_.u8(p+1);const int power=bytes_.u8(p+4)==1?value(s,3,std::uint32_t(bytes_.sbe16(p+5))):bytes_.sbe16(p+5);
        if(sub==0&&s.scriptPhysicalAttack){require(p,11);if(std::uint32_t(s.selectedSlot)<13)s.scriptPhysicalAttack(s.selectedSlot,power,bytes_.u8(p+7),bytes_.u8(p+8),bytes_.sbe16(p+9),bytes_.u8(p+2)!=0);out.next=p+11;}
        else if((sub==1||sub==2)&&s.scriptNormalMagicAttack){require(p,14);
            const int base=bytes_.u8(p+7)==1?value(s,3,std::uint32_t(bytes_.sbe16(p+8))):bytes_.sbe16(p+8);
            if(std::uint32_t(s.selectedSlot)<13)s.scriptNormalMagicAttack(s.selectedSlot,sub==1,bytes_.u8(p+2)!=0,power,base,bytes_.u8(p+10),bytes_.u8(p+11),bytes_.sbe16(p+12));
            out.next=p+14;}
        else if(sub==3&&s.scriptMagicAttack){require(p,9);const int id=bytes_.sbe16(p+7);if(std::uint32_t(s.selectedSlot)<13&&id>0)s.scriptMagicAttack(s.selectedSlot,id,power);out.next=p+9;}
        else if(formula){
            out.next=p+15;require(out.next,1);
            const auto spread=[&](std::size_t at){const int raw=bytes_.u8(at);return raw<128?raw:raw-256;};
            const BattleScriptFormula attack{power,bytes_.u8(p+7),spread(p+8),spread(p+9),bytes_.u8(p+2)!=0};
            const bool useTarget=bytes_.u8(p+3)!=0;
            const auto bank=bytes_.u8(p+10);const auto key=bytes_.be32(p+11);
            s.scriptFormulaAttack(s.selectedSlot,attack,[&](int target){
                return value(s,bank,key,useTarget?target:s.selectedSlot);
            });
        }
        else if(sub==5&&s.scriptStealAttack){
            require(p,9);require(p+9,1);
            const int what=bytes_.sbe16(p+7);
            if(std::uint32_t(s.selectedSlot)<13&&what>0)s.scriptStealAttack(s.selectedSlot,what);
            out.next=p+9;
        }else throw Unsupported("Battle script ATTACK sub-operation requires its native owner");
        out.detail="native scripted attack without another MP payment";break;}
    case 0x68:
        if(!s.commandChange)throw Unsupported("Opcode 104 has not been reconstructed");
        require(p,2);out.next=p+2;if(s.commandChange(s.selectedSlot,bytes_.u8(p+1)))out.outcome=Outcome::finished;
        out.detail="original command transfer and frame retirement";break;
    case 0x69:
        if(!s.clearCommand)throw Unsupported("Opcode 105 has not been reconstructed");
        if(unsigned(s.selectedSlot)<13)s.clearCommand(unsigned(s.selectedSlot));
        out.detail="original command and ATB reset";break;
    case 0x3d:
        if(!s.joinParty)throw Unsupported("Opcode 61 has not been reconstructed");
        require(p,2);out.next=p+2;s.joinParty(bytes_.u8(p+1));
        out.detail="original mid-battle party join";break;
    case 0x35:
        if(!s.scriptEnemyModel)throw Unsupported("Opcode 53 has not been reconstructed");
        require(p,5);out.next=p+5;require(out.next,1);
        if(s.scriptEnemyModel(s.selectedSlot,bytes_.sbe16(p+1),bytes_.u8(p+3),bytes_.u8(p+4)!=0))
            out.outcome=Outcome::yielded;
        out.detail="original enemy model replacement";break;
    case 0x38:
        if(!s.scriptPlayerModel)throw Unsupported("Opcode 56 has not been reconstructed");
        require(p,5);out.next=p+5;require(out.next,1);
        s.scriptPlayerModel(s.selectedSlot,bytes_.be16(p+1),bytes_.u8(p+3),bytes_.u8(p+4));
        out.detail="original player model replacement";break;
    case 0x32: case 0x33:
        if(!s.scriptShake)throw Unsupported("Opcode "+std::to_string(op)+" has not been reconstructed");
        if(op==0x32){require(p,4);s.scriptShake(true,bytes_.u8(p+1),bytes_.u8(p+2),bytes_.u8(p+3));out.next=p+4;}else s.scriptShake(false,0,0,0);
        out.detail="original battle background shake";break;
    case 0xf5: case 0xf6:
        if(op==0xf5?!s.scriptDamagePhase:!s.scriptApplyPhase)throw Unsupported("Opcode "+std::to_string(op)+" has not been reconstructed");
        if(op==0xf5)s.scriptDamagePhase();else s.scriptApplyPhase();out.outcome=Outcome::yielded;out.detail="native damage/apply phase yield";break;
    case 0x50: {
        // MOVE: u8 mode, s16 x, s16 y, u8 frames. Nothing for a non-actor selection or mode > 3.
        if(!s.scriptMove)throw Unsupported("Opcode 80 has not been reconstructed");
        require(p,7);const unsigned mode=bytes_.u8(p+1);
        if(std::uint32_t(s.selectedSlot)<13&&mode<=3)s.scriptMove(s.selectedSlot,mode,bytes_.sbe16(p+2),bytes_.sbe16(p+4),bytes_.u8(p+6));
        out.next=p+7;out.detail="original actor move";break;
    }
    case 0x52:
        s.pending |= 4; out.outcome=Outcome::yielded; out.detail="battle action wait requested"; break;
    case 0x53:
        if(!s.scriptPosition)throw Unsupported("Opcode 83 has not been reconstructed");
        require(p,6);out.next=p+6;require(out.next,1);
        if(std::uint32_t(s.selectedSlot)<13)
            s.scriptPosition(s.selectedSlot,bytes_.u8(p+1),bytes_.sbe16(p+2),bytes_.sbe16(p+4));
        out.detail="original actor base position";break;
    case 0x64: case 0x65: {
        int type=-1,id=-1;
        if(op==0x64) { require(p,4); type=bytes_.u8(p+1); id=bytes_.sbe16(p+2); out.next=p+4; }
        else {
            require(p,2); const auto count=bytes_.u8(p+1); require(p+2,std::size_t(count)*4);
            out.next=p+2+std::size_t(count)*4;
            if(count==0) break;
            if(!s.queueAction) throw Unsupported("BSC action selection requires an action queue service");
            unsigned sum=0;
            for(unsigned i=0;i<count;++i) sum+=bytes_.u8(p+2+4*i);
            int roll=int(randomBelow(s,sum));
            for(unsigned i=0;i<count;++i) {
                const auto q=p+2+4*i; roll-=bytes_.u8(q);
                // Preserve original <= cumulative boundary: even a zero first weight can win.
                if(roll<1) { type=bytes_.u8(q+1); id=bytes_.sbe16(q+2); break; }
            }
        }
        require(out.next,1);
        if(!s.queueAction) throw Unsupported("BSC action selection requires an action queue service");
        if(s.queueAction(type,id)) { s.actionQueued=true; out.outcome=Outcome::yielded; }
        out.detail="original action selection delegated to queue service"; break;
    }
    case 0xf3:
        require(out.next,1);
        if(!s.disableBattleAuto)throw Unsupported("AUTO_OFF requires the battle Auto button");
        s.disableBattleAuto();break;
    case 0xf0: case 0xf2:
        if(op==0xf2&&!s.escapePhaseOwned)throw Unsupported("Opcode 242 has not been reconstructed");
        require(out.next,1);
        s.schedulerTransition=std::array<std::int32_t,4>{op==0xf0?6:5,0,0,0};
        out.outcome=Outcome::transition;out.detail=op==0xf0?"phase 6: BattleScaduleEnd requested; scheduler not executed":"phase 5: BattleScaduleEscape requested";break;
    default: throw Unsupported("Opcode " + std::to_string(op) + " has not been reconstructed");
    }
    if (out.outcome!=Outcome::finished) require(out.next,1);
    pc_=out.next; finished_=out.outcome==Outcome::finished; return out;
}
}
