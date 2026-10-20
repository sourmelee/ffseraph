# Native New Game opening preview (0.1.99)

Updated 2026-10-20.

Interactive launches now open the title screen. Choose New Game, Load Game,
Options or Quit with arrows/Enter or the mouse. No story frame runs until New
Game or a verified load is selected. Esc opens the pause menu; F5 opens Save
Game. Three slots support atomic saving, explicit overwrite, cancellable loading
and continued play. Return to Title keeps the live session available through
Resume. Options provide saved soundtrack, volume and mute controls.

[Title and checkpoint scope](TITLE_SCREEN.md) documents the PC save format,
compatibility limits, reconstruction and validation. Original Android saves are
not imported. The game raster still scales only at integer multiples with
nearest-neighbor filtering. Desktop menus use the separate desktop layout.

The story retains player input at7866 Counter /8226 established,
Map1/generation12. Arrow keys now walk with the original six-tick control,
collision, camera and common-event rules. Enter/Space interacts. Counter reverse
walking now executes common262/block34/payload3920 and continues to8034.
Item opens the actual bag and target/cancel flow. Shared opaque framed windows
cover battle menus/messages, dialogue, Help and naming. Item effects/equipment
and Change remain unfinished. See [menu scope](BATTLE_ITEM_MENU.md),
[field query](FIELD_RANDOM_REFERENCE.md) and [validation](../reports/item-ui-0.1.99.md).
All earlier contract pins and expected outputs remain authoritative.

Existing --snapshot runs still launch the opening directly for repeatable story
captures. --screen title|load|options explicitly captures the desktop menus,
without starting a game or reading/writing player preferences or saves.
--up-tick, --down-tick, --left-tick, --right-tick and --back-tick supply held
controls at selected snapshot ticks through the same runtime input path.

## Historical 0.1.93 audio checkpoint

Music now loads on a cancellable background worker. Current playback continues
until replacement PCM is ready; newer requests/stops cancel old work. A 96-MiB
LRU cache counts allocated PCM capacity, with safe voice/in-flight ownership and
low-priority alternate-track prefetch. Voice/gain/status handoff stays on the
caller thread and never ticks gameplay or fade clocks.

F3 opens audio settings: Left/Right chooses Original/Chiptune, +/- changes volume,
M mutes, Enter/F3/Esc returns. Gameplay holds in the panel while music continues
unless already paused/stopped. Soundtrack, volume and mute save atomically in
opening-audio.cfg beside the executable and reload next launch. Snapshot runs
ignore saved preferences and remain silent unless --audio 1 is explicit.

There are 44 Original and 42 Chiptune BGM files. IDs 27/43 fall back to Original;
effects keep normal bank 2. Changed variants restart when ready at the current
gain; reversed pending choices and identical fallback files preserve playback.
The decoder/source/license pins and 512 original ARM fade expectations remain
unchanged. Cold music can start after a short delay; this is full-buffer background
decoding, not Android streaming/mixing parity. Small effects keep their cache.

Release and all **96 CTest targets pass**, zero failures, **142.97 seconds**.
Worker races/cancellation/shutdown, LRU budget including spare allocation,
shared PCM lifetime, exact decoder outputs, saved preferences and real Windows
playback pass. Four actual story corridors (two routes × two soundtracks) agree
with silent gameplay every tick. All 261 retail audio hashes and previous source/
fixture pins match; no original expected output or whole-vector family changes.

The story remains **7852 (Counter) / 8212 (established), Map 1 / generation 12 /
common 267 / block 32 / payload 7882 / opcode 0x3d**, packet
`3d00020b00000004000000040609000000070000000800060022`.
Exact reason: `Field reference target 11 requires an unimplemented service at event 267 block 32 offset 7882`.
GetSceneEffectActive stays unsupported. Party [0,6,-1,7,-1,-1,-1,-1], Sol HP
71/MP 21, result/RNG 0x100/230 or 0x200/144, pending view (0 to 1) and original
black visual fade survive. Settings do not execute story frames or bypass stops.

