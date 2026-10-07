# FFSeraph 0.1.74: live enemy initialization and formation scripts

2026-10-08. Starting HEAD **6978348dfc1d1371cbd5e27e400cc087bcf9dfde**, clean0.1.73.
Ending HEAD is the local commit containing this report; recover its exact hash
with `git log -1 --format=%H -- reports/battle-script-runtime-0.1.74.md`.
The final chat records both hashes. No push or sibling modification.

Release/all63 CTest targets pass (218.93 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory2499/0/1538; field920/0/3085/17 transports. All150 whole actions and all8 endaction/16 scadule/24 sched/16 schedauto records remain pending. 345 frozen hash references verify (340 implementation/5 prior review; not unique inputs or tests); allthree transport manifests are unchanged. Opening executable SHA-256: 35d7a88d62caf19963b907b24e96fb7b8e6b5e88e442c388e392eb53673448ad.

## Exact live corridor and native scope

Started clean at6978348dfc1d1371cbd5e27e400cc087bcf9dfde (0.1.73),
frame4351/Map300/generation9/game4/phase2 before BattleScaduleMain.
The same actual formation150 now starts enemy48 hook0 on4351 and executes
its five packets on4352. It sets actual enemy5 and Sol0 no-death bytes62f=1,
reselects owner5 and performs the real mode0 FF pop. No ATB reset/death call.
The stale popped frame keeps savedPC6854/opFF/owner5/selected5; sequence0
survives until the next CheckActionWait. No synthetic scene or skipped callee.

Retain **frame4353 / Map300 / generation9 / game4 / phase2 immediately before
CalcBattleFieldParam**, original Main caller source71445. All13 initialization
flags are1. Formation1000 mode100 uses the first present owner0 and executes
its actual ten IF/SELECT/FF packets at108018..108120. Sol's native turn count0
is below4; both actors' HP percentages100 are not below30. No F0 exit runs.
The frame pops with savedPC108018/opFF/owner0/selected0. Main clears monitor
flag4, preserving7df0=1, then retains before its next real callee. Last field
source remains4238/common257/block11/payload406/op50, packet
5001000001000101000201000301000401000501000600, operands150,0,0,2,31,18,2.

68 completed Main frames/groups,69 gates, BC counter68/scene counter79;
scheduler completed calls4/stage4/Main continuation7. Two real script frames,
15 instructions, stack−1/sequence0, wait0/flags0, zero RNG. Embedded clocks3,
lifetime object executions69; templates0. The same Sol0/member0/object31 at
400,80,0 and enemy48/actor5/object30 at156,140,0 remain active, non-auto-release
and drawable, with textures14/19, animation/image owners, background12 and
palettes/pools intact. Gauges0/1440 and1568/1568/front row survive. Same21
persistent members,640 items/512 magic/645 monsters, field root33 events,
actors/banks/wallet300/0 and captured Map300 raster survive. BGM31 reserved;
playback remains unknown. No combat or field return.

Gameplay stays frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
Eight existing startscript records now pass the native parser unchanged; no
new family or expectation intake. Source-derived packed words and cached
handle omitted by the ARM exporter are checked separately. Nine original
source slices/13 checks and Main5/script5/driver6 native groups are distinct
from whole-scheduler ARM verification. Selected parameter0 binds directly to
actor19c; the existing life-parameter VM remains intact. Active actions,
unported RNG/ATB/death/script handlers and other phases stop explicitly.



The reached Main prefix implements the complete original hold query, indexed
init-done stores before presence/start, one successful hook per pass, then
first-present formation owner, real script execution and monitor-flag clear.
The busy driver proves the original pending-count<1 action return, executes
the real script, preserves yielded flags and retains any active action/end check.
Existing native VM instructions are bound to actual present actor life/status,
battle banks, selected no-death and turn-count owners. Unsupported handlers
remain explicit, with local cursor/current opcode and saved frame preserved.

Actual instruction PCs:
`6854,6859,6864,6869,6874` on4352;
`108018,108026,108031,108052,108060,108065,108086,108094,108099,108120` on4353.
Last BSC opcodeFF at108120 has completed; the retained next operation is
CalcBattleFieldParam, not a skipped event instruction. Source caller71445.
Last field event tuple remains4238/Map300/common257/block11/payload406/op50.

The first validation run exposed missing native parameter0. It is turn count,
not HP: frozen contract/binary dispatch/source agree. A small optional native
read now supplies signed selected actor19c, without changing isolated life-stat
behavior or inventing values. Focused checks cover negative turn counts and
SELECT binding; the corrected complete validation run is the reported green run.

## Authority and fixture classification

Gameplay FFOracle0.13.0 commit **35d1207868f7ef3b072d0d529b5b08a56b4bdb96** remains frozen.
No new model, vector family, expected output or sibling tree intake. Source and
the previously verified binary table supplement the existing executable specs.
Nine function slices and13 ordered checks:

- BattleClass::BattleScaduleMain() — source71283–71579; SHA256 8ecd0ac731ab51263811802f9d3adb16c8eee7dd3222ad979882f413833b9b30
- BattleClass::StartBattleScript(int, BTLACT&, int, int) — source67978–68044; SHA256 abb304dabdf3aa3d58494890b55c41fd4bd2dbe0bb28864bcc6b75b6e7a390f0
- BattleClass::BattleScriptExec() — source68791–70586; SHA256 2a518cac57ba12d17dc84c0e9963fdb979dc531995ec9d79164eea3938d111d6
- BattleClass::ChrActionExec() — source71069–71279; SHA256 9ef7f8e81ea7f0320ebfe2e756b81115a2757e0ab8f7b265a01abd096ab15ba7
- BattleClass::BSC_GetFlag(int, int) — source91118–91225; SHA256 bca23f0a33ae1290d522366fec5adf416783fe7defa3c3e4ee4009ce10cc8529
- BattleClass::BSC_SetFlag(int, int, bool) — source91229–91346; SHA256 0afb4f076dc63f0b9af36c4e4f3e6fcdba695b3fe5c4a9a7621090b12583f7f2
- BattleClass::BSC_SearchCharacter(int, int) — source91610–91663; SHA256 84d2c70e957faa9a9da57af2d2604f2b4323ccfe52708f718ca8bad659de91ea
- BattleClass::BSC_GetValue(int, int) — source91350–91426; SHA256 a156e4fb7bbe5ff1fcc66593879277c55213e59b8b3db691f737d3b4550eabb8
- BattleClass::BSC_GetParamValue(BTLACT&, int) — source92849–93035; SHA256 e2b5a0fd6055d55fd3ae6ebb75c985164b4b765ac151151639f31ca7fa44c411

Original decompile SHA256
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
Existing original ELF SHA256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`;
parameter0 dispatch target3ab644/decompile4ab644 reads actor19c.
Retail bsc.dat SHA256
`2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1`.
Record48 is6787..6902, hook0 PC6854; record1000 is108010..108121/main108018.
Init code `07018000000b0100000007018000000b00000000ff`, SHA256
`d52d92eb4d179f5a7a46e14f6f485cf14f028e611c19ab3a243fc2ea3eeb8022`.
Full record hashes and snapshot source/model hashes are in the source manifest
and cumulative fixture manifest; every tested reference is reverified.

| Frozen vector file | SHA256 |
| --- | --- |
|action_oracle_vectors.json|f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228|
|battle_oracle_vectors.json|110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae|
|bsc_vm_vectors.json|5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4|
|command_oracle_vectors.json|33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61|
|effect_keyframe_vectors.json|45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387|
|effect_lifecycle_vectors.json|ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284|
|job_oracle_vectors.json|bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f|
|shop_oracle_vectors.json|dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7|

Eight existing startscript records (seven rejected pushes, one mode100 success)
now run the native parser. Exported ARM BC/actor/member/RNG/hooks/targets/queues/
loot state is compared unchanged. Cached pointers and most packed-frame words
are absent from the ARM exporter: the adapter checks these separately against
source expectations, then normalizes only omitted fields for full projection
comparison. Those checks do not become new ARM vectors. Main5/script5/driver6
native groups and the actual live corridor are distinct from whole-family claims.
Endaction8, scadule16, sched24, schedauto16 and whole actions150 remain pending.
The field920/0/3085 inventory and17 lossless transports are unchanged.

Observed FFOracle HEAD **b962eb16829c730d346c5604513eac674957430d** and FFSmith HEAD
**75412626fc4f715e4b668ff6e5d566b621e70df4** are excluded from gameplay intake.
Observed statuses: FFOracle `''`;
FFSmith `''`. Both preserved read-only.

## Validation and reproduction

All63 Release CTest targets pass; frozen ARM cases, field regressions and actual
opening lifecycle/render/presentation tests run. The68 lifecycle count is the
existing reporting mechanism; additional assertions are not manually added to
a unique-test total. Source contract groups are reported independently.
Original clocks/order/owners and retained retry behavior are checked against
the real story. Mid-message, final battle and final field rasters are inspected.
Hash-reference totals include reused inputs and are not unique assets/tests.
`git diff --check` and the staged check pass before the local commit.

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-script-runtime-build.log
./tools/capture_battle_script_runtime_validation.ps1
python -B -X utf8 tools/export_battle_script_runtime_source.py
python -B -X utf8 tools/verify_battle_script_runtime.py
git -c core.safecrlf=false diff --check
```

Use the configured bundled Python when `python` is absent. Capture extracts
focused output from the one complete green CTest run, then executes the actual
opening three times with the recorded inputs. Tick5000 requests a run but the
real preview stops at4353. Stop reports preserve all15 native instructions.
Open `Opening Preview.cmd`; B switches between the retained field and battle
art. Original controls/HUD/audio/playable combat remain pending seams.

## Next task

Ordinary native implementation: CalcBattleFieldParam and remaining Main
pre-turn/death/status services in frozen dependency order, then the first real
turn. The user may instead choose original status-panel drawing. No new Opus
semantic blocker was found. Do not promote whole-action vectors or replace the
retained scene. Event scripts must not survive eventual post-battle reload.

## Files changed

- CHANGELOG.md
- CMakeLists.txt
- HANDOFF.md
- README.md
- docs/BATTLE_SCRIPT_RUNTIME.md
- docs/CONFORMANCE.md
- docs/FFORACLE_RECONCILIATION.md
- docs/NARRATION.md
- docs/PROGRESS.md
- reports/battle-script-runtime-0.1.74.md
- reports/battle-script-runtime-battle-inventory.log
- reports/battle-script-runtime-build.log
- reports/battle-script-runtime-contract-tests.log
- reports/battle-script-runtime-fade-tests.log
- reports/battle-script-runtime-field-inventory.log
- reports/battle-script-runtime-field-preview-stop.txt
- reports/battle-script-runtime-field-preview.log
- reports/battle-script-runtime-field-preview.png
- reports/battle-script-runtime-fixtures.json
- reports/battle-script-runtime-hash-check.log
- reports/battle-script-runtime-lifecycle.log
- reports/battle-script-runtime-main-tests.log
- reports/battle-script-runtime-message-tests.log
- reports/battle-script-runtime-mid-preview.log
- reports/battle-script-runtime-mid-preview.png
- reports/battle-script-runtime-phase-tests.log
- reports/battle-script-runtime-preview-stop.txt
- reports/battle-script-runtime-preview.log
- reports/battle-script-runtime-preview.png
- reports/battle-script-runtime-scheduler-tests.log
- reports/battle-script-runtime-screen-tests.log
- reports/battle-script-runtime-script-tests.log
- reports/battle-script-runtime-source-manifest.json
- reports/battle-script-runtime-story-presentation.log
- reports/battle-script-runtime-story-render.log
- reports/battle-script-runtime-tail-tests.log
- reports/commit-0.1.74.txt
- src/battle_scheduler_main.cpp
- src/battle_scheduler_main.h
- src/battle_scheduler_start.cpp
- src/battle_scheduler_start.h
- src/battle_script.cpp
- src/battle_script_runtime.cpp
- src/battle_script_runtime.h
- src/field_story.cpp
- src/field_story.h
- src/main.cpp
- src/narration_preview.cpp
- src/seraph.h
- tests/battle_render_tests.cpp
- tests/battle_scheduler_main_tests.cpp
- tests/battle_scheduler_start_tests.cpp
- tests/battle_script_runtime_replay.h
- tests/battle_script_runtime_tests.cpp
- tests/field_map_lifecycle_tests.cpp
- tests/field_story_presentation_tests.cpp
- tests/field_story_render_tests.cpp
- tests/oracle_tests.cpp
- tools/capture_battle_script_runtime_validation.ps1
- tools/export_battle_script_runtime_source.py
- tools/verify_battle_script_runtime.py
