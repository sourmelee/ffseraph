#include "seraph.h"
#include <algorithm>
#include <limits>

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
    case 8:
        if (b == std::numeric_limits<std::int32_t>::min())
            throw Unsupported("MATH_ABS(INT_MIN) needs instruction-level verification");
        return b < 0 ? -b : b;
    default: throw Unsupported("Unknown arithmetic operator " + std::to_string(op));
    }
}
bool compare(unsigned op, std::int32_t a, std::int32_t b) {
    switch (op) {
    case 0: return a==b; case 1: return a!=b;
    case 2: return a<b; case 3: return a<=b;
    case 4: return a>b; case 5: return a>=b;
    default: throw Unsupported("Unknown comparison " + std::to_string(op));
    }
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
std::int32_t ScriptMachine::value(State& s, unsigned type, std::uint32_t key) const {
    if (type==0) return signed32(key);
    if (type==2) {
        if(!s.rosterKnown) throw Unsupported("Actor parameter read requires an explicit roster");
        if(s.selectedSlot<0 || s.selectedSlot>=13) return 0; // BSC_GetValue invalid-selection guard
        for(const auto& actor:s.actors) if(actor.slot==s.selectedSlot) return actorParameter(actor,key);
        throw Unsupported("Selected actor slot has not been reconstructed");
    }
    if (type==3) {
        if (key>=s.variables.size()) throw std::runtime_error("Battle variable index out of bounds");
        return s.variables[key];
    }
    throw Unsupported("BSC_GetValue type " + std::to_string(type) + " key " + std::to_string(key));
}
int ScriptMachine::findActor(const State& s, unsigned kind, int id) const {
    if (!s.rosterKnown) throw Unsupported("Actor lookup requires an explicit roster fixture");
    if (kind>2) throw Unsupported("Actor lookup kind " + std::to_string(kind));
    for (const auto& a:s.actors) {
        if (kind==0 ? a.slot==s.ownerSlot : a.active && a.side==int(kind) && a.contentId==id)
            return a.slot;
    }
    return -1;
}
Step ScriptMachine::step(State& s) {
    if (finished_) throw std::runtime_error("Cannot step a completed script");
    if(s.schedulerTransition) throw Unsupported("Battle phase transition requires the original scheduler");
    if (s.pending) throw Unsupported("Pending battle wait requires the original scheduler");
    require(pc_,1);
    const auto p=pc_; auto op=bytes_.u8(p);
    Step out{p,p+1,op,Outcome::running,{}};
    // Citations and supported scope: docs/BATTLE_SCRIPT.md.
    switch(op) {
    case 0: case 0xff:
        // Only mode-100 frames supported. Other modes have ATB/death side effects.
        out.outcome=Outcome::finished; out.detail="mode-100 frame finished"; break;
    case 1:
        out.next=branch(p+1); out.detail="relative branch"; break;
    case 2:
        require(p,2); out.next=p+2;
        s.waitAmount=std::max(s.waitAmount,int(bytes_.u8(p+1))); s.pending |= 2;
        out.outcome=Outcome::yielded; out.detail="battle wait requested; duration unit unresolved"; break;
    case 7: {
        require(p,5); auto kind=bytes_.u8(p+1); auto key=bytes_.be16(p+2); auto action=bytes_.u8(p+4);
        if (action>2) throw Unsupported("Unknown flag operation");
        bool old;
        if(kind==2) {
            if(key>=s.flags.size()) throw std::runtime_error("Flag index out of bounds");
            old=s.flags[key]!=0;
        } else if(kind==5 && (key&0xf000)==0x1000) {
            if(!s.controlFlags) throw Unsupported("Battle control flags are not initialized");
            old=(*s.controlFlags & (1U<<(key&31)))!=0;
        } else throw Unsupported("BSC flag bank " + std::to_string(kind) + " key " + std::to_string(key));
        bool next=action==0 ? true : action==1 ? false : !old;
        out.next=p+5; require(out.next,1);
        if(kind==2) s.flags[key]=next;
        else {
            auto mask=1U<<(key&31);
            *s.controlFlags=next ? *s.controlFlags|mask : *s.controlFlags&~mask;
        }
        out.detail="flag bank=" + std::to_string(kind) + " key=" + std::to_string(key) + " value=" + std::to_string(next); break;
    }
    case 8: {
        require(p,12); auto dstType=bytes_.u8(p+1); auto dst=bytes_.be32(p+2);
        auto operation=bytes_.u8(p+6); auto srcType=bytes_.u8(p+7); auto src=bytes_.be32(p+8);
        if (dstType!=3) throw Unsupported("BSC_SetValue type " + std::to_string(dstType));
        auto a=value(s,dstType,dst), b=value(s,srcType,src);
        auto result=calculate(operation,a,b); s.variables[dst]=result;
        out.next=p+12; out.detail="battle variable " + std::to_string(dst) + " = " + std::to_string(result); break;
    }
    case 9: {
        require(p,2); auto kind=bytes_.u8(p+1); bool passed; std::size_t operand;
        if (kind==1) {
            require(p,15); auto a=value(s,bytes_.u8(p+2),bytes_.be32(p+3));
            auto b=value(s,bytes_.u8(p+8),bytes_.be32(p+9));
            passed=compare(bytes_.u8(p+7),a,b); operand=p+13;
        } else if (kind==4) {
            require(p,8); int id=bytes_.sbe16(p+4);
            if (bytes_.u8(p+3)) id=value(s,3,std::uint32_t(id));
            auto slot=findActor(s,bytes_.u8(p+2),id);
            passed=false;
            for (const auto& actor:s.actors) if (actor.slot==slot) passed=actor.active;
            operand=p+6;
        } else throw Unsupported("Battle condition subtype " + std::to_string(kind));
        out.next=passed ? operand+2 : branch(operand);
        out.detail=passed ? "condition true: fall through" : "condition false: branch"; break;
    }
    case 0xb: {
        require(p,5); int id=bytes_.sbe16(p+3);
        if(bytes_.u8(p+2)) id=value(s,3,std::uint32_t(id));
        s.selectedSlot=findActor(s,bytes_.u8(p+1),id);
        out.next=p+5; out.detail="selected actor slot " + std::to_string(s.selectedSlot); break;
    }
    case 0x51: require(p,4); out.next=p+4; out.detail="original handler advances four bytes"; break;
    case 0x52:
        s.pending |= 4; out.outcome=Outcome::yielded; out.detail="battle action wait requested"; break;
    case 0xf0:
        // BattleScriptExec c:70458: writes four consecutive words {6,0,0,0}.
        // BattleScadule case 6 calls BattleScaduleEnd; transition is NOT a victory.
        require(out.next,1);
        s.schedulerTransition=std::array<std::int32_t,4>{6,0,0,0};
        out.outcome=Outcome::transition; out.detail="phase 6: BattleScaduleEnd requested; scheduler not executed"; break;
    default: throw Unsupported("Opcode " + std::to_string(op) + " has not been reconstructed");
    }
    if (out.outcome!=Outcome::finished) require(out.next,1);
    pc_=out.next; finished_=out.outcome==Outcome::finished; return out;
}
}
