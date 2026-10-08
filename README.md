# FFSeraph

Native PC reconstruction of Final Fantasy Dimensions from its decompiled Android
engine, with Mobile Java, FFOracle and FFSmith as supporting references.
Started 2026-09-19. Native reconstruction version **0.1.76**.

**The updated opening build is ready.** Double-click [Opening Preview.cmd](Opening%20Preview.cmd).
Enter/Space continues narration and dialogue; Enter accepts the name. P pauses,
N steps, R restarts, Esc closes. The real New Game story reaches the first battle
handover on Map300, finishes initialization at4274, then fades in, shows “Sneak attack!” and applies waiting poses. It executes the real enemy initialization and formation checks, then starts the first enemy turn, retaining frame4357
with the first real Attack queued before native action execution (scheduled validation trace). It now shows the actual loaded
maps and characters behind text and titles; audio and playable battles are pending.
The stop diagnostic is saved in `build/Release/opening-preview-last-stop.txt`.
The cemetery's tombstone/knight depth and the naming caption's drawing freeze
are repaired. Drawing errors now show their stop reason in the current frame.
New Game now also owns its21 original persistent combat members, including
Sol's level 3 equipment/Counter/stats. The real battle scene entry now completes
its actor/queue prefix, shared texture/effect reset, actual script-buffer load
and native menu ownership. InitBtl now prepares real Sol actor0/object31 with
refreshed stats and enabled original commands, then completes his real image,
animation, neutral palette and equipment setup. Actual actor5/enemy48 owns its
real image/animation, center position and equipment. Initiative produces59 escape
frames and one enemy turn of ambush debt, no RNG. Native background0/palette0
is now installed in shared texture12; field-element work is cleared and the
actual formation's absent initialization hook is checked. Original appearance,
enemy-row calculation and initial turn timing execute. Sol starts empty (0/1440);
enemy48 starts full (1568/1568), front row, with no randomness. The tail now
reserves BGM31 and updates the real objects once, then returns1. The fade-in, original startup wait and60-frame initiative message execute, followed by actor0/5 waiting poses.
The actual gauges advance to Sol32/1440 and enemy1584/1568; no-death flags survive. Enemy48 selects Sol and queues actual Attack1 with one RNG draw. Clocks reach7 and lifetime object executions73. Playable combat remains pending.
See [startup completion](docs/BATTLE_STARTUP.md), [startup timing](docs/BATTLE_TIMING.md)
and [actor placement](docs/BATTLE_APPEARANCE.md).
At the stop, a labelled stationary battle art preview shows the requested
native background and the real Sol/enemy assets. Press B to switch to the captured
field stage. This read-only preview reads their actual placement/facing and does not
advance the retained battle scene. See [battle rendering scope](docs/BATTLE_RENDER.md).
Numeric actor services are verified; playable battle remains pending.
See [opening preview](docs/NARRATION.md).

`NPC Preview.cmd` opens the room501 NPC inspection fixture. Walk with arrows/WASD,
press Space to inspect talk selection, and H to show/hide the NPC. Original
appearance, collision and animation state are connected; dialogue and the real
opening remain separate. See [FIELD_MOTOR.md](docs/FIELD_MOTOR.md).

A [field walking preview](docs/FIELD_WALKING.md) is ready: double-click
**Walk Preview.cmd**, or run `./build/Release/ffseraph_walk.exe ../Android/proper_obb`.
Walk Sol around original room501 with Arrows/WASD. P pauses, R resets, Esc closes.
It uses the existing assets, original sprite animations, directional map collision
and six-tick steps. This separate inspection scene has no active story events,
NPCs, map exits, battles or game menus. The [original field camera](docs/FIELD_CAMERA.md)
now follows Sol using the map's own settings. The [original keyboard control rules](docs/FIELD_CONTROL.md)
handle direction priority, blocked turns and step completion. Desktop key mapping
and timer cadence remain PC choices.

The intended product is a native executable with recovered original game logic
and PC implementations of platform services. It will not execute the Android
binary or use FF5's executable as its host.

## Current result

**Native opening execution and a headless battle implementation in progress.**

The real opening completes initialization, fade-in, waits and “Sneak attack!”,
then runs enemy48's actual turn. TARGET02 selects Sol0 and ACTION0,1 queues the
original Attack command. Retain **frame4357 / Map300 / phase2 before ChrActionExec**,
with pending enemy5/action18/sequence2 and saved scriptPC6827. One original RNG
draw; real field/party/image/animation owners survive. Original HUD/input/audio,
attack execution, combat damage and field return remain pending.
[Current scope](docs/BATTLE_ACTION_REQUEST.md).

