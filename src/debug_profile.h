#pragma once
#include "field_story.h"

namespace seraph {
// An explicit desktop test preparation. It is never applied by an ordinary story load.
inline constexpr unsigned solNachtDebugProfile=1;
std::vector<int> debugPlayableJobs(const BattleMemberTables&,unsigned side);
void applySolNachtDebugProfile(FieldStoryRuntime&);
// Separate recorded lab loadout; the original profile and real slots stay exact.
void applyDragoonDebugLoadout(FieldStoryRuntime&);
void applyMemorandomDebugLoadout(FieldStoryRuntime&);
void labelDebugMenuCatalog(FieldMenu&);
}
