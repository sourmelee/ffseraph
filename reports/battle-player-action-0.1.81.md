# FFSeraph0.1.81 — player attack to original scripted ending

2026-10-12. Starting HEAD **ed83887d731a77aeba145664d1692dd8c7b90313**, the
separately verified/committed0.1.80 controls checkpoint. Ending HEAD is the local
commit containing this report (`git log -1 --format=%H -- reports/battle-player-action-0.1.81.md`).
No push. Earlier session start was d56331a06d23982c1f1fad2afdf4c7cf84c1957a.

## Result

The real opening crosses its4531 action10/step0 boundary, executes Sol's chosen
Attack and completes the entire parent action. Enemy48 HP43→29, with original
motion/effect/damage/home ordering. Further native combat reaches the actual
formation monitor's scripted end request. **Retain5285/Map300 before BattleScaduleEnd**.
No artificial victory, actor, scene or event continuation was inserted.

Battle completion/writeback/reload have not executed. The next task is ordinary
native integration from the existing battle-core and field-runtime contracts,
not an unresolved original-engine semantic or a new Opus research question.

## Changed files and native systems

- `src/battle_fusion.h/.cpp`: real boot table ownership/decoder and original
  learned/RNG/component/eligibility order, explicit positive-match result.
- `src/battle_action_exec.h/.cpp`: ChrActionStart parent/pass/Backup/epilogue,
  original messages/script/child/movement service calls and explicit Fusion stop.
- `src/battle_physical.h/.cpp`: original direct-index IsBothHand query, wired into
  the already-verified critical and physical pipeline.
- `src/battle_startup.h/.cpp`: actual forward actor movement, preserving existing
  object execution and home path.
- `src/field_story.h/.cpp`: real table/member/model/object/script/text ownership;
  the current shared scene and actual queued command drive every call.
- `tests/battle_player_action_tests.cpp`, `tests/battle_player_action_story_tests.cpp`:
  focused contracts and genuine story execution to phase6. Existing startup test
  gains forward movement timing; existing controls test retains completed4531 prefix.
- CMake/version metadata, current handoff/progress/conformance/roadmap/changelog,
  scope/report, pin verifier/manifest and GitHub Desktop commit description.

[Exact implementation/source ordering and limitations](../docs/BATTLE_PLAYER_ACTION.md).
The original source and frozen executable models agree on the reached path.
No new ARM run is claimed; isolated native tests are not whole-action verification.

## Live trace and preserved state

Opening confirmations533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200;
Attack4500, cancel4504, Attack4508 and enemy confirmation4512. No player commands
after that. Original encounter request:4238/Map300/common257/block11/payload406/
opcode50, operands150,0,0,2,31,18,2. The same request/scene persists throughout.

| Tick | Proof |
| --- | --- |
| 4531 | Actual action10/step0, actor0, HP55/43, RNG12, phase2. Sol member+bc=1, learned owner0; Fusion is genuinely enabled. |
| 4532 | 49 unlearned rows of the50-row retail table consume49 Rand256 calls; no match. RNG61; parent step2; x388. |
| 4533/4534 | x376 while moving at4533; original object movement completion clears next tick4534. |
| 4536 | Parent step100 retains its record while nested physical action1 owns depth1. |
| 4537 | Pending enemy HP delta-14, actual HP43 unchanged, RNG64; original effects must complete before application. |
| 4564 | Chosen attack parent completed, HP55/29, player x400, actor0 depth-1/inactive; original ATB restart. |
| 5284 | Actual formation monitor executes F0 at108119 and returns at108121, requesting phase6/flags0x200. |
| 5285 | Retain before BattleScaduleEnd, HP10/23, RNG144, no pending actions. |

Retained frame5285 / Map300 / generation9 / game4 / phase6 / formation150.
Main1000 completed/gates1001/scene1011, scheduler713 passes, BSCcursor108121,
6111 instructions/615 popped frames. No live BSC instruction is unsupported here;
the boundary is the next scheduler callee after the script's normal completion.
Last field event location remains4238/common257/block11/payload406/op50.

Persistent21 members,7 local/33 total field events,1 root; Sol/enemy object ids31/30
(portable handles32/31), textures14/19 survive. Menu owner remains active when the
script requests end; its original end-phase release must still run. Retried stop
and read-only drawing preserve battle words, lifecycle and RNG. No no-death flag,
formation result or synthetic action was changed to produce this outcome.

## Frozen input inventory

Gameplay authority: **FFOracle0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96**.
All eight fixture SHA-256s, three import manifests, reused model/source/function
hashes and boot/chara/message/BSC retail inputs are pinned in
[battle-player-action-fixtures.json](battle-player-action-fixtures.json).
The verifier checks inherited authority before writing evidence. FFOracle/FFSmith
remain read-only; observed sibling heads are recorded separately from tested inputs.

No new imported vector files, changed expected outputs or promoted families.
Native2635 passing/0 failures/1402 pending; field920/0/3085 across17 transports;
350 separate effects. All150 whole-action vectors remain pending. No aggregate
unique assertion count is inferred from grouped/native tests.

## Validation

Release build and all **79 CTest targets passed**, zero failures (289.57 seconds).
Retail regressions:327 core,302 field,62 walking,792 collision and553 actor
checks, all zero failures. Frozen-input verification and `git diff --check` pass.
The updated Windows build was captured and visually inspected at4540 (swing),
4554 (original14 damage number) and5285 (retained ending request). The snapshot
schedule omits the cancellation detour, selecting4500/confirming4512, and reaches
the same5285 state; the regression independently covers cancellation.

Final local artifact SHA-256s (build outputs are not committed):

| Artifact | SHA-256 |
| --- | --- |
| `build/Release/ffseraph_narration.exe` | `fbf52316c2357c2d264bb09a803f871b6b9fbb75957d6e5ef247df66923794fe` |
| `build/Release/ffseraph.exe` | `e199c606ade91fe9550f2e821f5993dcf40b4b14063e708b97b302840f743d66` |
| `build/player-action-verified-build.log` | `be4623446ed2d497a00d762ec8e08b1768ed8b35b4f400355008a8d621854439` |
| `build/player-story.log` | `228e292d04e5b0a833b2d286f51ce2cbd276383c10591dfb93b806da25bf62c0` |
| `build/player-attack.png` | `0778fd2ae590a565d492287cb676c238692b833b459e9a8530240280cd068d30` |
| `build/player-damage.png` | `ee7a7279c9711c3d14e463c28175f97ed2510548df006971ac5856c7066cbb4b` |
| `build/player-end.png` | `6b039473de8ba59ae10d994e2947e3953efcade76858618108ec66e047ae410f` |

Focused checks cover zero-rate/irrelevant Fusion draws, learned/disabled/link
short-circuits, spell sealing, source member-index equipment semantics, nested
parent preservation, command masks, apply-before-epilogue, repeat-pass living-side
guards, Backup reverse order/sequence restore, movement completion and retained
live-state stability. Existing physical/effect/damage tests remain intact.

## Reproduction

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/player-action-verified-build.log
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B -X utf8 tools/export_battle_player_action_proof.py
./build/Release/seraph_battle_player_action_story_tests.exe ../Android/proper_obb *> build/player-story.log
git -c core.safecrlf=false diff --check
```

`Opening Preview.cmd` runs the updated Windows prototype. Use arrows and
Enter/Space for Attack/target, Backspace to cancel a target. Interactive timing
can change HP/RNG and the tick reached; the exact schedule above belongs to the
headless regression. Original broader menus, HUD/audio and final field return
remain unfinished. See [GitHub Desktop comment](commit-0.1.81.txt).