The [FFOracle reconciliation](docs/FFORACLE_RECONCILIATION.md) is the current
implementation ledger. All **2,137 upstream BSC fixture cases pass in C++**.
Another **18 complete data-loader, 204 member-derivation, 16 actor,30 player-command 38 timing,40 screen and8 action-wait/8 script-start records pass**; the remaining **1,538** pinned
battle/progression cases are explicitly unimplemented (the original intake had1,740).
The exact eight-file snapshot is recorded in the
[current validation](reports/battle-request-0.1.76.md). Native
[battle state and RNG](docs/BATTLE_STATE.md) now decode every frozen routine
family without changing the classification of those state-intake checks.
[Native tables](docs/BATTLE_TABLES.md) load actual boot definitions during New Game;
[member initialization](docs/BATTLE_MEMBERS.md) creates the 21 real persistent records.
[Actor services](docs/BATTLE_ACTORS.md) verify numeric transfer and execute the
real scene-entry prefix. [Player model ownership](docs/BATTLE_PLAYER_MODELS.md)
now completes Sol's setup through the actual encounter request. [Enemy setup](docs/BATTLE_ENEMY_SETUP.md)
creates enemy48 from the same live formation. Another
**350 effect cases** pass in a separate native suite. This verifies
isolated VM contracts, not a complete battle. See [conformance](docs/CONFORMANCE.md).

The [native field runtime](docs/FIELD_RUNTIME.md) now loads map0's original field
images, executes the opening palette/fades and timer, and keeps common events
0x105/110/118 running. It reaches **event1/block3, narration53, at frame52**.
Native [resource ownership](docs/FIELD_RESOURCES.md) supplies the
[palette controllers](docs/FIELD_PALETTE.md); both original ICP images decode to
the same pixels as the independent Toolkit PNGs. The headless CLI retains this
boundary until a text/font provider is attached.

A new [native narration window](docs/NARRATION.md) attaches that provider and
shows the original English opening text with progressive color reveal and
input-driven dismissal. Run `./build/Release/ffseraph_narration.exe ../Android/proper_obb`.
Enter/Space continues, P pauses, N steps, R restarts. It uses a Windows font and
the actual live [field composition](docs/FIELD_STORY_RENDER.md). Following confirmation,
the original event creates and draws the title logo at frame659, releases its
effect wait on660, then waits for input at697. With explicit confirmations at533
and700, [native keyboard waiting](docs/FIELD_KEY_WAIT.md) reaches scripted logo
removal at737 and the original Prologue title at748. It waits for another key;
third explicit input800 schedules the original music/visual fades. At831 the
script executes **common event0x104/block35/payload2362/opcode0x41**, requesting
map101 with operands101,0,1,1,0. The [map-request handoff](docs/FIELD_MAP_CHANGE.md)
finishes old-frame cleanup. The [live map lifecycle](docs/FIELD_MAP_LIFECYCLE.md)
now releases Map0 and enters Map101 at832 through the pending request. Frame833
runs destination boot logic and hides actor6 through its
[persistent visibility state](docs/FIELD_ACTOR_VISIBILITY.md). It then executes
[actor6 elevation2 tiles](docs/FIELD_ACTOR_POSITION.md) and the
[camera/map-view commands](docs/FIELD_VIEW_COMMANDS.md), then starts actor8's
command sequence and waits for its owner. Parallel common0x105 sets player speed,
resets dungeon state and schedules minimap view. [Native far/minimap work](docs/FIELD_VIEW_TAIL.md)
allows the real frame tail and all fourteen actor8 steps to complete. The story
then requests Map100 at1081 and enters it at1082. The live event awards300 gil, moves NPC2 down, poses and locks its animation.
[Native dialogue](docs/FIELD_MESSAGE.md) displays story message50 and accepts
confirmation1360. The original request1395 loads Map101 again at1396 with
player2,1/direction0. Actor6 increases speed and completes26 elevated steps at1562.
The real requests enter Map200 at1616 and Map1 at2254. Map1 now executes its map flags, camera offset, teleport and actor19 action queue.
Native item418 stock preserves the real New Game inventory/catalog; the actor19
queue finishes2450. The real pending request2503 enters Map300 at2504.
The first real battle instruction4238/Map300/common257/block11/payload406/opcode50
executes with formation150 after native party/caller queries. Actual encounter
effect6/45 runs32 ticks, releases4273 and requests game mode4/return3/Map300.
InitBtl returns1 at4274; ten fade frames then retain4285 before BattleMain,
after the caller adopts state2. Startup wait5 and both turn gauges remain intact.
No completed battle/return cycle.
Earlier work includes two verified stationary jumps and
native collision/walking/shake and real Map1/Map300 return requests. [Camera offsets](docs/FIELD_CAMERA_OFFSETS.md) preserve the original owners.
[Elevated actor evidence](docs/FIELD_ACTOR_ELEVATED.md). All800 message/screen/scene vectors pass at their declared scopes;
full scheduler/frame families remain pending. See [story money](docs/FIELD_STORY_MONEY.md).
Map101 has its real player, eight character events, image/animation bindings,
shadows, far background and event roots. Requested direction0 is retained.
[Logical sound scheduling](docs/FIELD_BGM.md) is connected; audio playback remains
unimplemented. The existing [bank reset](docs/FIELD_MAP_SELECT.md) and
[character-image cleanup](docs/FIELD_MAP_IMAGES.md) run at their original lifecycle points.
Native [effect playback](docs/EFFECT_PLAYBACK.md)
uses the original layer evaluation and actor/controller ownership. Map chips,
far backgrounds, actors/shadows, completed palette colors and type0 fades/flash
are connected to the opening window. Windows text, flat 2D rasterization and
the documented remaining presentation seams do not claim Android pixel parity.
Formation150/script1000/enemy48 and the real Sol/member0 party are established.
Native640 item/512 magic/645 monster definitions are owned; persistent member
initialization and battle actor derivation remain pending.
See the [0.1.23 checkpoint](docs/CHECKPOINT_0_1_23.md).

