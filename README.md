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

**A verified native opening preview, with battle implementation in progress.**

Actual New Game enters Map101 through its pending request, continues through
Map100/200/1/300 and reaches an encounter with real Sol/member0 provenance.
Native battle startup creates Sol/enemy48 with original state/assets, then runs
fade/waits/message, initialization/monitor scripts and the first enemy turn.
TARGET2 selects Sol with one RNG draw; ACTION0,1 queues Attack1.

Retain **frame4357 / Map300 / phase2 before ChrActionExec active dispatch**,
pending enemy5/action18/sequence2, saved scriptPC6827. Real party/field/resource
owners survive. No applied damage, completed battle or field return yet.
[Current scope](docs/BATTLE_ACTION_REQUEST.md).

The preview draws actual maps/actors, narration/dialogue/name entry and battle art.
Free story-field control, usable battle command/target input, full HUD/effects/audio,
menus/progression/shops and save/continue remain incomplete. Room501 walking/NPC
inspection and the older enemy-only battle probe are separate fixtures.

All21 persistent members, actual640 item/512 magic/645 monster definitions and
50 command gameplay bodies exist. Initial numeric/job/equipment/ability kernels,
field banks, collision/control/motor and image/map ownership have focused evidence.
General records/scheduler/references/reload and active combat remain explicit
boundaries. No old event script may survive eventual post-battle reload.

Latest recorded validation: Release/all66 CTest targets pass,0 failures. Native
battle/progression **2499 passing/0 failing/1538 pending**; field **920/0/3085**
across17 transports; effects separately350 passing. All150 whole actions remain
pending. These are scoped contracts, not a full-game percentage or unique combined
assertion count. [Validation and pins](reports/battle-request-0.1.76.md).

Gameplay stays frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
Newer0.16.2 research was reviewed separately. FFOracle supplies authoritative
specifications/vectors; FFSmith supplies useful asset/presentation reference,
with approximate gameplay kept distinct from original semantics.

[Current progress](docs/PROGRESS.md), [roadmap](docs/ROADMAP.md),
[detailed dated timeline and complete known backlog](reports/progress-assessment-2026-10-08.md),
[conformance](docs/CONFORMANCE.md),
[field reconciliation](docs/FIELD_RUNTIME_RECONCILIATION.md).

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
