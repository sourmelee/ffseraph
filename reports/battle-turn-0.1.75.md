# FFSeraph 0.1.75: first real enemy turn

2026-10-08. Starting HEAD **587b529938dd22a686f56492dc82ccdf2635c6e2**, clean0.1.74.
Ending HEAD is the local commit containing this report; recover its exact hash
with `git log -1 --format=%H -- reports/battle-turn-0.1.75.md`.
The final chat records both hashes. No push or sibling modification.

Release/all65 CTest targets pass (210.21 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory remains2499/0/1538; field920/0/3085/17 transports. Two new native targets each execute6 grouped source-derived contracts, separate from ARM totals. All150 whole actions and all8 endaction/16 scadule/24 sched/16 schedauto records remain pending. 358 frozen hash references verify (353 implementation/5 historical review; not unique inputs or tests); allthree transport manifests remain unchanged. Opening executable SHA-256: e756880c12e62783e325209fe0785750360b90e0480643ba94c7ea7767c23546.

## Exact live corridor and native ownership

Started clean at **587b529938dd22a686f56492dc82ccdf2635c6e2** (0.1.74),
frame4353/Map300/generation9/game4/phase2 before CalcBattleFieldParam.
The actual opening now completes the original calculation and pre-turn services:
charge enemy48 on4353, queue actor5 on4354, pop that queue to start its actual
bank0/mode4/script48 atPC6795 on4355, then execute its HP-percent condition4356.
HP%100<30 is false. No synthetic encounter, skipped instruction or combat proxy.

Retain **frame4356 / Map300 / generation9 / game4 / phase2 / bank0 / script48 /
mode4 / owner5 / selected5 / PC6821 / opcode0x0a / packet0a02**, before
BSC_SetTarget(2). SavedPC6795/currentop10/top0/sequence1 remain in the original
physical frame; local cursor6821 is retained. No target list or attack is fabricated.
NextPC6823 contains action packet64000001, still pending. Last field source remains
4238/common257/block11/payload406/op50, packet5001000001000101000201000301000401000501000600,
operands150,0,0,2,31,18,2.

CalcBattleFieldParam rebuilds both song tables from actual persistent magic,
preserves strongest indexed/tied song semantics and resets independent HP/MP
timers only when both sides' respective sums arezero. Main then scans original
death hooks, performs inactive counter cleanup including all13 hit words and
flags0/9, proves both sides living, executes inactive status timers, increments
its scheduler counter and advances original ATB rings. Native death-hook script
services preserve ordering. Active counter/status/victory/defeat/Confuse/Berserk,
player-action and unsupported ownership services remain explicit callee boundaries.
These scoped native leaves do not verify whole BattleScaduleMain.

71 completed Main frames/groups,72 gates, BC frame71/scene counter82;
7 completed scheduler calls, busy driverstage7, Main continuation0/passes4.
Scheduler tick3, command queue1/1/all13 cellsnull; ambush debt0.
Sol gauge32/1440; enemy1584/1568/front row, charge16/11/result0x02200000;
turns0/1, regen timers344/344 and both song tableszero.36 completed native script
instructions,4 popped frames, current enemy frame still active. Both no-death1,
wait0/flags0 and zero RNG. This frame's tail/palette/groups have not run.

Same Sol0/member0/object31 at400,80,0 and enemy48/actor5/object30 at156,140,0,
active/non-auto-release/drawable. Embedded clocks6/lifetime executions72 advance
through completed frames only; templates0. Original image/animation owners,
textures14/image13 and19/image532, background12, palettes and pools survive.
Same21 persistent members,640 items/512 magic/645 monsters, original33-event
field root, captured Map300 raster, field actors/banks/wallet300/0 and party
provenance survive. BGM31 reserved; playback unknown. No combat or field return.
No old event script may survive the eventual post-battle reload.

Gameplay stays frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
No new vector/model intake, altered expectations or whole-family promotion.
Twelve source slices/five order checks and two six-group native targets remain
separate from ARM conformance. Battle fixture SHA-256:
110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae;
action SHA-256:f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228.



Native scope: [BATTLE_TURN.md](../docs/BATTLE_TURN.md). Desktop art inspection
and gameplay are separate; original HUD/input/audio and playable combat remain
unfinished. Enemy-turn provenance comes from the actual story trace and native
packed frame, not an independently loaded battle fixture.

## Validation and reproduction

From FFSeraph, using the already frozen build snapshots:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-turn-build.log
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B -X utf8 tools/export_battle_turn_source.py
./tools/capture_battle_turn_validation.ps1
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B -X utf8 tools/verify_battle_turn.py
git -c core.safecrlf=false diff --check
```

Capture extracts diagnostics from one completed full65-target CTest run and
captures actual mid-startup/final battle/field views with unchanged input ticks.
Earlier map/init/fade/message/pose/hook assertions remain. New assertions prove
4353 charge,4354 queue and4355 native start before4356 retention. Retained retries
preserve native/field state, event root, models, images, menus and allocation.
Twelve source-derived grouped contracts are not an aggregate unique test count.
Initial focused checks found two incorrect local test setup assumptions: a
missing first script-table offset and unspecified speed modifiers when entering
directly at the gauge phase. Their explicit test inputs were corrected; expected
native outputs and all upstream expectations remain unchanged. The actual retail
opening already reached the correct target boundary. Final full validation isgreen.

Preview evidence: [battle](battle-turn-preview.png), [field](battle-turn-field-preview.png),
[mid-startup](battle-turn-mid-preview.png), [exact stop](battle-turn-preview-stop.txt).
Actual native trace has37 entries:36 completed, one retained TARGET;4 frame pops.
Whole scheduler/action families stay pending; no fixture service stubs in play.

## Frozen hashes

Gameplay checkpoint35d1207868f7ef3b072d0d529b5b08a56b4bdb96 / FFOracle0.13.0.
Observed later siblings, excluded from gameplay intake:
FFOracle b962eb16829c730d346c5604513eac674957430d, status '';
FFSmith 75412626fc4f715e4b668ff6e5d566b621e70df4, status ''.

| Existing fixture | SHA-256 |
| --- | --- |
|action_oracle_vectors.json|f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228|
|battle_oracle_vectors.json|110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae|
|bsc_vm_vectors.json|5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4|
|command_oracle_vectors.json|33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61|
|effect_keyframe_vectors.json|45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387|
|effect_lifecycle_vectors.json|ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284|
|job_oracle_vectors.json|bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f|
|shop_oracle_vectors.json|dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7|

Source9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12;
ELF4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e;
BSC2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1;
enemy main6795..6854 e54ffdd7c8b14265fbe03d924ba08cb67fdf11ca6cb6b20ec8b48ed179ce3885.
Scheduler9ed627e9827a481553586d8f0d31c1cb8c0ee86aa018f302e93c23832f652762;
status0ef7de40efb9efb9be9ba787581c7f3c5b79c0e0c76d08c0dd1af085a46e384b.
Full inputs/source/transport records: [pins](battle-turn-fixtures.json).
358 hash references are verified, not unique inputs or tests.

Original source slices:

- BattleClass::CalcBattleFieldParam() — source72300–72418; SHA256 7fe3d153072a6ed138815def53fd8d8c801d57a1fc22398bcb7f7bc8ace5c90a
- BattleClass::CheckCounter() — source70590–70720; SHA256 97cdbf34072e55aaac34f6526ebeb74a35632282e4700eab4ec4d6cec9185dff
- BattleClass::CheckBattleEnd() — source66115–66173; SHA256 2c864f0b3d477d8ac712136cd71abb9498fcd567cbd11f55a997465930ff78c6
- BattleClass::CheckChrStatusInterval() — source66303–66665; SHA256 807108685085f5b53eb65b06381008967d2ea709ec348f9d59e5b09179041020
- BattleClass::CheckEnemyAutoAction(BTLACT&) — source68705–68752; SHA256 5e6f31e61b3f182bba152095e5325206577789d2e7726a58829ad19b73f57034
- BattleClass::CheckPlayerAutoCommand(BTLACT&) — source67767–67823; SHA256 e45276b08759f4da122329d562137129fe33437db6c1e8dfe235d79f0ab279e5
- BattleClass::GetCommandQueue() — source72422–72438; SHA256 9b493d62e428afeead3bb83b17b43a5b4c9f39c203c411c5298d925c44eb9d27
- BattleClass::AddCommandQueue(BTLACT&) — source72515–72545; SHA256 cef4d7b449a55d544904cff02c7955a0355a28b9159aee503443a5b34111b6ec
- BattleClass::AddMenuQueue(BTLACT&) — source72566–72601; SHA256 58eac945bbf629d4296bd2d40ee0aeb1a416479e27358b5a65d130032b89cc6d
- BattleClass::CheckEnemyPosition() — source72464–72511; SHA256 e261532abb9011dabe25c78e2f9731e658c129f480d4e912e213af502eeacb85
- BattleClass::CheckMagicStatusInterval(BTLACT&, int) — source67017–67234; SHA256 691e31620971107ddd8378a5c09780a952f0d0a688d77ebff5814b3a54929ed7
- GameClass::GetMgcData(int) — source137146–137152; SHA256 710dbad3c27e36991596c0edab810026dd6a9c00d3609927426941ad21aeb827

## Files and next task

Implementation: new battle_field_param header/source, scheduler_main continuation,
actual field_story service binding, opening version/status diagnostics and CMake.
Tests: new field-param/turn targets and four extended actual-opening regressions.
Evidence: source exporter/verifier/capture scripts, pins, logs, traces and previews.
Docs: HANDOFF, PROGRESS, CONFORMANCE, FFORACLE_RECONCILIATION, NARRATION, README,
CHANGELOG, BATTLE_TURN and current pointers in historical battle docs.
[GitHub Desktop text](commit-0.1.75.txt).

Next unsupported instruction:4356/Map300/script48/bank0/mode4/PC6821/op0a,
packet0a02 / BSC_SetTarget(2). Following request:64000001 at6823. This is ordinary
native implementation from the existing contract; original status/HUD drawing
is an alternative. User chooses before further work. No new Opus blocker.
No damage or field return yet; all150 whole actions remain pending.