A [native visual preview](docs/NATIVE_PREVIEW.md) is now available on Windows:
`./build/Release/ffseraph_preview.exe ../Android/proper_obb`. It displays an
original battle background and enemy 48's original sprite in a resizable window.
Original keyframes and loops are supported, with corrected source-sheet axes.
The default is the original neutral enemy resting pose at formation 150's base
position. Left/Right browse sequences; Space pauses, N steps, R returns to rest.
The 640x384 logical battle canvas and steady background placement are recovered;
background choice and playback cadence remain provisional. Combat is pending.
See [progress and prototype estimates](docs/PROGRESS.md).

- Compiles to Windows x64 using C++17 and the installed Visual Studio compiler.
- Reads original `form.bin`, `bsc.dat`, and enemy life stats from `boot_data.dat`.
- Recovers mode-100 script entry lookup and a limited instruction subset.
- Implements variables/flags, signed branches, actor identity and life-parameter
  reads, and the isolated phase-6 end sequence with original fade/wait ordering.
- Stops on unreconstructed behavior instead of inventing values or skipping it.
- Reconstructs party HP/MP recovery and status writeback in an isolated cleanup module.
- Reads original starting character records from `chara_set.dat` for inspection.
- Decodes separate learned ability/magic lists and their original bit masks.
- Reads level/job-growth tables and calculates initial stats before equipment,
  under explicit zero-mastery/no-permanent-boost assumptions.
- Reads item records and reconstructs their direct five-attribute bonus pass.
- Reads passive definitions and tests original selection and numeric bonus stages.
- Applies passive flags, modifiers and command-level masks from explicit context.
- Collects passive candidates in original order from explicit source snapshots.
- Resolves linked spell knowledge and refreshes a job's built-in ability list.
- Reconstructs equipped ability-slot insertion, continuations and replacement.
- Connects initial slots, knowledge, passives and partial stats in a single probe.
- Reads all 16 scenario records and reconstructs the original party seeds before
  field events; inspect with `--inspect-scenario-start`. See [scenario startup](docs/SCENARIO_START.md).
- Reads original map archives, default spawn and field-event records; inspect
  with `--inspect-field-map 0`. See [field assets and opening route](docs/FIELD_EVENTS.md).
- 536 synthetic checks plus 125 retail-data/packet checks pass (661 total), with
  another 788 camera checks, including 768 cases executed against original ARM code.
  Another 3,226 controller checks cover 3,216 original ARM reference cases with
  explicit service boundaries. These are separate from the 2,137 FFOracle BSC cases.
  Seven Windows CTest targets pass,
  including 11 additional presentation checks for the [preview flicker fix](docs/PREVIEW_FLICKER.md).

Retail evidence: bank 0 formation 150 selects script 1000 and enemy 48. Under an
**explicit enemy-only test fixture**, the enemy starts at the original level 2,
43 HP and 5 MP. Its full-health mode-100 script frame now completes. Parameter 9
is remaining HP percentage, verified against the Android binary jump table.

A separate, explicit 12-HP test scenario follows the original below-30% branch,
sets control bit 8, requests phase 6, drains the outstanding script, and advances
the isolated end phase to scene 4 (cleanup). At 13 HP the truncated percentage is
30 and that branch is not taken. Damage itself is not being simulated here.

