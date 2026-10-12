# FFSeraph0.1.80: live command and target controls

2026-10-12. Starting HEAD `d56331a06d23982c1f1fad2afdf4c7cf84c1957a`, clean0.1.79.
Ending HEAD is the local commit containing this report:
`git log -1 --format=%H -- reports/battle-controls-0.1.80.md`. No push.

The actual New Game opening now crosses its4484 command-widget boundary and
accepts a player-selected Attack against the real enemy48. The regression also
cancels target selection and returns to the existing command menu before
resubmitting. Original EndBattleMenu/SetCommand and the scheduler carry that
request to actor0 action10/step0 at **4531 / Map300**. This is a controls milestone;
the player-action dispatcher and a fully playable encounter still remain.

## What changed

- `src/battle_controls.h/.cpp`: localized command/enemy text, existing scene
  list/widget ownership, target lists/cursors, desktop result adapter, cancellation
  and target confirmation. Native optional target-side button ownership is kept
  in source attachment order; original touch/icon presentation is not claimed.
- `src/battle_command_commit.h/.cpp`: original charge and immediate-queue rules,
  stance/wait services, command memory and ordered six-list release.
- `src/battle_menu.h/.cpp`: BattleMenuMain/StartSelectCommand and target acceptance
  continue the existing queue/startup implementation at its real lifecycle point.
- `src/field_story.h/.cpp`, `src/battle_main.h/.cpp`: live scene/actor/text ownership,
  key edges and original wait-gate integration. Physical touches retain a boundary.
- `src/narration_preview.cpp`: readable command/target panels and controls, accurate
  retained-handler diagnostics and0.1.80 version. Desktop fonts/skin remain separate.
- `tests/battle_controls_tests.cpp`, `tests/battle_controls_story_tests.cpp`:
  focused scalar/lifetime/input and actual opening coverage. Earlier menu test
  preserves its completed4485 setup prefix; main-control test distinguishes key
  confirmation from system-widget touches.
- CMake/version metadata, current handoff/progress/conformance/roadmap/changelog,
  scope/report, reproducible pin exporter/manifest and GitHub Desktop comment.

[Exact native behavior, source ordering and limits](../docs/BATTLE_CONTROLS.md).
No FFOracle/FFSmith files were edited or committed. No original expected output
was modified and no required callee was acknowledged merely to advance execution.

## Actual story and ownership evidence

The starting retained frame was4484/Map300/generation9/game4/phase2/formation150,
before SetBtlPlayerCommand. Native construction completes that tick at4485 with
four rows Attack/Item/Defend/Change and the persistent current character name.
The rows start disabled and refresh at the next original CheckBattleMenuCommand.

Real input schedule: opening confirmations533,700,800,1360,2000,2200,3000,3200,
3600,3800,4000,4200; Attack4500, Backspace4504, Attack4508, confirm4512.
Target flags133 select mode4, one real target slot5 labelled `???` by retail data.
Cancellation completes4505 without command submission. Confirmation completes
4513 with pending command1/passcount1/mode4/chosen handle6; zero charge enters
the original command queue. All six list payloads release, without a new scene.

The second enemy action proceeds during menu selection. Sol HP63→55, enemy HP43,
combat RNG6→12. This timing is input-dependent, not a claim of Android RNG parity.
Original no-death flags remain; no ordinary KO victory or scripted result is forced.

Retained end:4531/Map300/generation9/game4/phase2/formation150 before
ChrActionExec action10 step0/ChrActionStart. Actor0 is acting1/depth0, pending
count1/slot0. Scheduler copied command1/passcount1/mode4/targethandle6 into actual
action work. Main246 complete/gates247, scene257, scheduler132 passes. Last BSC
cursor108121/instructions1057/pops107. Last field origin stays4238/common257/
block11/payload406/op0x50; this is an action-callee boundary, not a field opcode.

Persistent21 members,7 local/33 total field events,1 root, actual actor objects
31/30 and images14/19 survive. Retained retry changes no battle words, lifecycle
or RNG; read-only battle drawing changes no gameplay state. Full scene/list/widget
owners survive each menu rebuild/release. The old scene is never replaced.

## Frozen authority and conformance inventory

