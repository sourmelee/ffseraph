#pragma once
#include "field_items.h"

namespace seraph {
struct FieldMagicList {
    std::vector<int> commands,spells,icons;
    std::vector<std::uint8_t> commandEnabled,selectable;
    int columns=2,cursor=0;
};
std::vector<bool> fieldMagicKnowledge(const BattlePersistentState&,const BattleMemberTables&,int member);
// Scoped to new Magic menus: include the original castable-spell final pass.
// Historical equipment/Items refresh contracts retain their previous semantics.
void refreshFieldMagicMember(BattlePersistentState&,const BattleMemberTables&,int member);
void fieldMagicCommands(FieldMagicList&,const BattlePersistentState&,const BattleMemberTables&,int member);
bool fieldMagicSelectable(ConstBattleImageView member,ConstBattleImageView spell,int id,bool field,bool teleport,bool freeMp=false);
// The MP a field spell takes: none with the player's boost.
inline int fieldMagicCost(const BattlePersistentState& g,ConstBattleImageView spell){return g.boosts.on(StoryBoosts::freeMagic)?0:spell.u8(0x19);}
void fieldMagicSpells(FieldMagicList&,const BattlePersistentState&,const BattleMemberTables&,int member,int command,const FieldItemInventory&,bool field=true,bool teleport=false);
std::string fieldMagicUnavailable(const BattlePersistentState&,int spell,bool teleportOwned=false);
}
