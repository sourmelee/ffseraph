#include "field_party_ops.h"
#include <algorithm>

namespace seraph {
void fieldFullHeal(const FieldPartyMembers& party,int character) {
    if(!party.ids || !party.member) throw Unsupported("FullHeal requires current party and persistent member ownership");
    const auto heal=[&](unsigned slot) {
        auto* member=party.member(slot);if(!member) return;
        auto v=member->view();
        // MoveScript 0x13: repair conditions first, then absolute SetMemberHp/Mp.
        // The cleared Stone/KO bits make the setters' early guards inapplicable.
        v.put32(0x120,v.u32(0x120)&0xffffdf02U);
        if(v.i32(0x118)==0) v.put32(0x118,1);
        v.put32(0x118,std::min(9999,v.i32(0x1f0)));
        v.put32(0x11c,std::min(999,v.i32(0x1f4)));
    };
    if(character==-1) {for(unsigned slot=0;slot<8;++slot) heal(slot);return;}
    const auto ids=party.ids();
    const auto found=std::find(ids.begin(),ids.end(),character);
    if(found!=ids.end()) heal(unsigned(found-ids.begin()));
}
}
