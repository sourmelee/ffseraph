#include "seraph.h"
#include <algorithm>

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
void releaseAbilitySlot(AbilitySlots& state,int position) {
    bounds(state);
    if(position<0 || unsigned(position)>=state.capacity)
        throw Unsupported("Ability cell outside the original active slots");
    const int value=state.cells[position];
    const int head=position+(value<0?value:0);
    if(head<0 || (value<0 && state.cells[head]<=0))
        throw Unsupported("Invalid ability continuation owner");
    state.cells[head]=0;
    for(unsigned tail=unsigned(head)+1;tail<state.capacity && state.cells[tail]<0;++tail)
        state.cells[tail]=0;
}
bool abilitySlotFits(const AbilitySlots& state,int position,int ability,const std::vector<PassiveRecord>& defs) {
    bounds(state);
    return std::int64_t(position)+cost(ability,defs)<=state.capacity;
}
int findUpperAbilitySlot(AbilitySlots& state,int position,int ability,const std::vector<PassiveRecord>& defs) {
    bounds(state);
    if(position<0 || unsigned(position)>=state.capacity)
        throw Unsupported("Ability cell outside the original active slots");
    const auto width=cost(ability,defs);
    const int old=state.cells[position];
    auto lifted=state;
    if(old)releaseAbilitySlot(lifted,position);
    int fit=-1;
    for(unsigned up=0;up<width;++up) {
        const int start=std::max(0,std::min(int(state.capacity)-1-int(up),position-int(up)));
        if(unsigned(start)+width<=state.capacity &&
           std::all_of(lifted.cells.begin()+start,lifted.cells.begin()+start+width,[](int id){return id==0;})) {
            fit=start;
            break;
        }
    }
    if(old>0)setAbilitySlot(lifted,position,old,defs);
    state=lifted;
    return fit;
}
bool setAbilitySlot(AbilitySlots& state,int position,int ability,const std::vector<PassiveRecord>& defs) {
    // SetMemberSlotAbility c:136050. Slot continuations are negative relative offsets.
    if(position<0 || ability<1) return false;
    bounds(state); auto width=cost(ability,defs);
    if(std::uint64_t(position)+width>state.capacity) return false;
    if(unsigned(position)>=state.capacity) throw Unsupported("Zero-cost write at capacity boundary");
    auto next=state;
    for(unsigned k=0;k<width;++k) {
        const int at=position+int(k);
        if(next.cells[at])releaseAbilitySlot(next,at);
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
