#pragma once
#include "field_story.h"

namespace seraph {
struct NativeSaveState;
// An explicit desktop test preparation. It is never applied by an ordinary story load.
inline constexpr unsigned solNachtDebugProfile=1;
std::vector<int> debugPlayableJobs(const BattleMemberTables&,unsigned side);
void applySolNachtDebugProfile(FieldStoryRuntime&);
// Separate recorded lab loadout; the original profile and real slots stay exact.
void applyDragoonDebugLoadout(FieldStoryRuntime&);
void applyMemorandomDebugLoadout(FieldStoryRuntime&);
void labelDebugMenuCatalog(FieldMenu&);
inline constexpr unsigned scenarioDebugProfile=4;
struct DebugScenario {
    int gil=-1,item=0,quantity=1,seed=-1;
    int partySlot=1,member=-2; // -2 preserves the slot, -1 clears it.
    int unlock=0,heal=0;
    int flagBank=1,flagIndex=-1,flagValue=1;
    int map=-1,x=0,y=0,direction=0;
    int formation=-1,background=4;
};
NativeSaveState prepareDebugScenario(const FieldStoryRuntime&,NativeSaveState,const DebugScenario&);
}
