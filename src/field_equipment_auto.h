#pragma once
#include "field_equipment.h"

namespace seraph {
// Original IsEquipTakeOffAll tests capacity even for locked slots, with the
// special two-identical-hands threshold. It does not promise every slot moves.
bool canRemoveAllFieldEquipment(const BattlePersistentState&,const FieldItemInventory&,int member);
// These return true on native success. EquipTakeOffAll's original scalar result
// is inverted (0 done,1 refused). Missing party/refresh owners retain a PC guard.
bool removeAllFieldEquipment(FieldItemServices&,int partyPosition);
bool optimizeFieldEquipment(FieldItemServices&,const BattleMemberTables&,int member);
}