Gameplay remains 0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96; presentation
remains 0.19.0/c0cc6681b255aace4c8695688b418df374d21897. stb_vorbis remains at
1ee679ca2ef753a528db5ba6801e1067b40481b8. FFOracle/FFSmith are untouched.
Registered native 2635/0/1402, field 1033/0/3172 across 18 transports, 350 separate
effects, presentation 200/0/400 and all 150 whole actions pending remain unchanged.

Recommend resuming the reached scene-effect query. Audio streaming or broader
configuration are alternatives. Broader combat/menus, field input, saves, 3D
presentation and later story remain open. Present choices before further
implementation; one verified local commit per milestone, never push.

Enter/Space advances dialogue. Battle arrows select, Enter/Space confirms,
Backspace cancels. Help Up/Down/wheel scrolls. F3 opens audio settings; its
Left/Right selector changes soundtrack. M mutes, +/- adjusts volume, P pauses,
R restarts, Esc closes the panel or application. The existing black retained
capture reflects the original pending visual fade.

[Audio controls/scope](AUDIO.md), [validation](../reports/audio-options-0.1.93.md),
[input/artifact pins](../reports/audio-options-fixtures.json),
[GitHub Desktop description](../reports/commit-0.1.93.txt).

Historical0.1.76 advances the actual opening from4356/Map300/PC6821 TARGET02
through actual enemy48 ACTION0,1. TARGET2 chooses Sol0 with one original RNG draw;
retail command1 queues pending actor5/action18/sequence2. The script yields at
saved/localPC6827 with38 completed instructions and its original frame intact.
Retain4357/Map300/game4/phase2 before ChrActionExec active dispatch, stage6.
No damage or field return. Actual party/field/resources survive; no new vectors
or full-family promotion. One model is frozen from the same0.13.0 commit.

Release/all66 CTest targets pass (208.94 seconds), zero failures. Existing retail327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases remain green. Native inventory2499/0/1538; field920/0/3085/17 transports. One new target runs6 grouped source-derived contracts, separate from ARM totals. All150 whole actions and full target/scheduler families remain pending. 373 frozen hash references verify (368 implementation/5 historical review; not unique inputs/tests). Allthree transport manifests are unchanged. Opening executable SHA-256: 7e87c61fc264b8668c6a13c9791ebb4f9e8c589b0a9436c0be8ecf63fa28564b.

[Current scope](BATTLE_ACTION_REQUEST.md), [validation](../reports/battle-request-0.1.76.md).
Next is ordinary action execution using the existing contract. HUD rendering is
an alternative for the user to choose. No new Opus semantic blocker.
Earlier checkpoints below remain historical.

Historical0.1.75 advances the actual opening from4353 before CalcBattleFieldParam
through first enemy turn: charge4353, queue4354, mode4/script48 start4355,
execution4356. Retain4356/Map300/game4/phase2/owner5/selected5/PC6821/op0a,
packet0a02 before BSC_SetTarget(2). SavedPC6795/top0/sequence1 remain intact.
Sol32/1440; enemy1584/1568/charge16/11; turns0/1/debt0/scheduler tick3.
Main frames71/gates72/groups71, clocks6/executions72/RNG0. Actual field/party/
resource owners survive; no combat or field return. No new fixture intake or
family promotion; source-derived tests remain separate from ARM totals.

