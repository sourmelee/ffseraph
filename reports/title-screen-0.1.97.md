# FFSeraph 0.1.97: title screen and local PC saves

Validated2026-10-20. Started clean at
`34c15e571fbeb9dacaca326b13706e5e8d14ec32` (0.1.96).
The user requested New Game, Load Game and Options. The ending commit is the
commit containing this report; resolve it with `git log -1 --format=%H -- reports/title-screen-0.1.97.md`.

## Result

Interactive play now opens a keyboard/mouse title screen with New Game, Load
Game, Options and Quit. No story runtime starts or ticks while the initial title
is idle. New Game constructs the actual scenario0 runtime. Esc opens a pause
menu; F5 opens three local save slots. Resume, Save, Load, Options, Title Screen
and Quit are available. Returning to title retains the current session under
Resume. Existing saved slots survive New Game. Occupied slots require explicit
overwrite, initially selecting Keep. Title/in-game options use the existing
saved soundtrack/volume/mute preferences. The R restart shortcut is removed
from the opening, including its former character-name collision.

PC checkpoints record seed, run-length encoded tick inputs, name edits/default
restoration, Help wheel scrolling, version/data/layout fingerprints, timestamp,
final frame/map/generation, gameplay fingerprint and exact retained boundary.
The loader reconstructs a separate real runtime through the same contracts,
with progress and cancellation. Only a fully verified candidate replaces the
live session. Failed/cancelled loads preserve it. Writes use checked temporary
files and atomic replacement. Pending field services and display errors cannot
be saved as playable checkpoints. No core story contract was changed.

Version0.1.97 saves require the same runtime, assets and glyph widths. Original
Android save import and cross-version migration remain future work. Music
restarts the current track when loaded; old effects are suppressed. Audio
sample position and in-progress audio fade are not restored. These desktop
choices do not claim original save/title/menu/audio-platform conformance.
See [complete scope](../docs/TITLE_SCREEN.md).

## Verification

- Release build passes. All 100 CTest targets pass, zero failures,168.86 seconds.
- New `title_checkpoint_contracts` passes114.34s within the suite. Five disk round
  trips per actual route cover dialogue, naming, battle, Map1 input-ready and
  exact walking stops. Loaded candidates continue through the remaining story.
  Counter preserves custom SERAPH; established preserves default restoration.
  Help scrolling, battle words, members, actor/bank/party/inventory/wallet state,
  RNG counts and retained retry behavior are checked.
- New `title_frontend_windows` drives the actual hidden Win32 window procedure.
  Keyboard/mouse checks cover title idle, New Game, persisted options, all three
  independent slots, explicit overwrite/cancel, pause/title/Resume, successful
  disk load, cancelled candidate, corrupt save and failed state verification.
  No player preferences or saves are touched. Full-suite pass4.56s; final rebuilt
  frontend rerun passes4.08s including display-error save rejection and final text.
- Existing98 targets, both routes with both soundtracks, original fixture
  inventories and35 Windows pixel/DPI/buffering checks remain green.
- Final menu captures at960x736 and1280x1000 visually inspected, alongside load,
  options, save and real Map1 output. Counter Map1 native raster equals0.1.96
  across737,280 RGB channels, zero differences. Completed native game raster
  still uses integer-only nearest-neighbor scaling; desktop menus have their
  own layout. Existing scripted snapshots keep direct opening startup.
- 529 prior immutable input/frozen-source references pass, including261 retail
  audio files and55 frozen committed gameplay sources. Reference counts include
  overlap. Before the first build,490 earlier input/current-artifact checks also
  passed. No previous expected-output file was edited.

Final build, full-suite and frontend logs, captures, stop report, valid test
checkpoint and executables are SHA-256 pinned in
[title-screen-fixtures.json](title-screen-fixtures.json). Runtime FNV checksums
are compatibility/corruption checks, separate from those SHA-256 evidence pins.

## Story and authority retained

Counter still reaches7866; established reaches8226, Map1/generation12, mode0x20000,
zero event roots. Ordinary Right still retains exactly
`Live player input movement is not integrated`; no unsupported script packet is
invented or acknowledged. Loaded boundaries remain frozen on retry. Last load
[1,0,66,84,1,0], player125/layer0/cell66,84/direction1, baseline party
[0,6,-1,7,-1,-1,-1,-1], SolHP71/MP21, result/RNG0x100/230 or0x200/144 survive.
The optional custom-name route changes only the explicitly edited name.

Gameplay FFOracle0.13.0 remains
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`; presentation0.19.0 remains
`c0cc6681b255aace4c8695688b418df374d21897`. The newer committed review recorded
in0.1.89 is not an adopted runtime update. This desktop milestone adopts no new
upstream bytes. FFOracle/FFSmith are untouched. Native2635/0/1402,
field1033/0/3172 across18 transports,350 separate effects,presentation200/0/400
and all150 whole actions pending remain unchanged.

Recommend player walking next, followed by world-map HUD/minimap or save
compatibility/migration, subject to the user's choice. One local commit, never push.

[GitHub Desktop description](commit-0.1.97.txt).
