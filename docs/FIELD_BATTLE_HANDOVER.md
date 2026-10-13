# Live field-to-battle handover

Current0.1.82: the original opening encounter150 reaches EndBattle at5302/Map300.
Party HP/MP/status are saved, battle images disposed and game mode3 requested.
Retain after PaletteSync before same-frame ChangeMainFunc/BattleSceneEnd/
FieldSceneInit. The field has not been re-entered. Next consume existing
ModeBattlePause and0x10003 reload; the old field event root must be rebuilt,
never resumed. [Ending ownership](BATTLE_END.md),
[validation](../reports/battle-end-0.1.82.md).

Historical0.1.56: actual640 item/512 magic/645 monster definitions are owned by the
live New Game runtime; enemy48 is level2/HP43. Table identity and existing field
owners survive4274 boundary retries. Persistent member/actor initialization and
BattleSceneInit/InitBtl remain pending; no completed battle or reload.
[Tables](BATTLE_TABLES.md), [validation](../reports/battle-tables-0.1.56.md).

Historical0.1.55: [native BattleState](BATTLE_STATE.md) supplies checked views of this
same owner; Auto reads/writes BC+0x6e35. All handover contracts remain green.
The live boundary is still4274 before BattleSceneInit/InitBtl. Persistent member
initialization/derivation is the next implementation dependency; no replacement
party or scene is created. [Validation](../reports/battle-state-0.1.55.md).

The real opening executes op0x50 at4238/Map300/common257/block11/payload406.
Its original packet5001000001000101000201000301000401000501000600 resolves
150,0,0,2,31,18,2. The extra trailing byte remains in the source record.
This is the same live New Game path, active party member0/Sol and Map300 generation9.

## Authority and scope

Frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96:
contract_battle_handover.md, battle_resolution.md section8.20, ffd/field/handover.py,
field_handover_vectors.json. Existing event-VM scheduler handoff supplies wait7,
extra=1, root parameters and scene-change record handling. Additional committed
effects.md specifies category1 event-layer colours/values as presentation only.
[Hashes and sources](../reports/battle-handover-fixtures.json).

## Native encounter ownership

Seven signed operands/nonzero bank2 indirection feed the original ten-word work
area; its remaining words clear. BattleEncounter owns the BattleClass word image
touched by ScriptEncount and retained result0x7dec. Drop data0x7e04..0x7e0c and
0x7e2c..0x7e7c clear. Formation/background/variant/BGM, encounter/start flags and
0x7dd8/0x7ddc execute the pinned rules; unrelated words/results survive.
Descriptor byte indices read the contiguous variable storage, including aliases
past bank0 into work. GetReferenceBattle supports types0..3 and diagnostics.

LoadFormation uses the actual form.bin bank from variable5:0. BufferControl
load/get/release order is represented by native resource callbacks. Missing
record0 preserves old script/Auto/party ownership while clearing the eight enemy
entries. Record byte0 disables Auto; the former Formation.noEscape label was
wrong. Escape permission comes from operand6 bit0. All enemy records are consumed,
first eight retained, with signed positions/script. Optional party entries use
the actual party count; unspecified column1 remains unknown unless an allocator
supplies its contents. Unsafe out-of-party writes stop explicitly before commit.

The actual battle has encounter flags10 (defeat allowed plus lost-return), start
flags26 (forced initiative2, lost-return, escape forbidden), BGM31, background0/
variant0, Auto off, script1000, enemy48 at140,116/flags0, no party override.
The separate lost-return bit comes from actual bank0:13=1 saved by common257.
Sol's active party and inventory/wallet owners remain authoritative; no BTLACT
stats or substitute member have been fabricated.

Op0x50 commits wait-kind7/battle_end and SetNextMode(0x40000, root5), including
the extra flag. The scene-change check drops the current common257 record;
caller5 remains until reload. This does not resume or complete a battle script.
The current full scheduler classification remains partial.

## Native pause and effect lifetime

4239: field mode0x40000 plays actual effect6/45, allocates a controller and two
ANM3/4 bindings through the existing effect pools. Its resource duration32
replaces the configured22 ticks. Auto-release is disabled; no synthetic actors
are allocated.4240 reserves SE8 and requests0x40002.4241..4272 initialize the
event presentation work and evaluate the seven-layer effect once per tick;
the ordinary field manager cannot double-tick this manually driven controller.
Actors, far work and the field-main counter freeze during the pause.

4273: mode0x40004 unlinks/finalizes the live controller and returns animation/
controller allocations to their free pools, retaining texture-manager references.
SetWipe(4,3,3) immediately requests game mode4, records return mode3 and Map300,
and requests field0x40100. The callback pause implementation also carries the
known40100/41000 return/reload request and bounded trigger8 rules; these scalar
rules are isolated evidence, not an executed battle return.

4274: game mode4 is applied; execution stops **before BattleSceneInit/InitBtl**.
Field mode is still0x40004 with next0x40100 until the next field UpdateMode.
The last source instruction is257/11/406/0x50, now serviced. Retrying the retained
boundary freezes owners and frames. No initialized battle actors, completed
battle, reload or field return is claimed. Encounter drawing/event-layer colour
composition and sound playback remain presentation seams.

## Conformance and next work

All120 complete getref/encount records genuinely pass natively. All60 pause
scalar/helper projections and two grouped native effect/protocol cases pass
separately. The60 complete pause records remain pending because arbitrary
intrusive-link/x19 snapshots are not replayed. No whole-family promotion.
The field inventory is920 passing/0 failing/3085 pending across17 transports;
battle2137/0/1900 and all150 actions remain unchanged.

Next implement shared native battle state/RNG, persistent New Game member
ownership and actor derivation in the battle-core dependency order. Reuse the
existing BSC VM and derived-stat components where conformant. Keep InitBtl's
composition explicit until native prerequisites exist. This is implementation,
not a new Opus research question. Battle return must rebuild events and clear
the queue: no launcher or caller resumes through init_reload.