The actual prologue party, action-priority scheduler, battle-actor rendering, full cleanup, and
field return remain absent. These traces do not mean the prologue battle works.
The [party writeback module](docs/BATTLE_CLEANUP.md) is verified with explicit
snapshots; the CLI still stops at the cleanup boundary until real party state exists.

## Build and verify

From this directory in PowerShell 7, with Visual Studio 2022 C++ tools and CMake:

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_walk.exe ../Android/proper_obb
./build/Release/ffseraph_preview.exe ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-initial-state
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-start-data
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-field-map 0
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-effect 7 72 1
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start ../Android/raw_obb
./build/Release/ffseraph.exe ../Android/proper_obb 150
./build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture
./build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture --enemy-hp 12 --run-end-sequence
```

Conformance tests use a Python3 interpreter to import unchanged sibling-repository
fixtures. If needed, configure it once with `./build.ps1 -OraclePython 'C:/path/to/python.exe'`.
Normal native executables do not use Python. The field trace intentionally exits2
at the pending narration service. Its optional final argument chooses the image
directory; data files still come from the first directory. Existing assets can
stay where they are. Raw images preserve original logical size/filter metadata;
converted PNGs lack that metadata and leave it unknown.

The first probe stops before actor lookup (exit 2). The second completes only the
script frame (exit 0). The last uses an explicit damaged-enemy fixture and reaches
the cleanup boundary (exit 5). The isolated end driver assumes no other queued
actions and an initially idle fade. It is not the complete battle scheduler.

`--inspect-start-data` prints 21 original starting character records, including
equipped ability slots, learned lists and pre-equipment base stats, and exits 0.
It needs existing `chara_set.dat` and `boot_data.dat` in the asset directory. It does not initialize
the active party. See [starting party research](docs/STARTING_PARTY.md).
See [player base statistics](docs/PLAYER_STATS.md) for the calculation's scope.
The additional `direct_item_probe` applies only direct attribute bonuses to that
base snapshot. See [equipment research](docs/EQUIPMENT.md); passive and other
equipment effects are still absent, so this is not final combat initialization.
The [passive reconstruction](docs/PASSIVES.md) is independently tested; actual
equipped-slot snapshots and stat-probe integration remain pending. The new
[knowledge and innate-ability probes](docs/MAGIC_KNOWLEDGE.md) assume empty shared
knowledge and do not represent actual prologue progression. The
[ability-slot probe](docs/ABILITY_SLOTS.md) uses the job's original base capacity.

Exit 1 = invalid input, 2 = unsupported, 3 = unserviced wait, 4 = phase transition
requested, 5 = cleanup boundary. Without `--run-end-sequence`, the 12-HP scenario
stops at the phase request (exit 4). The instruction budget is 1,000; the end
driver is bounded to 100 updates. Update counts are not claimed to be milliseconds.

The build script normalizes duplicate environment variable casing in child
processes because this environment supplies both `Path` and `PATH`, which
otherwise breaks MSBuild. It does not change machine settings.

For another compiler/platform: standard CMake configure/build and CTest should
work, but only the Windows x64 Release build has been verified.

## Project boundaries

The [integrated initial-state probe](docs/INITIAL_STATE.md) processes all 21
characters with explicit zero-mastery/empty-shared-state assumptions. Twenty
produce partial numeric results; character 13 stops at an unreconstructed eighth
passive-stat target (exit 2). These are not final combat stats or the actual party.

- Android routines are authoritative for Dimensions. Mobile Java clarifies
  intent but does not override Android differences.
- Toolkit parsers, annotations, and extracted assets remain useful evidence.
- FFSmith remains intact as a separate implementation and visual reference.
- FFSeraph may implement recovered original resource loaders directly. Its
  fidelity goal does not inherit FFSmith's baked-bundle-only restriction.
- PC input/window/audio/filesystem services will be implemented natively.
- Unsupported logic must remain explicit. A successful build is not proof of
  original-game equivalence.
- External game assets and original decompilation exports stay in their existing
  locations. This folder contains reconstructed source, tests, and project notes.

Start with [the reconstruction ledger](docs/BATTLE_SCRIPT.md),
[the next-session handoff](HANDOFF.md), and [the roadmap](docs/ROADMAP.md).
Saved test output is in `reports/`.

See [actor parameters and binary evidence](docs/ACTOR_PARAMETERS.md) for the new
findings. `tools/audit_binary.py` independently verifies binary identity,
instruction signatures and the Toolkit monster decode; it requires Python and
the installed NDK LLVM tools, not for building or running the native executable.
