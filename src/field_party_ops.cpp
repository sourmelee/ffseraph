#include "field_party_ops.h"
#include <algorithm>

namespace seraph {
namespace {
void setMemberCondition(MemberStatusImage* member,std::uint32_t mask,bool set,bool repair) {
    if(!member)return;
    auto v=member->view();
    auto status=set?(v.u32(0x120)|mask):(v.u32(0x120)&~mask);
    if(repair) {
        if(status&0xc0U) {
            status&=0xffffdfc2U;
            if(status&0x80U)v.put32(0x118,0);
        } else if(v.i32(0x118)==0)v.put32(0x118,1);
    }
    v.put32(0x120,status);
}
}

void fieldPartyCondition(const FieldPartyMembers& party,unsigned flags,int character,std::uint32_t mask) {
    if(!party.ids || !party.member)throw Unsupported("Member condition requires current party and persistent member ownership");
    const bool set=flags&4U,repair=flags&8U;
    if(flags&1U) {
        // Resolve every persistent owner before writing any slot, so a failed
        // lookup leaves this instruction safe to retry.
        std::array<MemberStatusImage*,8> members{};
        for(unsigned slot=0;slot<members.size();++slot)members[slot]=party.member(slot);
        for(auto* member:members)setMemberCondition(member,mask,set,repair);
    } else if(character!=-1) {
        const auto ids=party.ids();
        const auto found=std::find(ids.begin(),ids.end(),character);
        if(found!=ids.end())setMemberCondition(party.member(unsigned(found-ids.begin())),mask,set,repair);
    }
}

void fieldPartyVital(const FieldPartyMembers& party,bool magicPoints,unsigned flags,int character,std::int32_t value) {
    if(!party.ids || !party.member)throw Unsupported("Member HP/MP requires current party and persistent member ownership");
    const bool absolute=flags&2U;
    const auto apply=[&](MemberStatusImage* member) {
        if(!member)return;
        auto v=member->view();const auto status=v.u32(0x120);
        const unsigned at=magicPoints?0x11cU:0x118U;
        // Relative values wrap as the original 32-bit add does.
        const auto wanted=absolute?value:std::int32_t(std::uint32_t(v.i32(at))+std::uint32_t(value));
        if(magicPoints) {
            if(status&0xc0U)return; // SetMemberMp: not for Stone or KO.
            v.put32(at,std::uint32_t(std::min(std::max<int>(wanted,0),v.i32(0x1f4))));
            return;
        }
        if(status&0x40U)return; // SetMemberHp: not for Stone.
        const int hp=std::min(std::max<int>(wanted,(status&0x80U)?0:1),v.i32(0x1f0));
        v.put32(at,std::uint32_t(hp));
        if(hp>0&&(status&0x80U))v.put32(0x120,status&0xffffff7fU);
    };
    if(flags&1U) {
        std::array<MemberStatusImage*,8> members{};
        for(unsigned slot=0;slot<members.size();++slot)members[slot]=party.member(slot);
        for(auto* member:members)apply(member);
    } else if(character!=-1) {
        const auto ids=party.ids();
        const auto found=std::find(ids.begin(),ids.end(),character);
        if(found!=ids.end())apply(party.member(unsigned(found-ids.begin())));
    }
}

namespace {
void partyMemberAway(FieldPartyTable& party) {
    // PartyMemberAway: any KO / Stone member in the lineup revives all of them (0 HP -> 1).
    auto& slots=party.slots();bool repair=false;
    for(const int id:slots) if(id!=-1) if(const auto* member=party.member(id)) repair|=(member->view().u32(0x120)&0xc0)!=0;
    if(repair) for(const int id:slots) if(id!=-1)setMemberCondition(party.member(id),0xc0U,false,true);
}
}
void fieldSetPartyMember(FieldPartyTable& party,int slot,int id,int row) {
    if(!party.slots || !party.member || !party.setControlMember)
        throw Unsupported("Party mutation requires persistent table/member/control ownership");
    auto& slots=party.slots();
    if(slot<0 || slot>=8 || (id!=-1 && std::find(slots.begin(),slots.end(),id)!=slots.end()))return;
    auto* member=id==-1?nullptr:party.member(id);
    slots[unsigned(slot)]=id;if(member)member->view().put32(0x134,row);
    const auto first=std::find_if(slots.begin(),slots.end(),[](int c){return c!=-1;});
    const int control=first==slots.end()?0:int(first-slots.begin());
    if(slot<=control)party.setControlMember(control);
}
void fieldSwapPartyMember(FieldPartyTable& party,int first,int second) {
    if(first<0 || first>=8 || second<0 || second>=8)return;
    if(!party.slots || !party.member || !party.setControlMember)
        throw Unsupported("Party swap requires persistent table/member/control ownership");
    auto& slots=party.slots();const int a=slots[unsigned(first)],b=slots[unsigned(second)];
    if(a!=-1)party.member(a);if(b!=-1)party.member(b); // Validate both incoming owners first.
    fieldSetPartyMember(party,first,-1,0);fieldSetPartyMember(party,second,-1,0);
    fieldSetPartyMember(party,first,b,0);fieldSetPartyMember(party,second,a,0);
}
void fieldPartyMember(FieldPartyTable& party,unsigned flags,const std::array<std::int32_t,4>& operands) {
    if(!party.slots || !party.member || !party.setControlMember)
        throw Unsupported("Party mutation requires persistent table/member/control ownership");
    auto& slots=party.slots();
    const auto position=[&](int id) {
        if(id==-1) return -1;
        const auto it=std::find(slots.begin(),slots.end(),id);return it==slots.end()?-1:int(it-slots.begin());
    };
    const auto empty=[&] {const auto it=std::find(slots.begin(),slots.end(),-1);return it==slots.end()?-1:int(it-slots.begin());};
    const auto set=[&](int slot,int id,int value) {
        fieldSetPartyMember(party,slot,id,value);
    };
    const int character=operands[0],on=operands[1];int value=operands[2],slot=operands[3];
    if(!(flags&1)) {
        if(std::uint32_t(character)<24) {const auto* member=party.member(character);value=member?member->view().i32(0x134):0;}
        else {++party.diagnostics;value=0;}
    }
    if(flags&2) {
        if(slot<0 || slot>=8) throw Unsupported("Party operation explicit slot outside original eight slots");
        if(!(flags&4) && slots[unsigned(slot)]!=-1) slot=empty();
    } else {slot=position(character);if(slot==-1) slot=empty();}
    if(on==0) set(position(character),-1,0);else set(slot,character,value);
    // PartyMemberAway runs even after a no-op. The control callback above sees
    // the new lineup before this repair; only the current side participates.
    partyMemberAway(party);
}
void fieldPartyLineup(FieldPartyTable& party,const std::array<std::int32_t,10>& pairs) {
    // FieldClass event op 0x17 (libjniproxy.so_new.c:139860..140045).
    if(!party.slots || !party.member || !party.setControlMember)
        throw Unsupported("Party lineup requires persistent table/member/control ownership");
    for(int slot=0;slot<8;++slot)fieldSetPartyMember(party,slot,-1,0);
    for(int slot=0;slot<5;++slot)fieldSetPartyMember(party,slot,pairs[unsigned(2*slot)],pairs[unsigned(2*slot+1)]);
    partyMemberAway(party);
}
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