FFOracle gameplay checkpoint remains **0.13.0**, commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`. Existing commands.py/auto.py and the
original source functions listed in the [manifest](battle-controls-fixtures.json)
are the authority. No moving sibling-tree model or newer vector intake occurred.

All eight exact fixture SHA-256 values, three import-manifest hashes, reused
model hashes, whole-source/function hashes and retail text/BSC hashes are in that
manifest. The exporter verifies the inherited pins before writing new evidence.
Native inventory **2635 passing /0 failures /1402 pending**; field **920/0/3085**
across17 lossless transports;350 effects separate. All150 whole-action records
remain pending. No vector family was promoted from focused native tests, and no
aggregate unique assertion count is inferred.

Observed siblings remain read only: FFOracle0.16.2
`b962eb16829c730d346c5604513eac674957430d`; FFSmith0.5.0
`75412626fc4f715e4b668ff6e5d566b621e70df4`. Their latest work is separate from
the frozen tested0.13.0 inputs.

## Validation

Release build and all **77 CTest targets passed**, zero failures (246.32 seconds).
Retail regressions:327 core,302 field,62 walking,792 collision and553 actor
checks, all zero failures. Frozen pin verification and `git diff --check` pass.
Read-only source review found one byte-width mismatch in StartSelectCommand;
the final build includes its correction and nonzero-padding regression coverage.
No aggregate unique assertion count is claimed.

Final local artifact SHA-256s (build outputs are not committed):

| Artifact | SHA-256 |
| --- | --- |
| `build/Release/ffseraph_narration.exe` | `58795fa3809c84063d99ce4e04581df1801da77790ae84775df08c0c4b951407` |
| `build/Release/ffseraph.exe` | `28b5738b74726a69ad22244249c3971d29503e6b32027e50171236f9cf97924d` |
| `build/controls-verified-build.log` | `656a24d3a0ae58776178f3de1e34e8e02a813ad9511d449b2a1ce054ff2858f8` |
| `build/controls-story.log` | `cb51b8a1d01c350508550e8416928c9ec1cdfb2c3eca93c986d832383302c40f` |
| `build/controls-menu.png` | `5536c1407216e90a62a5f350cf807f901e5d0a9095b2126c5d740509d519e4b2` |
| `build/controls-target.png` | `a83a59b25ff351c9f015540b7b121cd027205c3244d9e9e5900c46af1c59ff8c` |

Focused coverage includes retail localization, source widget attachment order,
row initialization/enables, descending target order/filtering, cancellation,
count-change rebuild before confirm, original charge modes/Fast Cast/stance masks,
zero-charge queue insertion, duplicate queue guard, KO early return, null-owner
menu cancellation, normal command-memory layout and ordered list release.
The live test proves keyboard results feed actual queue/action ownership.

The Windows menu and target captures were visually inspected: actual battle
background and both actors, readable command labels/name, original enemy `???`
and Back labels, clear selection and controls. Original HUD, skin/font parity,
pointer/touch hit testing, audio and downstream action execution remain separate.

## Reproduction and next implementation

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/controls-verified-build.log
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B -X utf8 tools/export_battle_controls_proof.py
./build/Release/seraph_battle_controls_story_tests.exe ../Android/proper_obb *> build/controls-story.log
git -c core.safecrlf=false diff --check
```

Use `Opening Preview.cmd` for the updated Windows build. Arrows select,
Enter/Space confirm and Backspace cancels a target. The source regression owns
the exact timed confirmation/cancellation schedule above; interactive timing
can change enemy hits and the frame at which the same unsupported action is reached.

Next is **ordinary native implementation**, not an Opus blocker: ChrActionStart
and its reached eligibility/motion/action callees, then the actual encounter
outcome, EndBattle and verified field reload. Do not replace the real route with
a synthetic battle, bypass Fusion eligibility, force death or reuse a pre-battle
event script after return. Item/skill/equipment/Auto, remembered target restoration,
queued actor switching and owned persistent wait-effect release stay explicit.

A future Memorandom command-memory discrepancy is reduced to a precise ARM
question in BATTLE_CONTROLS.md. It does not block this New Game memory0 route;
the disputed combination stops before mutation, with no changed expectations.
