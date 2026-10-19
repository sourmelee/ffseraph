# FFSeraph

Native PC reconstruction of Final Fantasy Dimensions from its decompiled Android
engine, with Mobile Java, FFOracle and FFSmith as supporting references.
Started 2026-09-19. Native reconstruction version **0.1.88**.
Current checkpoint notes updated 2026-10-19.

**The updated opening build is ready.** Double-click [Opening Preview.cmd](Opening%20Preview.cmd).
Enter/Space advances narration and dialogue. In battle, use arrows to select,
Enter/Space to confirm, and Backspace to cancel a target. R restarts; Esc closes.
The real opening now reaches the first encounter, accepts a selected Attack,
executes original combat and completes the scripted ending fade. Sol's actual
HP/MP/status are saved before battle images are released.

The opening now returns to Map 300, heals Sol through the original story,
joins Diana and Glaive, then enters Map 301. Its blank tile layers now use the
original chip-0 movement fallback. Both tested input routes now complete the
first battle and reach the same unfinished help dialog on Map 301:
**Tick 7617** on the automatic Counter route and **Tick 7977** on the earlier
Attack/cancel route. Counter's localized “Miss” effect releases correctly, and
its subsequent battle-script flag now executes through the scripted ending.
Broader battle commands, free field control, full HUD and audio remain in
progress. Timing can vary with player input.
The stop diagnostic is saved in `build/Release/opening-preview-last-stop.txt`.
See [opening preview](docs/NARRATION.md) and [ending ownership](docs/BATTLE_END.md).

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

The real New Game corridor enters Map101 through its pending request, continues
through Map100/200/1/300 and reaches formation150 with actual Sol/member0 and
enemy48 ownership. Native command/target controls submit a real Attack, which
moves forward, applies14 damage and returns home. Subsequent combat reaches the
formation's F0 scripted ending. The original fade and EndBattle save Sol's10 HP /
21 MP, preserve result0x200 and request field mode3. No victory was forced.

The real opening now completes field → battle → field. BattleSceneEnd and
FieldSceneInit run at5302; the actual Map300 request reloads at5305, preserving
actors/party while rebuilding event roots. FullHeal executes at 5306, restoring
Sol to HP 71/MP 21. The actual post-battle root joins Diana/member 6 in slot 1
and Glaive/member 7 in slot 3 at frame 7870, preserving Sol's control ownership.
The real pending request enters Map 301. Its actor motor now handles disabled
tile planes through original chip 0, advancing to frame 7977 / generation 11 /
event 1 / block 2 / payload 232 / opcode 0x76 (`76000000`, ShowHelpDialog).
Sol retains HP 71/MP 21, result 0x200 and battle RNG 144. The party remains
`[0,6,-1,7,-1,-1,-1,-1]`.
[Return ownership and limits](docs/BATTLE_RETURN.md). Free movement, repeat battle
entry, broader commands/results/progression, full UI/audio, saves and later
chapters remain unfinished.

The reported automatic Counter stop was a missing `PlayMissEfc` provider.
The live provider now uses the original bank 0/entry 1 effect, borrowed number
texture, localized 56×16 rectangle and 30 evaluations. A separate New Game input
schedule reaches that miss at 4912 and releases it at 4941. Native bank-5 byte
flags now execute packet `0705800101` at 4951, allowing the original F0 scripted
ending. This route completes scene handover at 4972, reloads Map 300 with fresh
event roots by 4975 and heals Sol by 4976. The actual party joins and pending
map request then reach Map 301 / generation 11 / event 1 / block 2 / payload
232 / opcode 0x76 at 7617. Its battle saves HP 40/MP 21, result 0x100 and RNG
230; story healing restores HP 71. These are distinct actual inputs and results
from the earlier route above. [Miss effect scope](docs/BATTLE_MISS.md),
[battle flag implementation](docs/BATTLE_BYTE_FLAGS.md).

Frozen vector inventory: native **2635 passing / 0 failures / 1402 pending**;
field **1033 / 0 / 3172** across18 transports;350 separate effect cases. All150
whole-action vectors remain pending. Focused native tests are separate evidence,
not a full-game percentage or a combined unique assertion count.
[Checkpoint validation and exact pins](reports/battle-byte-flags-0.1.88.md).
The [disabled-layer evidence](docs/FIELD_DISABLED_LAYER.md) adds 120 original
ARM cell comparisons and 96 complete motor comparisons (704 original calls),
plus seven native groups. Version 0.1.88 extends the native script suite to nine
groups, including four added byte-flag groups. No new FFOracle vector intake or
promotion is claimed.

Prior gameplay fixtures remain pinned to FFOracle0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96. A scoped committed0.19.0 presentation
intake corrects actor motion/facing and adds a separate200 passing/0 failures/
400 pending vector inventory. [Intake scope](docs/BATTLE_PRESENTATION_INTAKE.md).
FFOracle supplies original specifications/vectors; FFSmith is a
supporting asset/presentation reference.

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
