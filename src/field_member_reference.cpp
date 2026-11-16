#include "field_member_reference.h"
#include <algorithm>

namespace seraph {
std::int32_t fieldMemberReference(FieldMemberReferences& owner,int id,int type,std::int32_t i) {
    const auto invalid=[&] {++owner.diagnostics;return 0;};
    if(type==5) {
        if(i>127) return 0; // Original IsAbilityLearn returns before reading either bag.
        if(i<0) throw Unsupported("Negative ability reference aliases unowned game memory");
        if(!owner.sharedAbilities) throw Unsupported("Member ability reference requires active shared ability owner");
        const unsigned bit=1U<<(i&7),byte=unsigned(i)>>3;
        if(owner.sharedAbilities()[byte]&bit) return 1;
        if(id<0 || id>=24) throw Unsupported("Ability reference aliases unowned member memory");
        if(!owner.member) throw Unsupported("Member reference requires persistent member owner");
        return int((owner.member(id).view().u8(0x9c+byte)&bit)!=0);
    }
    const bool valid=(type==0 && (i==0 || i==1)) || (type==1 && i>=0 && i<=2) ||
        (type==2 && i>=0 && i<=16) || type==3 || (type==4 && i>=0 && i<=4) ||
        (type==6 && (i==0 || i==1)) || (type==7 && i>=0 && i<=4);
    if(!valid || id<0 || id>=24) return invalid();
    if(type==0 && i==1) return 0;
    if(type==6 && i==0) {
        if(!owner.party) throw Unsupported("Member position reference requires active party owner");
        const auto party=owner.party();const auto pos=std::find(party.begin(),party.end(),id);
        return pos==party.end()?-1:int(pos-party.begin());
    }
    if(!owner.member) throw Unsupported("Member reference requires persistent member owner");
    const auto v=owner.member(id).view();
    switch(type) {
    case 0:return v.i8(0x30);
    case 1:{const unsigned job=v.u8(0x34);return i==1?int(job):i==0?v.i8(0xc4+job):v.i16(0xec+2*job);}
    case 2:{static constexpr unsigned offsets[]={0,0x1f0,0x1f4,0x118,0x11c,0x20c,0x210,0x214,0x218,0x21c,0x220,0x1f8,0x200,0x208,0x204,0x1fc,0x120};
        return i==0?int(v.i8(0x114))+1:v.i32(offsets[i]);}
    case 3:{const auto offset=0x304LL+2LL*i;
        if(offset<0 || offset+2>MemberStatusImage::size) throw Unsupported("Member magic reference aliases outside owned status image");
        return v.i16(std::size_t(offset));}
    case 4:return v.i16(0x4e +2*i);
    case 6:return v.i32(0x134);
    case 7:return int((v.u32(0x58)>>i)&1);
    default:throw std::logic_error("Unreachable member reference");
    }
}
std::int32_t fieldItemReference(FieldItemReferences& owner,int id,int type,std::int32_t i) {
    // Original GetItemData runs before the switch. Refuse invalid/null records.
    if(id<0 || id>=640 || !owner.item) throw Unsupported("Item reference requires actual item record owner");
    const auto v=owner.item(id).view();
    switch(type) {
    case 0:if(i==0) return id;if(i==1) return 0;break;
    case 1:return v.u8(0x10); // Index is ignored in these original branches.
    case 2:if(i==0) return v.u8(0x18);if(i==1) return v.i32(0x14);if(i==2) return v.u8(0x31);break;
    case 4:if(i>=0 && i<4) return v.u8(0x28+i);break;
    case 5:if(i>=0 && i<=8) return v.i16(0x38+2*i);break;
    case 6:return v.i32(0x5c);
    }
    ++owner.diagnostics;return 0;
}
}
