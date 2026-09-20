#include "seraph.h"

namespace seraph {
namespace {
unsigned cost(int id,const std::vector<PassiveRecord>& definitions) {
    if(id<0 || std::size_t(id)>=definitions.size() || id>32767)
        throw Unsupported("Ability slot ID outside original signed-word table");
    return definitions[id].body[0];
}
void bounds(const AbilitySlots& s) {
    if(s.capacity>s.cells.size()) throw Unsupported("Ability capacity exceeds recovered six cells");
}
}
bool setAbilitySlot(AbilitySlots& state,int position,int ability,const std::vector<PassiveRecord>& defs) {
    // SetMemberSlotAbility c:136050. Slot continuations are negative relative offsets.
    if(position<0 || ability<1) return false;
    bounds(state); auto width=cost(ability,defs);
    if(std::uint64_t(position)+width>state.capacity) return false;
    if(unsigned(position)>=state.capacity) throw Unsupported("Zero-cost write at capacity boundary");
    auto next=state;
    for(unsigned k=0;k<width;++k) {
        int at=position+int(k); int value=next.cells[at];
        if(!value) continue;
        int head=value<0 ? at+value : at;
        if(head<0 || unsigned(head)>=state.capacity || next.cells[head]<=0)
            throw Unsupported("Invalid ability continuation owner");
        next.cells[head]=0;
        for(unsigned tail=unsigned(head)+1;tail<state.capacity && next.cells[tail]<0;++tail)
            next.cells[tail]=0;
    }
    next.cells[position]=std::int16_t(ability);
    for(unsigned k=1;k<width;++k) next.cells[position+k]=-std::int16_t(k);
    state=next; return true;
}
bool addAbilitySlot(AbilitySlots& state,int ability,const std::vector<PassiveRecord>& defs) {
    // AddMemberSlotAbility c:140258: first EMPTY HEAD that fits, not first free span.
    bounds(state);
    if(!state.capacity) return false;
    for(unsigned at=0;at<state.capacity;++at) {
        if(state.cells[at]!=0) continue;
        auto width=cost(ability,defs);
        if(at+width>state.capacity) continue;
        if(ability<1) return true; // original zero-ID no-op success after finding space
        return setAbilitySlot(state,int(at),ability,defs);
    }
    return false;
}
}