Release/all65 CTest targets pass (210.21 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory remains2499/0/1538; field920/0/3085/17 transports. Two new native targets each execute6 grouped source-derived contracts, separate from ARM totals. All150 whole actions and all8 endaction/16 scadule/24 sched/16 schedauto records remain pending. 358 frozen hash references verify (353 implementation/5 historical review; not unique inputs or tests); allthree transport manifests remain unchanged. Opening executable SHA-256: e756880c12e62783e325209fe0785750360b90e0480643ba94c7ea7767c23546.

[Current scope](BATTLE_TURN.md), [validation](../reports/battle-turn-0.1.75.md).
Next is ordinary native target/action-request implementation; status-panel drawing
is an alternative for the user to choose. No new Opus semantic blocker.
Earlier checkpoints below remain historical.

Historical0.1.74 executes the real enemy48 initialization hook and formation1000
monitor, retaining4353/Map300/game4/phase2 before CalcBattleFieldParam.
Actual actors5/0 gain no-death1; two frame pops preserve original saved PCs.
Sol's turn0 and both actors' HP percentages100 select the original monitor path.
Gauges, persistent/field/resource owners and RNG0 survive; no combat/field return.
Eight existing startscript records now pass unchanged alongside actwait8.
All8 endaction/16 scadule/24 sched/16 schedauto and150 actions remain pending.
No new family, fixture expectation or dirty sibling intake. Source/native groups
are separate from ARM totals; source9/13checks, Main5/script5/driver6 groups.
Frozen gameplay stays FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.

Release/all63 CTest targets pass (218.93 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory2499/0/1538; field920/0/3085/17 transports. All150 whole actions and all8 endaction/16 scadule/24 sched/16 schedauto records remain pending. 345 frozen hash references verify (340 implementation/5 prior review; not unique inputs or tests); allthree transport manifests are unchanged. Opening executable SHA-256: 35d7a88d62caf19963b907b24e96fb7b8e6b5e88e442c388e392eb53673448ad.

[Current scope](BATTLE_SCRIPT_RUNTIME.md),
[validation](../reports/battle-script-runtime-0.1.74.md).
Next is ordinary CalcBattleFieldParam/pre-turn implementation, with status-panel
drawing as an alternative for the user to choose. No new Opus blocker.
Earlier checkpoints below remain historical.

Historical 0.1.71 advances the same real formation150 through the original ten-frame
BattleScene fade-in, frames4275..4284. Retain **frame4285 / Map300 / generation9 /
game4 immediately before BattleMain**, source62697, after the caller adopts2.
Current/requested2/2, scene counter11 and reset fade timer0. Startup wait5/flags6,
Sol0/1440 and enemy1568/1568 gauges, embedded phases/counters1,1 and RNG0 survive.
PaletteSync runs after completed MainFunc frames; original enemy grouping is
prepared once per completed fade frame. Repainting does not mutate gameplay.
The art preview shows actor tint, background zoom/alpha and white screen fade;
original battle windows/menu drawing remain an explicit presentation seam.
No new vector family or changed expectation; battle2443/0/1594 and field920/0/3085,
all150 whole actions pending. Frozen gameplay stays FFOracle0.13.0/35d1207.
Next ordinary implementation is BattleMain's input/menu and startup-wait execution,
then formation monitoring; no new Opus semantic blocker. Audio/combat/return pending.
[Current scope](BATTLE_FADE.md), [validation](../reports/battle-fade-0.1.71.md).
Earlier boundaries below remain historical.

Historical0.1.70 completes InitBtl on the real formation150 request at4274.
Retain **frame4275 / Map300 / generation9 / game4 before the next BattleScene
caller adopts state1 and starts fade-in**; current/requested0/1. Caller entry is source62647;
the next state1 mutation begins62667.
ReserveBGM31,false, exact tail stores, balanced allocation tags and standalone
then object managers execute in order. Actual object order31,30; embedded phases
and execution counters1,1; template phase0; stationary positions/facing and all
persistent/field/resource owners survive, no RNG. Object byte18 is release
ownership, not visibility: autoRelease=false/active=true/model draw=true.
This corrects earlier hidden-object/reveal wording. State0 scene drawing is
white; labelled setup inspection remains separate. Five grouped source/native
contracts do not promote vectors or claim whole-InitBtl ARM verification.
Battle2,443/0/1,594; field920/0/3,085; all150 actions pending. Frozen35d1207,
no new family/expectation. Next ordinary task is ten-frame scene fade-in then
BattleMain/formation monitoring; no new Opus blocker. Audio/combat/return pending.
[Historical scope](BATTLE_STARTUP.md), [validation](../reports/battle-startup-0.1.70.md).
Earlier boundaries and hidden-object interpretation below are historical.

Historical0.1.69 executes original enemy rows and initial turn timing on the same
real encounter, after appearance. Sol SPD12/base12/gauge0 of1440; enemy48
SPD11/front row/gauge1568 of1568. Start26 is a sneak attack, no RNG.
Retain4274/Map300/game4 before ReserveBGM, source62864. All actor/resource/
field owners, hidden objects, phase0 and wait5/flags6 survive. Rendering/retry
remain stationary.38 existing isolated ARM timing records pass unchanged;
four grouped row/expiry/resume contracts are separate. Battle2,443/0/1,594,
field920/0/3,085; all150 whole actions pending. BGM/tail/Exec/reveal/combat/
field return follow; no new Opus question. Frozen gameplay remains35d1207.
[Current scope](BATTLE_TIMING.md), [validation](../reports/battle-timing-0.1.69.md).
Earlier boundaries below are historical.

Historical0.1.68 executes original character placement and startup wait on the same
real encounter. Sol home/current400,80/facing1 and enemy48 at156,140/facing0,
stack depths-1, wait5/flags6, no RNG. Both scene objects remain hidden until later
reveal. Retain4274/Map300 before CheckEnemyPosition.
[Current scope](BATTLE_APPEARANCE.md), [validation](../reports/battle-appearance-0.1.68.md).
Earlier boundaries below are historical.

Historical0.1.67 installs the native battle background and verifies the actual
formation's absent initialization hook. Retain4274/Map300 before character
appearance; the footer explains that next step. The read-only stationary art
view now reads the native background. B switches to the captured field, R restarts,
Esc closes. No appearance/combat is executed by painting.
[Scope](BATTLE_BACKGROUND.md), [validation](../reports/battle-background-0.1.67.md).

Historical0.1.66 completes initiative and ambush debt on the same real encounter,
then retains4274/Map300 before native background load. The stationary battle art
view remains available and its footer now says initiative is ready; appearance
and combat are pending. B switches to the retained field, R restarts, Esc closes.
[Scope](BATTLE_INITIATIVE.md), [validation](../reports/battle-initiative-0.1.66.md).

Historical0.1.65 shows a labelled stationary battle art preview at the retained
first-battle boundary. It uses the actual requested background and the loaded
Sol/enemy48 controllers. Press B to switch back to the captured opening scene.
The live stop remains4274/Map300 before InitBtlStatus; neither appearance nor
combat is executed by drawing. R restarts, Esc closes. Audio and combat remain
pending. [Scope](BATTLE_RENDER.md), [validation](../reports/battle-render-0.1.65.md).

Historical0.1.64 completes the real encounter's enemy48 actor/image/animation/
position/equipment setup after Sol. The visible stop explains that initiative
is next, retaining4274/Map300 before InitBtlStatus. Both battle objects remain
invisible until original appearance; the captured field stage remains visible.
Audio, playable battle and field return remain pending. Retry/drawing do not tick.
[Scope](BATTLE_ENEMY_SETUP.md), [validation](../reports/battle-enemy-0.1.64.md).

Historical0.1.63 completes Sol's battle actor with its real image/animation,
neutral palette and equipment setup through the actual opening. The visible
stop explains that enemy setup is next; it retains4274/Map300 before
SetBtlEnemyParam. Battle appearance, audio, playable combat and field return
remain pending. Retry/drawing do not tick or rerun setup. The same captured
actual field stage remains visible. [Scope](BATTLE_PLAYER_MODELS.md),
[validation](../reports/battle-player-0.1.63.md).

Historical0.1.62 prepares Sol's battle object, refreshed stats and enabled original
commands inside the actual InitBtl corridor, then retains scheduled4274/Map300
before SetBtlPlayerModel. The visible stop explains that battle sprites are next;
the actual field stage remains captured. Retry/drawing do not tick or rerun
setup. Audio/playable battle and field return remain pending.
[Scope](BATTLE_INIT.md), [validation](../reports/battle-init-0.1.62.md).

Historical 0.1.61 finishes the real battle scene setup, including effect allocators,
shared texture release, actual battle script buffer and native menu owners.
It stops before InitBtl creates the party/enemy actors: scheduled4274/Map300.
The preview captures the actual field stage before texture release and explains
that party/enemy setup is next. Retry/drawing do not tick or reinitialize work.
Audio and playable battle remain pending. [Scene scope](BATTLE_SCENE.md),
[validation](../reports/battle-scene-0.1.61.md).

Historical 0.1.60: the same live opening executes BattleSceneInit's numeric
actor/queue prefix, installs return mode 3 and actor slot identities, then
retains before InitEffectWork(0x23). The preview still shows the first-battle
stop on Map 300 and explains that battle scene setup is next. Scheduled frame
4274 and the user's earlier interactive frame 3277 reach the same field request;
confirmation timing varies. It does not yet play a battle. The original member,
formation, field scene and resource owners remain retained. [Actor scope](BATTLE_ACTORS.md),
[current validation](../reports/battle-actors-0.1.60.md).

Historical 0.1.59: New Game initializes its21 real persistent combat members and
preserves them through the opening/name entry. Sol starts level3/HP71/MP21 with
his actual equipment and Counter ability. The user's0.1.58 interactive3277/Map300
stop confirms the first-battle boundary; scheduled regression4274 reaches the
same request. Native battle actor setup remains pending, so the visible stop
is unchanged. [Member scope](BATTLE_MEMBERS.md),
[current validation](../reports/battle-members-0.1.59.md).

Historical0.1.58: the cemetery tombstone now sorts behind the nearer knight using
the original FFL edition0 actor-depth rule. Whole-caption mode0 and scrolling
mode1 now draw alongside the existing mode2 reveal. This repairs the naming
caption which actually stopped the user's0.1.57 window at3426/Map300; its last
visible3425 "running" footer was stale after the paint exception. Future drawing
errors finish that paint with a visible diagnostic. Run the same updated launcher.
The scheduled real opening still reaches4274/Map300 before BattleSceneInit/InitBtl;
interactive timings differ. Audio/playable battle/field return remain pending.
[Current validation and screenshots](../reports/story-presentation-0.1.58.md).

Historical0.1.57: double-click [Opening Preview.cmd](../Opening%20Preview.cmd).
The real opening now draws its loaded maps, chips, far backgrounds, actors/shadows
and title effects behind narration/dialogue. The fixed blue preview fill is gone;
original narration palette state can still produce blue. The logo appears over
white, and later scenes show their actual maps. Enter/Space continues, Enter
accepts the name, P pauses, N steps, R restarts and Esc closes.

The scheduled-input trace still stops at4274/Map300 before native
BattleSceneInit/InitBtl. The footer explains that pending work; closing the window
preserves its diagnostic in `build/Release/opening-preview-last-stop.txt`.
Interactive confirmations change tick numbers. Tick3869 alone cannot identify
the user's closed-session stop, so no exact diagnosis of that session is claimed.
Audio, playable battles and field return remain pending. Windows text, flat 2D
rasterization and other documented presentation seams do not claim Android pixel
parity. [Drawing scope](FIELD_STORY_RENDER.md),
[current validation/screenshots](../reports/story-render-0.1.57.md).

Historical0.1.56: double-click [Opening Preview.cmd](../Opening%20Preview.cmd) for the
updated Release build. Its executable/asset paths work from any launch folder.
Enter/Space continues narration/dialogue; Enter accepts the name. P pauses,
N steps, R restarts, Esc closes. The real New Game opening executes its titles,
map transitions, dialogue and name entry, then pauses at the first battle
handover on Map300 before native BattleSceneInit/InitBtl. The reproducible
scheduled-input trace retains frame4274; interactive frame numbers depend on
when the player confirms. The status clearly identifies the first battle stop.

Map tiles/actors and audio are not presented in this window. Text/titles run over
the blue inspection backdrop. It does not provide a full title menu, playable
battle or field return. The retained underlying map/party/encounter is real.
The launcher was tested from the workspace parent through first narration and
the battle boundary, with both native screenshots visually checked.
[Current validation](../reports/battle-tables-0.1.56.md).

Historical0.1.46: the real Map1 event pass executes map flags, actor19 offsetX16,
camera selection, teleport66,80 and14 upward commands. Retain2255/common280/
block6/payload18693/opcode0x3d before item418 stock lookup; the2255 tail has not
run. [Camera offsets](FIELD_CAMERA_OFFSETS.md) and
[validation](../reports/camera-offset-0.1.46.md) give exact evidence and hashes.

Historical0.1.45: native speed commands0x25..0x29 and elevated walking let the
actual opening enter Map200 at1616 and Map1 at2254 through pending requests.
Retain2255/Map1/event0/block3/payload44295/opcode0x64, packet6401401000.
[Speed/elevation evidence](FIELD_ACTOR_ELEVATED.md) covers320 ARM cases;
[validation](../reports/actor-elevated-0.1.45.md) covers all28 CTest targets.
The0.1.44 phrase "frequency increment" for command0x25 below was a label error:
original ARM writes the speed word. Historical trace outcomes remain unchanged.

Historical0.1.44: the actual opening enters Map101 at832, Map100 at1082 and
Map101 again at1396 through real pending requests. The window now shows the
native retail message box for story message50 at1349. Confirmation1360 resumes
its original wait; retain1407/Map101/event7/block9/payload3108 before actor6's
queue. [Message protocol](FIELD_MESSAGE.md) passes all300 frozen vectors.
Windows box/font/backdrop remain inspection presentation; audio playback and
map rendering are separate seams. The0.1.33 path below is historical.

The following0.1.33 checkpoint is historical.

`ffseraph_narration` runs the original opening field events with a Windows text
provider. It shows the original English narration, progressively changes each
line from blue to white, waits for input and executes the exit transition.
The following original event call creates image effect0x25 at frame659, event3/block3,
offset922. Native ownership/evaluation draws the three original logo layers and
releases wait15 on660. With explicit confirmation at533, event1 enters a key wait
at697. A second confirmation at700 reaches original logo removal737 and the
Prologue title748. Its creation wait releases749 into another key wait; third
confirmation800 schedules music/visual fades and executes the map101 request
at831/common0x104/block35/payload2362/opcode0x41. The old frame finishes title
cleanup; frame832 stops before map initialization. Map101 has not been entered.
See [map-request ownership](FIELD_MAP_CHANGE.md). Audio remains silent;
[sound scheduling](FIELD_BGM.md) preserves logical state only. See
[EFFECT_PLAYBACK.md](EFFECT_PLAYBACK.md) and [FIELD_KEY_WAIT.md](FIELD_KEY_WAIT.md).

This is an opening inspection presentation. The blue backdrop comes from
the narration packet's secondary color. Map tiles, field camera/actors and full
fade/palette composition are not drawn. Segoe UI16px and a33ms preview timer are explicit Windows
choices; Android glyph metrics/pixels and original wall-clock timing are not
claimed. The original uses Android Paint through JNI rather than a supplied
bitmap font. Native sentence timing is measured in engine ticks independently.

The Windows presentation now uses an offscreen frame buffer and avoids redundant
timer repaints while paused/stopped. See [flicker repair](PREVIEW_FLICKER.md).

## Run

From FFSeraph in PowerShell:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/ffseraph_narration.exe ../Android/proper_obb
```

Enter or Space sends a fresh sentence confirmation edge and supplies held keyboard
state to the later logo wait. Early input during reveal does not dismiss it.
Arrows also satisfy the logo's original input mask. P pauses, N advances one tick,
R restarts and Esc closes. Losing focus clears held keys.
Assets stay in their existing directory. Python and Android are not used by the
window. The headless --trace-field-start caller still has no text/font provider
and therefore stops at narration53; this is intentional and separately tested.

For repeatable native rendering checks (no visible window):

```powershell
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot reports/narration-ready.png --tick 533
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot reports/narration-reveal.png --tick 293
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot reports/narration-after-input.png --tick 1000 --confirm-tick 533
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/diagnostics/opening-after-logo.png --tick 1000 --confirm-tick 533 --key-tick 700
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/diagnostics/prologue-boundary.png --tick 1000 --confirm-tick 533 --key-tick 700 --key-tick 800
```

`--confirm-tick` and `--key-tick` are explicit test inputs for snapshots. Interactive
execution never auto-confirms. With only the first input the logo stays live;
the second input lets the script remove it and display the Prologue title. Repeat
`--key-tick` for a third input to reach the map initialization boundary at832.
Reveal, ready, held-logo and post-removal snapshots were visually checked. The
Prologue image retains the inspection backdrop; no next map is reconstructed.

## Recovered behavior

Story records contain a signed BE16 count, then six language pairs per record:
text and speaker, each signed BE16 byte length, UTF-8 bytes and NUL. ARM confirms
two strings and six languages in the reader call; the decompiler dropped the
last argument. The original msg0.msd count is1069. Parsing consumes248704 of
248889 bytes; the185 trailing bytes are outside the counted table and are not
invented as extra messages. The reader validates bounds and terminators.

The English layout port retains explicit newlines, leading-space removal,
word/hyphen boundaries, trailing spaces on wrapped lines and the1024-byte line
buffer limit. An oversized word that would stall the original loop stops safely.
Markup substitutions and non-ASCII layout are explicit unsupported cases.
Widths come from an injected font service; tests label fixed-width fixtures.
Windows measurement/drawing advance per glyph without introducing kerning.

ScriptSentence allocates the first of16 free slots and parses the complete25-byte
packet. When full, it returns before text layout and the opcode continues without
a wait. For opening message53 the packet supplies enter480, hold0, mode2,
center alignment, spacing5, clip(0,110,640,384), wait=true, white foreground and
blue secondary color. Six original explicit lines yield exit480/6=80 ticks.

MoveSentence advances at the frame tail before MoveFade and PaletteSync. It
increments on the creation frame, schedules state transitions for the following
frame, and releases allocations when entering state0. The all-empty cleanup
occurs on a further tick and emits shared trigger10. Wait9 is global rather
than per sentence slot and ignores trigger parameters. A full32-entry trigger
queue can drop completion with no retry, as in the original.

The zero hold duration means key/touch input, not immediate completion. Enter
and exit durations use equality checks; negative values and integer division
quirks are retained. Mode2 colors use original per-line integer arithmetic:
non-divisible durations can finish a reveal slightly short of the final color
before the hold state uses the full foreground. Line stride is20+spacing and
alignment/clip anchors come from the packet. Logical timing covers other modes,
but their scroll/global-color drawing is still explicitly unsupported.

With the real opening assets and the native Windows provider:

| Point | Zero-based event frame / preview status |
| --- | --- |
| Sentence starts | 52; first reveal tick consumed at its frame tail |
| Reveal reaches480 | 531 tail; next state becomes hold |
| Hold entered | 532 tail; preview counter533, waiting for input |
| Explicit test confirm | 533 tail; next state becomes exit |
| Shared completion | 615 tail; root resumes on the next pass |
| Logo allocation / wait15 release | 659 /660 |
| Keyboard wait entered | 697, event1/block10/offset417, opcode0x67 |
| Explicit second confirm | 700; global variable3 becomes16 |
| Original logo removal | 737, opcode0x26 |
| Prologue title / creation wait release | 748 /749 |
| Third input / music and visual fade scheduling | 800, event1/block16, opcode0x34 |
| Next pending map transition | 831, common0x104/block35/offset2362, opcode0x41; operands101,0,1,1,0 |

The preview deliberately selects language1. Bank5/index4 reads GameClass+0xc,
the language value: Korean5 maps to English1 for event asset selection. Its
older native name mainMode was incorrect and has been replaced by language.
Unknown language remains unknown outside explicitly configured callers.

## Primary evidence

All C source references are to `../Decomp/Functions/libjniproxy_c.c`.

| Routine | Line | Contract |
| --- | ---: | --- |
| CalcWordEnd / MtxFont::DrawStringR | 41799 / 42531 | English token boundaries and line wrapping |
| MtxFont::Create / App::initFont | 41975 / 95422 | system-font service; native glyph atlas initialization |
| GetMessageData | 108470 | original story text index and substitution path |
| ScriptSentence | 115335 | sixteen slots, packet, per-line duration and flags |
| MoveSentence / DrawSentence | 115513 / 115769 | transitions, input, cleanup, line/color drawing |
| MoveWait / MoveMainProcess | 111818 / 100723 | wait9 trigger10 and frame-tail ordering |
| GetVariable / SetLanguageType | 120291 / 128059 | language source and normalization |
| LoadMessageData_UTF8 / ReadStoryMessageData | 133199 / 135487 | localized text/name records |
| StrParseMessageOneLine | 141706 | substitution boundary, plain text retained |

`MainActivity.smali` drawFont/getFontHeight uses Android Paint metrics, glyph
rasterization and measureText. ARM audit pins ReadStoryMessageData w4=2/w5=6
and App font initialization's integer size16; the latter was mis-decompiled as
a Boolean. This does not establish identical PC and Android glyphs.
