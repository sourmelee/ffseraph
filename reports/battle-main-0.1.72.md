# FFSeraph 0.1.72: BattleMain startup controls and wait

2026-10-07. Starting HEAD **aa389d18571fbc5ee1b4c576b034e5051b9acd14**, clean.
Ending HEAD is the local checkpoint containing this report; reproduce its exact
hash with `git log -1 --format=%H -- reports/battle-main-0.1.72.md`. The final chat
records both hashes. FFOracle and FFSmith remain outside the implementation
scope. No push or sibling modification is part of this milestone.

Release/all59 CTest targets pass (232.33 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory2483/0/1554; field920/0/3085/17 transports. All150 whole actions remain pending.314 frozen hash references verify (309 implementation/5 prior review; not unique inputs or tests), and allthree transport manifests are unchanged. Mid-startup and both960x736 final battle/field previews were inspected; diff checks pass. Opening executable SHA-256: 0e4233f9a5c9b02bc6ad75ec8bc3911aa069758ea7c4f096a142c4dd2ac76f3f.

## Live starting and ending boundaries

Start **frame 4285 / Map 300 / generation 9 / game 4**, immediately before BattleMain
after the original caller adopted scene state 2. InitBtl returned at 4274 and the
ten state 1 fade frames 4275..4284 already completed. No new scene or encounter is
constructed. Five actual Main frames 4285..4289 execute, including their complete
reached ownership/screen/palette tails. Frame 4290 executes its caller and sixth
gate, clears the expired wait and stops **immediately before
BattleScadule/source line 63022**. Phase 0's initiative message is still unexecuted.

The field event PC remains **4238 / common 257 / block 11 / payload 406 /
opcode 0x50**, packet `5001000001000101000201000301000401000501000600`, operands
**[150,0,0,2,31,18,2]**. Saved player 1,2/layer 0/direction 0, control member 0,
formation 150, enemy 48 and caller variable 60=5 retain their actual story
provenance. The same real Map 101/100/200/1/300 corridor is used. Scheduled
confirmations are listed under reproduction; interactive ticks may differ.

| Reached Main frame | Timer / flags after gate | Completed frames / gates | BC+0 / scene counter | Embedded clocks / executions |
| --- | --- | --- | --- | --- |
| 4285 | 4 / 2 | 1 / 1 | 1 / 11 | 2,2 / 2,2 |
| 4286 | 3 / 2 | 2 / 2 | 2 / 12 | 3,3 / 3,3 |
| 4287 | 2 / 2 | 3 / 3 | 3 / 13 | 4,4 / 4,4 |
| 4288 | 1 /2 | 4 / 4 | 4 / 14 | 5,5 / 5,5 |
| 4289 | 0 / 2 | 5 / 5 | 5 / 15 | 6,6 / 6,6 |
| 4290, retained before scheduler | 0 / 0 | 5 / 6 | 5 / 16 | 6,6 / 6,6 |

IsBtlWait suspends the frame that decrements 1 to 0. The next gate clears the timer
bit. Its stationary-object bit cleared on 4285 through the real used-list query.
The retained 4290 frame has no tail, PaletteSync, draw-side group preparation or
runtime-frame increment. Retries stop before any caller/gate replay.

## Native scope and original order

Controls clear blend overlay 0xd4..0xe3/touch 0x6e78..0x6e7a, reset MenuWidget results and
consumed input, update the neutral original list scroll/velocity path and derive
Auto from the real AUTO button. The Auto Mode button's active/visible state
follows that selection. Auto's GameClass word 0x1c store stays distinct from caller
ReserveSoft 0xa4/0xa8. Actual Auto is off. Touch/key dispatch remains explicit and
the configured drag fields never become an invented automatic panel movement.
Original JobsMenuButton::Update is empty; this is source evidence, not an
acknowledged unsupported phase.

CheckEscape returns zero at phase 0 before reading controls. Phase 2 Escape remains
an integration boundary. IsBtlWait then polls the original wait conditions.
Movement queries use allocated native object owners and active byte 0x19/moving byte 0x178,
preserving separate release byte 0x18/update byte 0x1a/model-visible semantics. Unconnected or
unported nonempty owners retain boundaries instead of returning synthetic idle.

Every completed held frame runs these source-defined stages:

1. StatusDispExec's present-object neutral reset and preserved display bits;
   separate party barrier branch, with player floating oscillation retained.
2. Direct effects BC+0x28 and BC+0x30 checks: both null on this path; nonnull unported owners
   stop before execution.
3. Standalone animation traversal: actual list empty.
4. Object traversal 31,30: cache prior placement/offset/facing/base color, then
   advance each embedded clock and its execution counter once; templates stay
   separate. Movement or invalid bindings are preflighted before partial ticks.
5. Two original local effect-event initializations, then effect manager: actual
   list empty, with no blend/sound output.
6. Particle manager: actual list empty.
7. Actor shake 0x100, then object offsets using 0x104/0x108 and actor byte 0x83d, preserving
   cache-before-new-offset order.
8. BtlBgExec: background shake 0xe4 then layer A 0x50; layers C 0x7c and B 0xa8 follow.
9. PaletteExec: reached event-mode words zero; its event mechanism remains
   distinct from outer PaletteSync's change flags.
10. BC+0 wrapping increment, completion, outer PaletteSync, and one native
    CalcEnemyGroup preparation. Painting never repeats this mutation.

Pending wait-pose restoration, active top/bottom messages, live command menus,
nonempty unported direct/standalone/effect/particle execution and active palette
events each keep their own boundary. No field tail, ATB/status scheduler pass,
DamageActionExec, BattleScriptExec or battle action is run. The group preparation
cadence is the established explicit desktop frame policy, independent of repaint;
arbitrary Android skipped-draw parity is not claimed.

The native screen routines implement the existing 40 isolated ARM
shake/screen/background records, preserving expected outputs. They also retain
32-bit counter wrapping, flash/repeat quirks and actor-shake-before-background-
shake RNG order. Both live shakes/layers are inactive: the five completed frames
consume 0 RNG. Source-derived groups are separate from these ARM records.
Full HUD/menu/status drawing and Android GL/raster parity remain unverified;
the opening executable presents labelled native battle art inspection.

## Actual state and ownership to validate

| State / owner | Exact retained value |
| --- | --- |
| Scene/game | current/requested 2/2; game 4; phase 0; scene counter 16; fade work 0x6df0..0x6dfb zero |
| Completed work | Main 5; gates 6; Main group preparations 5; prior fade frames/groups 10/10; BC+0 = 5 |
| Sol | same member 0/actor 0/object 31; level 3 HP 71 MP 21 SPD 12; image 13/palette 0/animation 0/texture 14 |
| Enemy | enemy 48/actor 5/object 30; level 2 HP 43 MP 5 SPD 11; image 532 to fldchr20_0/animation 2/texture 19 |
| Placement | Sol 400,80,0/flip 1; enemy 156,140,0/flip 0; same home/current/cached positions; no movement |
| Managers | used objects 31,30/30 free; clocks/executions 6,6; templates 0; no standalone/effect/particle allocations |
| Timing | Sol 0/1440; enemy 1568/1568/front row; base 12; wait 0/flags 0; escape 59/debt 1; RNG 0 |
| Groups/item | enemy group 48/1 and four -1/0 pairs; cached hand-item handle 21 preserved |
| Background/scripts | installed texture 12/btlbg0_0/650x398; formation 1000 record 108010/main 108018/opcode 0x09 deferred; no script frames |
| Persistent state | same 21 New Game members; 640 item/512 magic/645 monster definitions; wallets 300/0; item 418 stock 0 |
| Field scene | same Map 300 root/33 events, generation 9, actors/banks and captured field stage; retained live request source |
| Sound | original BGM 31,false reservation preserved; playback/restart unknown; no audio claim |

Lifecycle and rendering regressions compare retained byte images, member/model/
resource addresses, field actors/events, allocator order and RNG. Five Main
frames may advance embedded models; read-only painting and retry may not. The
field scene remains owned until the later original return lifecycle; no event
script is intended to survive battle-return reload.

## Frozen authority and inventory

Gameplay authority is **FFOracle 0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**. The already frozen battle-core handoff,
canonical resolution/scripts documents and timing/initiative models remain the
authority. The active screen specification was exported from that committed
checkpoint into `build/battle-main-0.13.0`, not copied from a moving sibling tree.
It is **5508 bytes**, SHA-256
**a07ee3e87546f336db5d9bee3ee93840851fc6f1a8aef08e45c34c00e274213d**.

[Source/model manifest](battle-main-source-manifest.json) adds 28 original source
function slices and six checked source-order assertions. The full original
decompile remains
**9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12**.
Actual `bsc.dat` remains
**2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1**.
Existing fixture/transport/resource hashes are preserved in
[complete pins](battle-main-fixtures.json). No expected output is changed, and
no new vector family, whole-action, AI, Fusion or win intake is performed.

Measured native inventories: battle **2483 passing / 0 failures / 1554 pending**
(40 formerly pending screen records implemented); field **920 / 0 / 3085 over 17
lossless transports**. All 150 whole-action records remain pending. These values come from the unchanged transport records executed by the native inventory runner.

Measured audit: **314 verified manifest references**, consisting of 309
implementation and 5 historical review references. That count includes reused
function slices and is not a unique asset, vector or gameplay test count.
Whole BattleMain/whole InitBtl ARM equivalence is not claimed.

| Frozen fixture | SHA-256 |
| --- | --- |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |

## Validation results

The final Release run includes the keyboard-input guard found by source review.
An initial all59 run also passed; after that guard changed live source, the final
build and complete suite were repeated. Evidence is captured from the final
CTest output rather than re-running passing contracts to collect logs.

| Check | Measured result |
| --- | --- |
| Release build /all CTest |59/59 pass,0 failures,232.33 seconds |
| Retail regressions |327 core /302 field /62 walking /792 collision /553 actor,0 failures |
| Real map/encounter lifecycle |68 cases,0 failures; five actual Main tails and sixth retained scheduler call |
| Controls/wait tests |5 source-derived groups,0 failures |
| Main tail tests |5 source-derived groups,0 failures; late unsupported resume preserves completed work |
| Screen tests |3 source-derived groups plus40 unchanged complete ARM records,0 failures |
| Native inventories |battle2483/0/1554; field920/0/3085/17 transports; all150 whole actions pending |
| Frozen input audit |314 references:309 implementation /5 prior review; not unique inputs/tests |
| Field rendering |4292 read-only live calls; exact4290 stop retained |
| Captions/depth |755 slot draws /193 mode0;1122 knight pixel comparisons preserved |
| Preview inspection |mid-startup4287; final battle and retained Map300 field at4290,960x736, inspected |
| Executable SHA-256 |0e4233f9a5c9b02bc6ad75ec8bc3911aa069758ea7c4f096a142c4dd2ac76f3f |
| git diff --check /staged diff |pass |
| Siblings |FFOracle b962eb16829c730d346c5604513eac674957430d /FFSmith75412626fc4f715e4b668ff6e5d566b621e70df4, both clean and unchanged |

Final preview SHA-256s:

- preview: `72833e206f96d3bf80f298b7e0d9b06a4630eeb29ea791807e06a9fcea229973`
- field-preview: `08893ba385fd9ccfd6ea3efbf74b37cd7e7509bdfd8fd573163961d668eeb697`

Evidence outputs: [build](battle-main-build.log),
[focused combined contracts](battle-main-contract-tests.log),
[controls](battle-main-main-tests.log), [tail](battle-main-tail-tests.log),
[screen](battle-main-screen-tests.log), [lifecycle](battle-main-lifecycle.log),
[native battle inventory](battle-main-battle-inventory.log),
[field inventory](battle-main-field-inventory.log),
[hash audit](battle-main-hash-check.log),
[story drawing](battle-main-story-render.log),
[captions/depth](battle-main-story-presentation.log),
[battle stop](battle-main-preview-stop.txt),
[retained field stop](battle-main-field-preview-stop.txt).

## Reproduction and next task

From FFSeraph in PowerShell:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-main-build.log
./tools/capture_battle_main_validation.ps1
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B tools/export_battle_main_source.py
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B tools/verify_battle_main.py
```

The collector uses actual retail files, the completed CTest evidence and
confirmations at 533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200. Final
snapshots request tick 5000 and retain exactly 4290. B selects the original
captured Map 300 stage. No field script or battle action is advanced by drawing.

The next unsupported call is **BattleScadule/source line 63022**, an ordinary Astra
implementation task. Its first DamageActionExec gate has BC+0x7db0=0 and returns
zero unchanged; BC+0x7db4=0 skips ReflectionDamage, and the action/script stacks are
empty. Phase 0 then chooses **Sneak attack! / system message 0x10a** from start
flags 26. StartTopMessage(text, 30) scales by message unit 32: timer 60, then 59 after
BattleMain's same-frame message update. It sets the real message owner and wait
flag 0x100 and requests phase 1. After the message wait, original phase 1 wait poses
must execute before phase 2. This is the recommended next coherent milestone.

The first phase 2 script is **enemy 48 init hook 0**, record 6787/hook 67/PC 6854,
bytes `07018000000b0100000007018000000b00000000ff`. It sets enemy and Sol
no-death byte 0x62f through BSC bank 1/key 0x8000, reselects enemy 48 and ends the mode 0
frame through its real EndAction lifecycle. This precedes formation 1000's
mode 100 main entry 108018/opcode 0x09. Canonical frozen `battle_scripts.md` defines the
flag mutation; native actor-flag services, frame protocol and EndAction are
contract integration dependencies; phase 2 also needs CheckEscape. No new
Opus research question was found. Wider
action intake is unnecessary for the initial message checkpoint.

Original HUD/menu rendering is a reasonable alternative next milestone for a
more usable prototype. Let the user choose before another milestone. Playable
first turns/actions, audio and the first actual battle-return cycle remain
unfinished.

## Files and implementation seams

The milestone's source changes comprise native controls/wait gates
(`battle_main.*`), ordered neutral ownership tail (`battle_main_tail.*`), original
screen work (`battle_screen.*`), shared object execution (`battle_startup.*`),
status presentation fields (`battle_models.h`), native menu state
(`battle_scene.h`), the distinct palette event gate (`field_palette.*`), live
runtime integration (`field_story.*`), inventory/preview reporting and focused
contracts. Source export, proof capture and hash verification keep the frozen
inputs reproducible. Current documentation changes are listed by the final
checkpoint diff; historical milestone sections remain historical.

## Files changed in this checkpoint

### Build/native implementation

- `CMakeLists.txt`
- `src/battle_models.h`
- `src/battle_scene.h`
- `src/battle_startup.cpp`
- `src/battle_startup.h`
- `src/field_palette.cpp`
- `src/field_palette.h`
- `src/field_story.cpp`
- `src/field_story.h`
- `src/main.cpp`
- `src/narration_preview.cpp`
- `src/battle_main.cpp`
- `src/battle_main.h`
- `src/battle_main_tail.cpp`
- `src/battle_main_tail.h`
- `src/battle_screen.cpp`
- `src/battle_screen.h`

### Focused and live regressions

- `tests/battle_render_tests.cpp`
- `tests/field_map_lifecycle_tests.cpp`
- `tests/field_story_presentation_tests.cpp`
- `tests/field_story_render_tests.cpp`
- `tests/oracle_tests.cpp`
- `tests/battle_main_tail_tests.cpp`
- `tests/battle_main_tests.cpp`
- `tests/battle_screen_replay.h`
- `tests/battle_screen_tests.cpp`

### Documentation

- `CHANGELOG.md`
- `HANDOFF.md`
- `README.md`
- `docs/BATTLE_FADE.md`
- `docs/CONFORMANCE.md`
- `docs/PROGRESS.md`
- `docs/BATTLE_MAIN.md`

### Reproduction and validation

- `reports/battle-main-0.1.72.md`
- `reports/battle-main-battle-inventory.log`
- `reports/battle-main-build.log`
- `reports/battle-main-contract-tests.log`
- `reports/battle-main-fade-tests.log`
- `reports/battle-main-field-inventory.log`
- `reports/battle-main-field-preview-stop.txt`
- `reports/battle-main-field-preview.log`
- `reports/battle-main-field-preview.png`
- `reports/battle-main-fixtures.json`
- `reports/battle-main-hash-check.log`
- `reports/battle-main-lifecycle.log`
- `reports/battle-main-main-tests.log`
- `reports/battle-main-mid-preview.log`
- `reports/battle-main-mid-preview.png`
- `reports/battle-main-preview-stop.txt`
- `reports/battle-main-preview.log`
- `reports/battle-main-preview.png`
- `reports/battle-main-screen-tests.log`
- `reports/battle-main-source-manifest.json`
- `reports/battle-main-story-presentation.log`
- `reports/battle-main-story-render.log`
- `reports/battle-main-tail-tests.log`
- `reports/commit-0.1.72.txt`
- `tools/capture_battle_main_validation.ps1`
- `tools/export_battle_main_source.py`
- `tools/verify_battle_main.py`
