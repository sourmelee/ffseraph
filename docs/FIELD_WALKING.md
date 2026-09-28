# Native field walking preview — 0.1.26

Updated 2026-09-28. Windows executable: `ffseraph_walk.exe`.

Double-click `Walk Preview.cmd` in FFSeraph. It uses the existing
`../Android/proper_obb` folder; no copying or new asset placement is needed.
Alternatively, from FFSeraph in PowerShell:

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_walk.exe ../Android/proper_obb
```

Arrows or WASD walk. P pauses/resumes, R returns to the map's default spawn,
Esc closes. Releasing a direction finishes the current step. Changing direction
mid-step takes effect on the next step. Losing keyboard focus clears held keys.
Resize preserves the scene aspect ratio. Presentation uses the shared offscreen
buffer from the flicker repair.

## What the preview is

An explicit native asset/movement fixture: map501, Sol's starting appearance,
default spawn `(layer0,x6,y10,direction0)`. It reads original map/chip/animation
files directly in C++; FFOracle and FFSmith are research/verification references,
not runtime dependencies. It does not manufacture a live story party.

The room is21x14 tiles, uses mc19/0 and mc20/0, with layer0 below Sol and layer1
above him. A wall clock at tile(19,1) uses the original three-frame ping-pong
animation with14 ticks per phase. The fireplace art is static. Both map-chip
sheets and Sol's original ICP images decode identically to the converted PNGs.

Sol uses fldchr13/0 and field_anm entry1 from member0's decoded appearance.
The animation supplies source rectangles, offsets, flips, duration keys and loops;
no handwritten walking-frame grid is substituted. The up idle rectangle is
`(1,51,48,48)` at local anchor `(-24,-48)`. The field animation header's image
reference is `(0,16)`; SetCharaAnimeControl explicitly binds character texture0.

Supported movement is the original flat, cardinal32-pixel step calculation,
with signed integer division. InitPlayer's normal speed3 resolves to6 ticks from
field_constant.dat. Collision tests both source outgoing and destination opposite
direction bits, plus supported chip/plane blocking overrides. Unsupported wrap,
layer transitions and other special terrain stop explicitly.

The [original camera calculation](FIELD_CAMERA.md) now follows Sol separately for
each layer using the map's scroll factors and edge-clamp flag. Map501's raw flag
does not clamp: Sol stays centered and the original outside-map chip fills the
edges. Its initial camera is(-112,144). The standard640x384 field viewport is also
confirmed in the original constructor; version0.1.24's clamped camera was provisional.

The [original keyboard controller](FIELD_CONTROL.md) now chooses commands, applies
up/down/left/right priority, retains active steps and handles blocked turns. Holding
an already-faced wall retains the current action, including walking animation;
turning toward another blocked direction uses its original stationary face command.
Releasing the keys returns to idle. Each completed step emits one captured
player_move_end signal; no story event is dispatched in this fixture.

Desktop key mapping, the33ms timer and footer are PC preview choices. Analog input,
full original event/controller services and scripted camera lifecycle are pending.
NPCs, conversations,
exits/warps, story scripts, encounters, audio and menus are inactive here. In
particular, walking into the doorway will not change maps.

The real opening narration preview still stops at effect0x25/frame659. This new
executable neither skips that command nor advances its story state.

## Evidence and corrections relative to the companion projects

Reviewed FFOracle (`Python`, d0f752d): docs/formats/maps.md, animations.md,
sprites.md, events.md; maps/android.py, maps/capk.py, animation/parser.py and the
existing files_io/extract_tab.py compositor. Reviewed FFSmith (`Engine`,189e0ce):
movement, collision, rendering and UI system docs, field.cpp and RE roadmap.
Both repositories remain untouched.

FFOracle's map-layout/chip/image work is reusable. Its map compositor independently
matches the entire initial native640x384 RGBA scene, with Sol's ANM-specified idle
frame added:245,760 pixels compared, zero differences. Existing FFSeraph sprite
axis and four-byte image-reference corrections remain authoritative over older
FFOracle animation comments.

FFSmith explicitly labels its player speed and menu implementations provisional.
The native preview does not copy its2-pixels/tick speed, collapsed nonzero-nibble
collision or approximate menus. The Android direction table proves
`0=Up,1=Down,2=Left,3=Right`; older companion docs/code label0/1 oppositely.
Serialized map header bytes3/4 contain numeric scroll factors16; bytes5/6 become
the runtime wrap flags at offsets3/4. Confusing those two layouts would make
this indoor map wrap incorrectly.

Original routines in `Decomp/Functions/libjniproxy_c.c`, ELF addresses below
(Ghidra labels add0x100000):

| Routine/table | ELF VA | Used contract |
|---|---|---|
| InitPlayer | 0x3b65ac | default speed byte0x36, cell centers |
| CheckMovePass | 0x3b6a00 | source bit d, destination bit d XOR1, effect overrides |
| MoveCharaActionOfWalk | 0x3b8ca8 |32-pixel deltas, signed division, center snap |
| CalcCharaAnimeSpeed | 0x3ba3dc | normal speed table clamp/read |
| SetCharaAnimeControl | 0x3bae70 | field archive lookup/external sheet binding |
| LoadMapInfo | 0x3bb028 | serialized planes, spawn, image slots, overhead threshold |
| LoadChipAttribute | 0x3bb8d4 |7-byte A/B records and animation fields |
| GetCurrentChipAnime | 0x3be9a4 | constant table0x91; loop/ping-pong |
| DrawChara | 0x3bfebc | pixel centerX, centerY+16, then ANM offsets |
| s_MoveDirToMoves | 0x318900 | eight dx then eight dy values |
| s_AttributeEffectToFlags | 0x318954 |19 effect-index mappings |

Animation type0 is the boot_data.dat section at LE pointer0x38:9-byte rows after
a BE count. Idle base1 and walk base5 select four facing offsets. InitChara's
animation rate from constant0x49 ->0x4a+index is16/16 tick. The shared MtxAnm
record parser now accepts field_anm's single archive table as well as battle's
nested tables, retaining previous battle/effect validation.

## Reproducible verification

```powershell
./build/Release/seraph_walk_tests.exe ../Android/proper_obb
./build/Release/ffseraph_walk.exe ../Android/proper_obb --snapshot build/diagnostics/field-walk.png --scene build/diagnostics/field-walk-scene.png
./build/Release/ffseraph_walk.exe ../Android/proper_obb --route UUUUUU --snapshot build/diagnostics/field-walk-up.png
python -B tools/compare_walk_oracle.py
python -B tools/audit_field_binary.py
```

Create `build/diagnostics` first if absent. `--route` executes each U/D/L/R command
for one step duration. `--tick` adds idle ticks after the route. Snapshot/scene
options suppress window creation; the same scene/presentation functions run.

54 walking checks pass:31 synthetic and23 retail, including directional boundaries,
force-pass/block precedence, malformed assets, signed movement, step completion,
reset, real wall stop(6,3), wall-clock-only pixel changes and raw/PNG equivalence.
All seven CTest targets pass; existing607 reconstruction,2,137 FFOracle BSC and
11 presentation checks remain passing. Static ARM assertions were extended for
direction tables, collision bits, signed division and chip cadence. Another788
camera checks include768 original ARM cases; see FIELD_CAMERA.md for reproduction.
Another3,226 controller checks include3,216 original ARM cases with documented
external service seams. Retail tests verify input draw/interaction counts, final
step signaling without duplicates, blocked turns and multi-key priority.

Reports: field-walk-checks.txt, walk-oracle-pixels.txt, field-walk-assets.txt,
field-binary-audit.json and build-and-tests.txt. Snapshots were visually inspected
for all four facings. This verifies native snapshots and scripted input; live
keyboard/window behavior and monitor flicker have not been captured automatically.

Next: implement NPC visibility/occupancy and active-hit/event services, connect the
scripted camera lifecycle, then connect the map presentation
to the real opening after implementing the pending effect lifecycle. Actual game
menus need original MenuClass behavior; FFSmith's approximate menus are not that port.
