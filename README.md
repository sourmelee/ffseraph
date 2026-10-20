# FFSeraph

Native PC reconstruction of Final Fantasy Dimensions from its decompiled Android
engine, with Mobile Java, FFOracle and FFSmith as supporting references.
Started 2026-09-19. Native reconstruction version **0.1.91**.
Current checkpoint notes updated 2026-10-20.

**The updated opening build is ready.** Double-click [Opening Preview.cmd](Opening%20Preview.cmd).
Enter/Space advances dialogue. Battle uses arrows to select, Enter/Space to
confirm and Backspace to cancel a target. R restarts; Esc closes.

Both tested New Game routes complete the first battle, return to Map 300,
heal Sol through the story, join Diana/Glaive and enter Map 301. Its Help dialog
now displays the original How to Play text. Up/Down or the wheel scrolls Help;
Enter/Space continues and Backspace returns. The same event resumes and genuinely
enters Map 1. Native zoom and persistent member/item references now execute.
The next unfinished step queries an active scene effect, at **Tick 7852** on the
Counter route or **Tick 8212** on the established Attack/cancel route. Both
continue to common 267 within that same frame.
Broader commands, free field control, full HUD, audio and saves remain in progress.
Timing varies with input. The stop diagnostic is saved in
`build/Release/opening-preview-last-stop.txt`.
See [Help ownership](docs/FIELD_HELP.md) and [opening preview](docs/NARRATION.md).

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

Both real New Game routes complete battle/field return, FullHeal, Diana/Glaive
joins, Help, Map 1 entry and native zoom. Persistent member/equipment and item
record references now execute against existing loaded owners. Original signed
reads, job/status/ability/party behavior and diagnostics are retained. Missing
owners and unsafe memory aliases remain unsupported; no records are invented.

The common-281 equipment loop now completes and the story reaches **common 267 /
block 32 / payload 7882 / opcode 0x3d**, querying target 11/type 4/index 4:
GetSceneEffectActive. Packet:
`3d00020b00000004000000040609000000070000000800060022`.
Exact reason: `Field reference target 11 requires an unimplemented service at event 267 block 32 offset 7882`.
Both routes retain **7852 (Counter) / 8212 (established), Map 1 / generation 12**;
the new boundary is later in the SAME event pass. The pending current-0/requested-1
view change and original black fade (state/next 1/1, progress/duration 12/12) must
remain deferred. The real map raster and all image owners remain underneath.

Party `[0,6,-1,7,-1,-1,-1,-1]`, Sol HP 71/MP 21, player event 125/layer 0/cell
(66,84)/direction 1, load `[1,0,66,84,1,0]`, battle result/RNG 0x100/230 or
0x200/144 survive. Input schedules and all earlier checkpoints remain asserted.
Retry preserves members, party, battle words, RNG, lifecycle and frame.

Release and all **92 CTest targets pass**, zero failures (145.52 seconds).
768 separate original ARM records and 51 frozen member / 51 frozen item records
pass unchanged expectations. Full mixed reference families remain pending.
Registered native 2635/0/1402, field 1033/0/3172 across 18 transports, 350 separate
effects and presentation 200/0/400 remain unchanged; all 150 whole actions remain
pending. These overlapping groups are not a unique total or completion percentage.
All 82 prior input entries, five party, 15 Help, 17 zoom entries and 55 frozen
gameplay source files verify. No sibling source is adopted or modified.

Gameplay remains 0.13.0/`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`;
presentation remains 0.19.0/`c0cc6681b255aace4c8695688b418df374d21897`.
Full perspective/fog/GL, field input, broader combat/menus, audio, saves and later
story remain open. Next recommended story target: the reached scene-effect query.
Present alternatives before implementing another milestone; one verified local
commit per milestone, never push.

[Scope](docs/FIELD_MEMBER_REFERENCES.md), [validation](reports/member-references-0.1.91.md),
[input hashes](reports/member-reference-fixtures.json),
[GitHub Desktop description](reports/commit-0.1.91.txt).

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
