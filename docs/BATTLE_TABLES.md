# Native battle data tables (0.1.56)

Current0.1.76 executes actual TARGET2 and enemy Attack1 request, retaining4357
before ChrActionExec. See [current request scope](BATTLE_ACTION_REQUEST.md).
Earlier checkpoints below remain historical.

Current0.1.59: the same live definition tables now feed [native member derivation](BATTLE_MEMBERS.md).
21 actual New Game MEMBER_STATUS records are populated before the opening;174
job/equipment records pass, yielding battle2329/0/1708. Native actor initialization
remains pending. The0.1.56 empty-member status below is historical.

Item/magic/monster body loaders now compute complete0x60/0x58/0x50 native images
from their54/54/64-byte big-endian record bodies. All18 frozen ARM loader vectors
pass byte-for-byte, including item element/weakness duplication, signed stat
extension, magic's unnamed tail, monster drops/steal/equipment fields and
zero pointer/reserved prefixes at the contract's isolated body-loader scope.

## Authority

Frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96:
contract_ffseraph_battle_core.md dependency step2, battle_resolution.md section2,
the already pinned ffd/battle/actor.py body decoders and18 loader records in
battle_oracle_vectors.json. [Model pins](../reports/battle-state-source-manifest.json),
[complete audit](../reports/battle-tables-fixtures.json).
The read-only existing decompile's GameClass::LoadItemData/LoadMagicData/
LoadMonsterData verifies container sections and name/body advancement.
[Source ranges/hashes](../reports/battle-tables-source-manifest.json).
No new Android binary execution or battle reverse engineering.

## Persistent ownership and live integration

loadBattleTables reads boot section headers0x14/0x08/0x24. It follows signed
big-endian counts and unsigned text lengths, skips two item/magic strings and
one monster string, then decodes the gameplay body. Monster0xff markers retain
absent/unwritten slots, not fabricated zero monsters. Declared counts are kept
separate from populated entries. Every section is bounded; all three parse into
local owners before committing replacement tables. Unsupported negative counts
or item counts beyond original640 slots stop outside the validated contract.

FieldStoryRuntime owns BattlePersistentState for the full New Game lifetime.
Startup loads the actual boot_data.dat640 items,512 magic and645 monsters;
all actual slots are present. Existing partial equipment/category/monster readers
agree on every corresponding retail field. Formation150's enemy48 definition is
level2/HP43/EVA5/MDEF0. Maps and the encounter pause preserve table identity.
Member/command owners, rate/config scalars and shared RNG are not reset by this
load. Actual persistent MEMBER_STATUS initialization remains pending; the native
member map is empty and is explicitly tested as such at the battle boundary.

This is native gameplay-table loading plus the isolated body contract, not whole
LoadBootData verification or full localized name/description pointer ownership.
Names/descriptions are bounded and skipped in this gameplay owner. No BTLACT
actor is initialized and no battle routine is acknowledged to advance execution.

## Evidence and next dependency

18 complete original ARM output records pass in both the focused test and native
inventory, counted once there. Two grouped tests verify container/hole/failure
ownership and actual retail definitions. All41 Release CTest targets and existing
field/retail regressions pass. Battle2155/0/1882 (BSC2137 + loader18), all150 action
records pending; field920/0/3085 unchanged. State intake936 is separate and never
added to a unique combined total. [Reproduction](../reports/battle-tables-0.1.56.md).

The actual opening retains4274/Map300 before BattleSceneInit/InitBtl, with its
real Sol/member0 party and encounter intact. Next populate persistent New Game
MEMBER_STATUS, reconcile job/passive/equipment derivation and then actor setup
in the frozen dependency order. This is ordinary native implementation; no new
Opus semantic blocker has appeared. Return still requires event rebuild through
init_reload with no surviving old scripts.
