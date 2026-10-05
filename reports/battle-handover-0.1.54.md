# 0.1.54: actual opening battle handover

Starting HEAD **0f8947e5770b3e4cde6a0c31ea76961ecb47ab19**, clean0.1.53.
Ending HEAD is the local0.1.54 commit containing this report, identified by
`git log -1 --format=%H -- reports/battle-handover-0.1.54.md`; the final chat records
its resolved hash. No push or sibling changes.

## Live start and end

Start4238/Map300/common257/block11/payload406/op0x50,
packet5001000001000101000201000301000401000501000600 (23 retained bytes).
Actual seven signed/indirect operands150,0,0,2,31,18,2 now execute natively.
The separate saved bank0:13=1 enables lost-return. BC encounter flags10/start
flags26, BGM31/background0/variant0; actual form.bin bank0/150 owns script1000,
Auto off, one enemy48 at140,116/flags0, no party override. No fabricated roster.

Native wait7/extra/root5 requests0x40000. The scene-change check drops the current
common257 record while preserving caller5 until reload.4238's normal field tail
executes.4239 plays actual6/45 and replaces configured22 ticks with asset duration32;
4240 reserves SE8;4241..4272 evaluate once per tick.4273 unlinks/finalizes and
returns native controller/animations to pools, retaining texture references.
SetWipe(4,3,3) requests game4, return3/Map300, next field0x40100.

**End4274 before native BattleSceneInit/InitBtl**, game mode4 applied, field current
0x40004/next0x40100. The last field instruction is257/11/406/op50, now serviced;
there is no remaining op50 pending service. Retries retain the precise new state.
No initialized battle actors, completed battle, reload or field return is claimed.
No new ReleaseProcess/InitInit phases: existing verified map lifecycle is preserved.

The live New Game route still owns Map300 generation9 from pending request
300,0,1,2,0,0,33 events,65 shadows and four actual actors125/0/1/2. Player1,2/layer0/
direction0 remains hidden and collision-disabled; NPC0 is13,24, NPC1 is13,1,
NPC2 is14,24. Resources111/112 remain images1/2/palette0/ref1. Active party is
member0/Sol, saved player1,2/layer0 and caller5; inventory bag0/item418stock0 and
wallets300,0 retain their original owners. Actors/far/main counter freeze during
battle pause; they also freeze on boundary retries.

## Evidence and native scope

Frozen FFOracle0.13.0 **35d1207868f7ef3b072d0d529b5b08a56b4bdb96**:
handover contract, canonical battle_resolution section8.20, handover.py and
unchanged180 ARM-produced handover vectors. Event-VM/scheduler contract supplies
the scene-change drop and wait/root protocol. Existing native effect evaluator
and pools retain their350-record conformance evidence. Additional committed
effects.md explicitly identifies event-layer colours/values as presentation;
original MtxEfcEventCtrl::Initialize c38405 supplies scalar defaults. No new ARM
battle research, FFSmith approximations or new Opus question.

BattleEncounter is the native BattleClass word owner for field entry/result state.
GetReferenceBattle reads types0..3, result precedence, descriptor aliases and
invalid diagnostics. Native ScriptEncount clears exact drop/flags/work regions,
preserves unrelated words/result and loads formation resources in load/get/release
order. The former Formation.noEscape label is corrected to autoOff. Missing record
keeps script/Auto/party; all enemies are consumed, first eight retained. Party
column1 is unspecified in production until an allocator supplies contents; the
oracle's fresh-heap zeros are prescribed only in replay. Unsafe original party
pointers stop explicitly before native commit.

ModeBattlePause's callback machine includes isolated40100/41000 return/reload/
bounded-trigger rules. The live path only executes entry. Encounter rasterization,
event-layer colour composition and sound playback remain presentation seams.
Full arbitrary intrusive-link/x19 pause snapshots are not yet replayed.

## Validation

Release build and **all39 CTest targets pass**, plus existing retail327 core/302
field/62 walking/792 collision/553 actor checks.68 lifecycle cases include the
continuous original opening and4274 freeze.120 complete getref/encount records
pass natively;60 pause scalar/helper projections plus two grouped ownership/
protocol cases pass separately. No manually combined unique count.

New field_handover180 imports losslessly with all expected outputs preserved.
Only complete getref60/encount60 promote. Full pause60 remains pending.
Field inventory **920 passing/0 failures/3085 pending**,17 transports. Battle
**2137/0/1900**, all150 action vectors remain pending;350 effects unchanged.
`git diff --check` passes. [Build](battle-handover-build.txt),
[handover](battle-handover-contract-tests.txt), [live story](battle-handover-story.txt),
[preview](battle-handover-preview.txt), [inventory](battle-handover-inventory.txt).

Reproduce:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_handover_tests.exe build/event-oracle/field_handover_vectors.fov ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
python -B tools/verify_battle_handover.py
```

The preview uses --tick5000, --confirm-tick533 and --key-tick700/800/1360/2000/2200/
3000/3200/3600/3800/4000/4200 (each option/value separate). It explicitly reports
4274/Map300/generation9 and the BattleSceneInit/InitBtl boundary; CLI exit0 alone
is not a successful battle proof.

## Frozen hashes and next step

[Complete fixture/input manifest](battle-handover-fixtures.json),
[hash check](battle-handover-hash-check.txt),
[additional committed effect authority](battle-handover-source-manifest.json).
Previous sources/fixtures, local ARM inputs, map chunks, catalog/names/messages
and battle/effect importer manifests are checked unchanged. Newer FFOracle
8397ea8b2337f3968dc03f0bcb8e1557f25f8195 is observed but excluded. No AI/Fusion/win
intake, moving-tree expectations, FFOracle/FFSmith edits or push.

- field_handover_vectors.json:4dd0385510249275cc59ebd026cc0843241304ee8ef6818c57f4c233ab2f0586
- handover contract:d0f109ec030294b1af1643b312dc3dda8c9f7045099ac43de4e03c5d5b087b54
- battle-core contract:212e9d2043644a4080c5ea019b2fe2b1f7e7dd75d37ed3afc9484ff83c1e4d4e
- form.bin:1c435448ac9be9142a3f477e5b4a7e161134b723f56db491eb645fbf8a90f3b6
- effects.md:3d240c48a72f3761d74c616a3ec7e3177473ff814b0bad7c03e23235398c2766
- action_oracle_vectors.json:f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228

Next is ordinary native implementation: shared battle state/RNG and persistent
New Game member/actor derivation, then formulas/targeting/commit/scheduler in the
battle-core dependency order. Reuse conformant components; do not synthesize a
battle roster from appearance-only starting data. No Opus research blocker.
The original field-to-battle-to-field objective remains unfinished; return must
rebuild events and empty the trigger queue without resuming caller/launcher.

Files changed: CMake/main version and source wiring; seraph.h/assets.cpp formation
decoder; field_battle.h/.cpp; field_runtime.h/.cpp service/reference/wait integration;
field_story.h/.cpp live owner/pause host; effect_runtime.h/.cpp and
field_effect_player.h/.cpp controlled effect lifetime; core/event/lifecycle tests,
new field_battle_tests.cpp/replay.h; import_event_oracle.py and
verify_battle_handover.py; HANDOFF/README/CHANGELOG, PROGRESS/CONFORMANCE/
reconciliation/party/map/pause/effect/battle docs and the evidence files above.
[GitHub Desktop text](commit-0.1.54.txt).
