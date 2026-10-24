#include "field_actor_appearance.h"
#include <algorithm>
namespace seraph {
namespace {
using A=FieldActor;
const FieldCharacterImage& image(const FieldResources& r,const FieldActor& a){
    const int index=a[A::image];if(index<0||std::size_t(index)>=r.characters().size())throw Unsupported("Actor appearance requires an owned image-info slot");return r.characters()[index];
}
}
unsigned changeFieldActorAppearance(FieldActors& actors,const FieldResources& resources,unsigned mode,unsigned mask,
    const std::array<std::int32_t,5>& values,const FieldActorAppearanceServices& services){
    const auto slot=actors.find(values[0]);if(!slot)throw Unsupported("Actor appearance target is not owned: "+std::to_string(values[0]));
    auto& a=actors.at(*slot);FieldActorAppearance next;
    if(mode==0)next={values[1],values[2],values[3],values[4]};
    else if(mode==1||mode==2){const auto& owner=mode==1?services.member:services.partyMember;if(!owner)throw Unsupported("Actor appearance requires its persistent member source");next=owner(values[1]);next.sequence=a[A::anime];}
    else if(mode==3){const auto source=actors.find(values[1]);if(!source)throw Unsupported("Actor appearance source is not owned: "+std::to_string(values[1]));const auto& from=actors.at(*source);const auto& info=image(resources,from);next={from[A::header40],info.image,info.palette,from[A::anime]};}
    // Unknown source modes retain the original zero tuple before applying masks.
    const auto& old=image(resources,a);
    if(!(mask&1))next.parent=a[A::header40];if(!(mask&2))next.image=old.image;
    if(!(mask&4))next.palette=old.palette;if(!(mask&8))next.sequence=a[A::anime];
    if(!services.loadImage||!services.resetCommand||!services.bindAnimation||!services.defaultImage)throw Unsupported("Actor appearance requires image, command, animation and default owners");
    services.loadImage(unsigned(*slot),next.image,next.palette);
    services.resetCommand(unsigned(*slot)); // Original0x90 occurs before replacing parent/sequence.
    a[A::header40]=next.parent;a[A::anime]=next.sequence;
    const int offset=std::max(fieldCalculate(next.sequence,2,1),0)%4;
    a[A::animeBase]=fieldCalculate(next.sequence,2,offset);a[A::look]=a[A::previousLook]=offset;
    services.bindAnimation(unsigned(*slot));
    const auto expected=services.defaultImage(unsigned(*slot));const auto& current=image(resources,a);
    const auto flags=std::uint32_t(a[A::flags]);a[A::flags]=std::int32_t(current.image==expected[0]&&current.palette==expected[1]?flags&~0x8000U:flags|0x8000U);
    return unsigned(*slot);
}
}
