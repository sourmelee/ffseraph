# Native keyboard control — 0.1.26

Updated 2026-09-28. `Walk Preview.cmd` now uses the recovered keyboard branch of
the original field controller. Assets and controls are unchanged. The native
camera from0.1.25 remains connected.

## Visible behavior

Up, Down, Left, Right is the original priority when several directions are held.
A new direction cannot redirect an active tile step. A blocked direction that
differs from the actor's facing issues a stationary turn. Holding a blocked
direction already faced does not issue a replacement action: a walking animation
can remain active against the obstacle. Releasing input issues the idle command.
Completion is signaled exactly on the final movement tick, not repeatedly while
standing at the destination.

The room fixture still has one explicit Sol actor and no active NPCs/events.
The controller receives an explicitly ready scene with no input locks. It records
interaction requests and movement-complete signals for testing; these do not
trigger story scripts. NPC conversations, warps, encounters and menus are pending.

## Native contracts

`src/field_control.cpp` reconstructs:

- GetPassFlagsOfControl's combination of map candidate/block bits with the
  common-event direction restriction result. Low four bits identify candidates;
  the next four mark which candidates are blocked.
- SetMoveCharaControlParam's choice among candidates, with blocked candidates
  becoming face commands0x10..0x13. Already facing a blocked candidate returns-1,
  leaving the action unchanged. No candidates returns wait command0x0b.
- MoveCharaControl's keyboard dispatch gates and ordering. Active movement or a
  foreground event postpones new input. Otherwise input requires no synchronous
  event, unchanged upper16 event-flag bits, map age greater than15, and no captured
  touch. Disabled/no-key input restores normal speed and issues idle0x90.
- Keyboard input preserves/restores normal speed via the original false branch of
  SetCharaCommand. Supported flat walk0..3, face0x10..0x13 and idle0x90 setup are
  reconstructed; duration uses the original normal-speed table. Sol remains at
  six ticks per tile. Other action modes stop explicitly in the fixture.
- Active-hit request before motor advancement; player_move_end/type0x13 after
  advancement only when action2 has elapsed exactly its duration. Field flags
  retain their original semantics; the preview clears its observed completion
  marker between frames and counts notifications without running story handlers.

Services for collision/events, random draws, command execution, motor advancement
and interaction are explicit. The isolated dispatcher accepts their results; it
does not invent a live party or event state. The current fixture reuses the
validated map-only collision and flat walk motor and original animation tables.
Orientational locks, layer changes, jump/fly actions, autonomous/event movement,
analog slide-pad behavior and mobile UI mutations are outside this implementation.

The original selector requests a random draw even with one candidate. Every
keyboard direction here has one candidate, so Rand(1) necessarily returns zero;
the preview counts the request. It rejects multi-candidate selection without a
real random source. Native selector tests supply explicit draws for multiple
candidates. This does not establish a live global RNG stream or seed.

The desktop key mapping and33ms presentation timer are PC choices. Original
control tick ordering is distinct from proving Android wall-clock frame cadence.

## Original evidence

Primary source: `../Decomp/Functions/libjniproxy_c.c` and the original arm64-v8a
libjniproxy.so with SHA256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Ghidra labels add0x100000 to these ELF addresses:

| Routine | ELF VA | Recovered part |
|---|---|---|
| SetCharaCommand | 0x3b71dc | keyboard false branch and command table decode |
| MoveCharaControl | 0x3b77f8 | keyboard gates, calls, speed and completion |
| MoveCharaAction | 0x3b7d7c | elapsed increment and motor/animation ordering |
| SetMoveCharaControlParam | 0x3b8014 | candidate selection and blocked turns |
| GetPassFlagsOfControl | 0x3b80e4 | map flags plus event restrictions |
| MoveCharaActiveHit | 0x3b83cc | next integration boundary, currently an explicit service |
| GetPassFlags | 0x3b958c | candidate/block layout, underlying map/actor checks |
| CalcCharaAnimeSpeed | 0x3ba3dc | normal movement duration |

Keyboard masks: Up0x20000, Down0x80000, Left0x10000, Right0x40000.
Actor int indices: facing6, speed0xc, elapsed0x11, duration0x1a, action0x1e,
saved speed0x2e. Original dispatch writes key-active at FieldClass+fc20,
move-ended at fc21, idle counter at fc24 and trigger list f2cc/f2d0.
Keyboard passes false to SetCharaCommand at0x3b7c34; touch's separate call passes true.
Do not replace normal six-tick movement with the global special-duration5 path.

FFOracle d0f752d supplies the read-only ARM harness and existing map assets.
FFSmith189e0ce documents MoveCharaControl as unported; its approximate player
controller is not used. Both repositories and their imported fixtures are unchanged.

## Verification

The exporter uses FFOracle's existing ARM harness against synthetic objects:

| Fixture kind | Cases | Original execution and prescribed services |
|---|---:|---|
| Pass masks | 1,296 | Every valid map mask and16 event results; map/event results prescribed |
| Selection | 868 | Every valid candidate/block combination, facing and selection; pass result and random draw prescribed |
| Keyboard dispatch | 512 | Key combinations and gates; explicit pass/sync/touch/pad results, command recording and post-motor state |
| Flat commands | 540 | Original command decoder/helpers and duration routine; SetCharaAction records the decoded scalar arguments |

The dispatcher tests compare command, pass request, draw demand, call ordering,
speed cache, idle/key state and exact completion trigger contents. The command
cases use a synthetic eight-entry speed table and verify walk/turn/idle duration,
facing and restored speed. These3,216 cases replay natively with ten local/inventory
assertions (3,226 checks). This is scoped differential verification, not a complete
original field tick: collision, event execution, RNG algorithm and full motor/
animation ownership are not verified by the prescribed-service cases. Unexpected
stub calls fail the exporter; accepted seams are listed in its JSON report.

Eight additional retail walking checks verify draw/interaction counts, no new
input during movement, completion without duplicate signals, retained blocked
action, a stationary blocked turn and simultaneous-key priority. At tile(6,3),
the upward wall and right-hand obstacle are blocked; the left neighbor is walkable.
All54 walking checks,661 reconstruction checks,788 camera checks,2,137 BSC cases
and11 presentation checks pass across seven CTest targets.

From FFSeraph:

```powershell
./build.ps1 -Retail
./build/Release/seraph_control_tests.exe tests/fixtures/field_control_arm.txt
./build/Release/ffseraph_walk.exe ../Android/proper_obb --route UUUUUUUU --snapshot build/diagnostics/field-control-wall.png
./build/Release/ffseraph_walk.exe ../Android/proper_obb --route UUUUUUUR --snapshot build/diagnostics/field-control-turn.png
```

Optional fixture regeneration uses the same ignored build/arm-oracle-deps
Unicorn2.1.4/pyelftools0.33 installation as the camera exporter:

```powershell
python -B tools/export_control_arm_vectors.py
```

Reports: `field-control-arm.json`, `field-control-checks.txt`,
`field-walk-checks.txt` and `build-and-tests.txt`. Native executables do not run
Python or the Android binary. Initial scene pixels still match the independent
FFOracle composition exactly; wall/turn snapshots were visually inspected.
Live desktop keyboard and monitor flicker have not been captured automatically.

Next: reconstruct occupancy/appearance state and original active/passive-hit
event selection. The opening effect0x25 at frame659 still needs playback and live
ownership before the room renderer can be connected to actual story progression.
