#pragma once
#include "field_actors.h"
namespace seraph {
struct FieldActorAppearance {int parent=0,image=0,palette=0,sequence=0;};
struct FieldActorAppearanceServices {
    std::function<FieldActorAppearance(int)> member,partyMember;
    std::function<std::array<int,2>(unsigned)> defaultImage;
    std::function<void(unsigned,int,int)> loadImage;
    std::function<void(unsigned)> resetCommand,bindAnimation;
};
unsigned changeFieldActorAppearance(FieldActors&,const FieldResources&,unsigned mode,unsigned mask,
    const std::array<std::int32_t,5>&,const FieldActorAppearanceServices&);
}
