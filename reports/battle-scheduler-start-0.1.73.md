# FFSeraph 0.1.73: live initiative message and waiting poses

2026-10-07. Starting HEAD **bb0229fa168569f2cc54393cef6c49a7c9db45bc**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce its exact
hash with `git log -1 --format=%H -- reports/battle-scheduler-start-0.1.73.md`.
The final chat records both hashes. No push or FFOracle/FFSmith modification.

Release/all61 CTest targets pass (263.55 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory2491/0/1546; field920/0/3085/17 transports. All16 scadule drivers and150 whole actions remain pending.330 frozen hash references verify (325 implementation/5 prior review; not unique inputs or tests), and allthree transport manifests are unchanged. The active message and both960x736 final battle/field previews were inspected; diff checks pass. Opening executable SHA-256: ffeb8738509cf48ce7abd968d9dfe31b27d3f2d743340ebd7587ccf38f7967d4.

## Actual starting and ending boundaries

Start **frame4290 / Map300 / generation9 / game4 / phase0 before BattleScadule**,
source63022. Five Main startup-wait frames had completed; its sixth caller/gate
had already run at the checkpoint. Reproduction starts from New Game, so each
caller still runs exactly once in the new executable.

End **frame4351 / Map300 / generation9 / game4 / phase2 immediately before
BattleScaduleMain**, source64235. Caller counter/adoption, neutral controls,
inactive ESCAPE, IsBtlWait and scheduler idle prefix have run on4351. The actual
phase2 callee, tail, outer PaletteSync, enemy groups and runtime frame increment
have not. Retained retry cannot replay any completed work.

The field source remains **frame4238 / common257 / block11 / payload406 /
opcode0x50**, bytes`5001000001000101000201000301000401000501000600`,
operands`[150,0,0,2,31,18,2]`. This is the same real formation150 encounter from
the original Map101/100/200/1/300 opening. No synthetic scene or event PC jump.
Saved player tile1,2/layer0/direction0, control member0, caller variable60=5,
story variables13=1 and10/11/12=1/2/0, and300 gil survive.

## Native behavior and observable order

- Full CheckActionWait scans13 pending actor entries and all declared script
  frames, with no present/pending-count gate. Depth−1 still reads its physical
  preceding sequence. Only current sequence8130 can lower; an invalid owner
  cannot partially store. Busy work remains before ChrActionExec/BattleScriptExec.
- Idle BattleScadule tests DamageActionExec7db0=0, skips absent reflection7db4=0,
  arbitrates sequences and clears roster bit14 before phase dispatch. It does
  not call CheckBattleEnd in this idle branch or clear unrelated flags7df0.
- Phase0 message precedence is109/10a/10b. Actual start flags26 choose retail
  system message10a “Sneak attack!”. StartTopMessage(text,30), msgunit32 →60.
  Only positive durations scale; signed multiplication wraps32 bits and division
  truncates toward0, minimum1. The distinct unset-timer fallback uses duration40.
  Bounded C-string copy changes copied bytes/NUL only, preserving unused tail and
  padding. Phase/step and phase timers use the original64-bit stores.
- Main polls the wait before scheduling, then processes command/bottom-message
  branches and top-message timer before the complete existing tail. Frame4290
  immediately decrements60 to59. Frame4349 closes the message at0 but still holds
  phase1; frame4350 releases wait100 and sets original waiting poses on0 then5.
- Phase1 reuses native SetChrWaitAnim and real object/model/palette owners, resets
  sequence clocks/facing, enables status display and advances phase2/step0. Its
  tail ticks both clocks to1; lifetime executions are67 each, templates0.
- Phase2 CheckEscape reads the actual ESCAPE button. Unselected/bottom-message
  active with control bit0 clear returns0 unchanged; menu depth is not a guard.
  Active escape/cancel remains unsupported. Original enabled command-menu work
  with inactive6e0d and equal7fe8/7fec queue indices is proven idle. Active/nonempty
  branches retain before their callees; no unsupported command is acknowledged.
- The desktop draws TopMessageDraw's plain marker<1 geometry:640×32 at0,0,
  alpha160, white center320,16/flags0x12. Windows font/window artwork remain a
  presentation seam. Positive icon markers and full original HUD are unported.

|Frame|Message / scheduler|Completed Main / gates / scene counter|Clocks / lifetime executions|
|---|---|---|---|
|4290|Actual10a installed60→59; phase1/wait100|6 /6 /16|7,7 /7,7|
|4349|Closed0/inactive; last held phase1 frame|65 /65 /75|66,66 /66,66|
|4350|Wait released; present actor poses0,5; phase2|66 /66 /76|1,1 /67,67|
|4351 retained|Idle prefix complete, before phase2 Main callee|66 /67 /77|1,1 /67,67|

BC frame counter66, Main group preparations66, completed scheduler calls2,
retained scheduler stage4/mainPending=true, top active0/timer0/marker−1,
wait0/flags0, script top−1/sequence−1. Only completed Main frames synchronize
palettes and prepare groups. The original neutral ownership tail remains intact.

## Proven party, actors, maps and resources

Sol actor0/member0/object31 remains level3 HP71/MP21/SPD12, original commands
1,2,3,4, hand20/type2, texture14/image13/palette0/animation0. Enemy48 actor5/
object30 remains level2 HP43/MP5/SPD11, hand20/type2, texture19/image532 →
fldchr20_0/sub2. Only0/5 are present. Both objects remain active, non-auto-release
and drawable at400,80,0 and156,140,0. Source wait poses restore flip0/0 and status
visible byte505=1 with status masks834=0. No movement or RNG.

Sol gauge0/1440, enemy1568/1568/front row, time90/message32, escape59/debt1,
BGM31 reservation with playback unknown survive. Original background12 remains
btlbg0_0,650×398. Object used order31,30/free30; standalone animation pool1024,
effect controller pool256 and particle pool512 are free; actual active effects
are empty. Allocation tag1/stack0. Palettes14/19 remain neutral.

The same21 persistent members and640 items/512 magic/645 monster definitions
survive. The same field root33 events, all field actors/banks/wallets300/0 and
captured actual Map300 raster remain. Controlled actor125 is hidden at tile1,2 /
px48,80 /layer0/direction0; NPC0/1/2 retain tiles13,24 /13,1 /14,24. No battle
script, action, damage, combat outcome or field return is claimed. Future battle
return must rebuild the event system; no prior script survives reload.

## Frozen authority and precise fixture classification

Gameplay remains **FFOracle0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96**.
No moving sibling-tree intake. Reuse the exact frozen battle-core contract,
scheduler/status/action/escape/start/screen models and prior source authority.
The new source manifest pins16 decompile slices and10 ordered ownership checks;
raw source SHA9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12.
Per-function ranges/hashes are in[battle-scheduler-start-source-manifest.json](battle-scheduler-start-source-manifest.json).

Eight existing battle_oracle `actwait` records522–529 now compute genuine native
results, comparing return, complete BC/actor image, persistent members, queues,
targets, RNG/hooks and stolen loot. The first test adapter mistakenly addressed
reward totals7e04/7e08 for `expect.loot`; the exact frozen actor.py/vectors.py
contract proves stolen gil/item at7e10/7e14. Correcting that projection preserved
all input/output expectations and the whole-BC reward-total comparison.

All16 `scadule` records remain pending: their reached action/damage/script/result
paths need actual native callees, and none verifies the live initiative message.
All150 whole actions remain pending. New vector files imported: none. Message4,
scheduler5 and controls7 grouped native source tests are separate from the8 ARM
query records and do not establish whole-BattleScadule/BattleMain/HUD verification.

Exact reused eight-file hashes:

|Fixture|SHA-256|
|---|---|
|bsc_vm_vectors.json|5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4|
|battle_oracle_vectors.json|110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae|
|action_oracle_vectors.json|f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228|
|command_oracle_vectors.json|33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61|
|job_oracle_vectors.json|bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f|
|shop_oracle_vectors.json|dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7|
|effect_keyframe_vectors.json|45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387|
|effect_lifecycle_vectors.json|ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284|

Full cumulative pins, original retail map/resource/system-message hashes and
unchanged17 field transports are recorded in[battle-scheduler-start-fixtures.json](battle-scheduler-start-fixtures.json).
Observed newer sibling HEAD/status are recorded there solely as excluded review
state, never as this milestone's gameplay input.

## Reproduction

From FFSeraph in PowerShell:

```powershell
$py = 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe'
& $py -B -X utf8 tools/export_battle_scheduler_start_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-scheduler-start-build.log
./tools/capture_battle_scheduler_start_validation.ps1
& $py -B -X utf8 tools/verify_battle_scheduler_start.py
```

The capture script preserves output from the one completed full CTest run, then
runs the actual opening preview at tick4310 (active message) and tick5000 in battle
and captured-field views. It copies stop reports immediately after each view.
Scheduled confirmations:533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200.
These scheduled headless/UI validation inputs determine the exact frame numbers;
interactive confirmations can shift the tick count.

[Active message preview](battle-scheduler-start-mid-preview.png),
[retained battle](battle-scheduler-start-preview.png),
[retained field](battle-scheduler-start-field-preview.png).
Build, focused contracts, inventories and actual lifecycle logs accompany this
report. The first full run detected the reached empty menu branch and loot
projection issue; both were corrected before the final recorded green run.

## Next boundary and ownership

Next ordinary Astra implementation: BattleScaduleMain enters actual enemy48
hook0, record6787+offset67 /PC6854, bytes
`07018000000b0100000007018000000b00000000ff`, before formation1000/main108018/op09.
Its bank1/key8000 enemy/Sol no-death stores and mode0 EndAction are already covered
by the frozen contract. No new Opus semantic blocker. Continue consuming that
handoff instead of re-researching battle. Original HUD/status drawing is the
reasonable alternative milestone for the user to choose before more work.

[GitHub Desktop commit comment](commit-0.1.73.txt).

Observed sibling state: FFOracle b962eb16829c730d346c5604513eac674957430d/0.16.2, ''; FFSmith 75412626fc4f715e4b668ff6e5d566b621e70df4, ''. Both clean, preserved and excluded from intake.

## Files changed

- `CHANGELOG.md`
- `CMakeLists.txt`
- `HANDOFF.md`
- `README.md`
- `docs/BATTLE_MAIN.md`
- `docs/BATTLE_SCHEDULER_START.md`
- `docs/CONFORMANCE.md`
- `docs/PROGRESS.md`
- `reports/battle-scheduler-start-0.1.73.md`
- `reports/battle-scheduler-start-battle-inventory.log`
- `reports/battle-scheduler-start-build.log`
- `reports/battle-scheduler-start-contract-tests.log`
- `reports/battle-scheduler-start-fade-tests.log`
- `reports/battle-scheduler-start-field-inventory.log`
- `reports/battle-scheduler-start-field-preview-stop.txt`
- `reports/battle-scheduler-start-field-preview.log`
- `reports/battle-scheduler-start-field-preview.png`
- `reports/battle-scheduler-start-fixtures.json`
- `reports/battle-scheduler-start-hash-audit.log`
- `reports/battle-scheduler-start-lifecycle.log`
- `reports/battle-scheduler-start-main-tests.log`
- `reports/battle-scheduler-start-message-tests.log`
- `reports/battle-scheduler-start-mid-preview.log`
- `reports/battle-scheduler-start-mid-preview.png`
- `reports/battle-scheduler-start-preview-stop.txt`
- `reports/battle-scheduler-start-preview.log`
- `reports/battle-scheduler-start-preview.png`
- `reports/battle-scheduler-start-scheduler-tests.log`
- `reports/battle-scheduler-start-screen-tests.log`
- `reports/battle-scheduler-start-source-manifest.json`
- `reports/battle-scheduler-start-story-presentation.log`
- `reports/battle-scheduler-start-story-render.log`
- `reports/battle-scheduler-start-tail-tests.log`
- `reports/commit-0.1.73.txt`
- `src/battle_main.cpp`
- `src/battle_main.h`
- `src/battle_message.cpp`
- `src/battle_message.h`
- `src/battle_scheduler_start.cpp`
- `src/battle_scheduler_start.h`
- `src/field_story.cpp`
- `src/field_story.h`
- `src/main.cpp`
- `src/narration_preview.cpp`
- `tests/battle_main_tests.cpp`
- `tests/battle_message_tests.cpp`
- `tests/battle_render_tests.cpp`
- `tests/battle_scheduler_start_replay.h`
- `tests/battle_scheduler_start_tests.cpp`
- `tests/field_map_lifecycle_tests.cpp`
- `tests/field_story_presentation_tests.cpp`
- `tests/field_story_render_tests.cpp`
- `tests/oracle_tests.cpp`
- `tools/capture_battle_scheduler_start_validation.ps1`
- `tools/export_battle_scheduler_start_source.py`
- `tools/verify_battle_scheduler_start.py`
