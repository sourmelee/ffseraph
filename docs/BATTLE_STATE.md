# Native battle state and RNG (0.1.55)

Current0.1.64 creates actual enemy48/actor5 with count7e00=1; player count7dfc=1
stays intact. Same scene/BC/monster/persistent ownership,0 battle RNG draws,
retained before InitBtlStatus. [Enemy ownership](BATTLE_ENEMY_SETUP.md).
Battle2,405/0/1,632 and field920/0/3,085 remain unchanged.

Historical0.1.63 completes Sol's real model/palette/equipment tail on the same
state. Player count7dfc is1; enemy count7e00 is0 before SetBtlEnemyParam.
No battle RNG draws occur. Field and persistent owners remain stable on retry.
Battle2,405/0/1,632 and field920/0/3,085 are unchanged. [Scope](BATTLE_PLAYER_MODELS.md).

Historical0.1.62 uses the same native state/RNG to execute the actual InitBtl
work/timing and Sol numeric/command prefixes. Battle Random now borrows the
live field runtime's seeded GetRand provider; no draws occur before the model
boundary. Actor0 is present with object31, while completion count remains0.
Battle2,405/0/1,632; field920/0/3,085 unchanged. [Scope](BATTLE_INIT.md).

Historical 0.1.61 completes [native battle scene ownership](BATTLE_SCENE.md) and
retains 4274 / Map 300 before the first BattleScene frame / InitBtl. All present
actor bytes remain zero; battle/field vector counts are unchanged. Shared field
textures are released and the actual stop image is captured before release.
Scene source/ownership tests remain separate from ARM conformance.

Historical 0.1.60: [native actor services](BATTLE_ACTORS.md) close 16 original ARM
query/weapon records: battle 2,345 / 0 / 1,692; all 150 actions pending. The real
opening executes BattleSceneInit's numeric actor/queue prefix and retains before
InitEffectWork(0x23) at 4274 / Map 300. All present bytes are zero; InitBtl has
not run. Model/source projections are separate from ARM inventory.

Historical 0.1.59: [real persistent member initialization](BATTLE_MEMBERS.md) populates
21 records from the actual New Game and closes174 native job/equipment records.
Battle2329/0/1708; all150 actions pending. Table/member ownership is live;
BTLACT views still do not imply initialized actors. The retained opening is
4274/Map300 before InitBtl. The state intake936 remains separate transport evidence.

Historical0.1.56: [native body loaders](BATTLE_TABLES.md) compute18 complete ARM
outputs and connect actual item/magic/monster definitions to New Game's
BattlePersistentState. Member images and battle actors remain uninitialized.
The state intake936 below still measures transport only; the18 loader execution
passes are counted once in the battle inventory2155/0/1882. The0.1.55 scope and
checks below are historical foundation evidence. [Validation](../reports/battle-tables-0.1.56.md).

This closes step1 of the frozen battle-core implementation handoff: native
byte images and random-input transport. It does not execute InitBtl or resolve
a battle routine. The actual opening still retains4274/Map300 before
BattleSceneInit/InitBtl, after game mode4 is applied.

## Authority

FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96, the existing
contract_ffseraph_battle_core.md and battle_resolution.md section2, plus
ffd/battle/actor.py, vectors.py and commands.py from that committed checkpoint.
[Model manifest](../reports/battle-state-source-manifest.json) records the
additive three-file intake. Existing contracts and fixture bytes remain pinned
by [the complete audit](../reports/battle-state-fixtures.json). No Android
binary execution or new semantic research was performed for this milestone.

## Native ownership

BattleState owns the same0x8bc8-byte BattleClass word image used by
BattleEncounter. Actor views select the thirteen0x840-byte BTLACT regions at
0x1a8+slot*0x840. They neither allocate replacement actors nor initialize them.
Unaligned little-endian byte, halfword, word and doubleword reads/writes preserve
all surrounding bytes; signed reads and masked writes preserve original bit
patterns. Views reject accesses outside their own region before mutation.
The field handover's Auto toggle now reads/writes its actual byte0x6e35 in
this owner. Copying an encounter copies its image; views acquired from the copy
refer to that copy.

The original overlapping TARGET_SAVE/hook bytes are ordinary aliases of one
image, including word112 at0x8b8c. There is no separate cached flag value.
Portable actor handles encode slot+1, zero for null, and signed pseudo targets
-6..-2. They are not ARM addresses or host pointers.

MemberStatusImage is0x4c4 bytes. Item/magic/monster/command images are0x60/0x58/
0x50/0x30 bytes. BattlePersistentState provides separate persistent member/table
ownership and the shared random source, with named config/reward-rate scalars at
the documented GameClass offsets. This state is not yet populated or connected
by New Game; default allocation is not original ReadStartData initialization.
The existing native BSC VM remains intact. Binding it to these images is a later
contract step.

BattleRandom implements Rand(n): zero returns without drawing, otherwise mask
GetRand to31 bits and reduce modulo abs(n), including INT_MIN without signed
overflow. A production caller must supply its GetRand source; missing ownership
stops explicitly. Fixture injection reproduces FFOracle's specified zero
extension after its finite stream and records draws. Production does not inherit
that fallback. This does not claim recovery of the exact bionic generator or
replace the field runtime's current random provider.

## Evidence and limits

The test-only FOV adapter decodes/re-encodes all894 routine states, covering every
family in battle_oracle_vectors.json, using the native images. It checks actor
and member byte runs, tables, side modifiers, battlefield values, scalars,
target/command/menu lists, hooks, pending slots, drops, frame sequences and scene
state. Fixture-only object/callee metadata stays separate from gameplay owners.
The schema's member-per-actor images are not interpreted as an actual save roster.
It also checks24 equipment inputs and18 original loader output images:936
decoded records in total. No loader/equipment/routine output is computed here.

Three grouped tests cover shared-owner writes, adjacent-byte preservation,
signed widths, bounds and failed-write atomicity, Auto/TARGET_SAVE aliases,
portable handles and injected/production RNG behavior. Stream checks on each
routine input verify transport, not the routine's random draw sites/order.
No gameplay vector moves from pending to passing. All150 action vectors remain
pending. [Validation and reproduction](../reports/battle-state-0.1.55.md).

Historical next step0.1.55: implement persistent New Game MEMBER_STATUS initialization, table loaders
and actor derivation from the same frozen contracts. Reuse the existing
SetJobStatus/passive/ability work where conformant. Then complete InitBtl's
dependencies before resuming the retained live request. These are ordinary native
implementation tasks; no Opus blocker has been identified. Battle return must
still execute init_reload and rebuild all events without surviving old scripts.
