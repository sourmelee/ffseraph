#pragma once
#include "battle_state.h"
namespace seraph {
// FFOracle actor.py body decoders. These create gameplay data images, not actors.
BattleItemImage decodeBattleItem(const Bytes& body);
BattleMagicImage decodeBattleMagic(const Bytes& body);
BattleMonsterImage decodeBattleMonster(const Bytes& body);
BattleCommandImage decodeBattleCommand(const Bytes& body);
// Original boot sections: command +0x10, item +0x14, magic +0x08, monster +0x24.
// Commit table ownership only after every requested section validates. Missing
// monster records stay absent; an unwritten allocator slot is not a zero monster.
void loadBattleTables(BattlePersistentState&,const Bytes& boot);
}
