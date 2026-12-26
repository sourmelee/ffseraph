# Battle rendering preparation (0.1.65)

## Current0.1.111: bottom battle panels

The Windows battle view now includes live party vitals, native turn/casting
gauges and status icons, enemy groups and the full-width target panel. Original
panel geometry/values/colours/order are verified by independent native traces;
the desktop font/window raster remains a presentation seam. See
[current HUD scope](BATTLE_HUD.md). The inspection renderer still does not claim
complete original BattleDraw/GL parity; the historical preparation notes below
describe their dated boundaries.

## Historical preparation checkpoints

Current 0.1.71 advances the same real formation150 through the original ten-frame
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

Historical0.1.67 now reads installed native background12 and its palette. The UI
snapshots that existing owner without another file load; stale UI pixels cannot
replace it. Both live objects remain hidden and the labelled inspection stays
stationary. Retain4274/Map300 before AppearBtlCharacter; B shows the retained field.
The footer reports background/initiative ready and character appearance next.
[Current scope](BATTLE_BACKGROUND.md). Earlier UI-only ownership is historical.

Historical0.1.66 executes initiative/caller debt and retains the same real encounter
at4274/Map300 before native background load. The read-only art seam below remains
intact: texture12 is not installed early and both live objects stay hidden.
The footer now reports initiative ready; appearance/combat remain pending.
[Initiative scope](BATTLE_INITIATIVE.md). The0.1.65 boundary below is historical.

The opening preview now offers a **read-only battle art view** at the real
formation150 boundary. It uses requested background0/palette0 and the actual
Sol/actor0/object31 and enemy48/actor5/object30 image/animation owners created
by InitBtl. It does not enter another scene or execute the initializer out of
order. The live stop remains **frame4274 / Map300 / generation9 / game4 before
InitBtlStatus**. Last field source remains4238/common257/block11/payload406/
opcode0x50, bytes5001000001000101000201000301000401000501000600.

## Visible build

Run Opening Preview.cmd. After the real opening stops, the window shows
"Battle art preview (gameplay paused)". Press **B** to switch between the battle
composition and the retained original Map300 raster. R restarts; Esc closes.
The battle view is stationary. Initiative, script1000, appearance, combat,
menus, audio and field return have not executed. The caption states that limit.
Snapshot tests can request `--battle-view 0` or1; interactive default is1.

Background preparation is owned by the Windows presentation adapter. It reads
the exact btlbg0_0 resource key once and caches decoded pixels. It does **not**
load shared texture12 early, increment a resource reference, change BattleClass,
call a service or advance a tick. Missing requested palettes do not fall back
to palette0. Preparation failures retain the gameplay boundary and show the
specific rendering error over the captured field scene.

## Native drawing seam

`battleBackgroundDraw` ports DrawBtlBg's original rectangle/color expressions:
texture width+4, centered integer origin truncating toward zero, phase1 zoom
clamped0..0.25, timer-based alpha128..255, and the supplied shake offsets.
These are drawing calculations; the original phase/timer/shake producers are
not supplied or advanced by this renderer. The retained encounter has phase0
and no background shake. Its converted PNG measures650x398, giving rectangle
(-7,-7,654,398) on the640x384 logical canvas.

`battleModelDraw` samples each existing controller's sequence and float phase
through the existing ARM-derived animation parser/key selector. It preserves
part order, source X/Y rectangles, local offsets, part flips/colors and actor
horizontal facing. Negative/invalid sprite IDs and out-of-range sequences
draw nothing like the original guards. Unsupported rotations/bindings/flips
remain explicit. The static path uses the controller box centered on the anchor.
Drawing does not require the Exec flag or tick the controller.

A Switch report during the Elgo fight showed “Battle actor affine transform
is singular”. An effect can leave a visible model with a collapsed XY basis.
For a finite transform below the previous inverse-sampling threshold
(`abs(determinant) < 1e-12`), skip that pose without changing the model.
This keeps the underlying pixels intact and permits a later mirrored or
expanded pose. Nonfinite inputs and unsupported Z scaling still fail.
`actor_rotation_contracts` covers the collapse and recovery synthetically.

The archived Elgo/Diana replay on Windows reproduced the reported error
with the old renderer at frame 2725689 in formation 11. Actor 6 was still
visible with both scale axes at zero. With the fix, the replay rendered
through the collapse and exited formations 11 and 12 at frames 2725855
and 2734631. At the next saveable field frame (2735668, map 1699), the
state fingerprint (9764224926813926901) and RNG count (618386) matched
the archived route. The replay used the Switch frontend's battle draw
mode selection. On-device confirmation remains open.

The scene renderer visits the actual object-pool list, binds present actors by
their portable object handles and stable-sorts by ascending priority. The
original strict-less-than sort preserves equal-priority insertion order. It
draws the background first, then enemy priority1, then Sol priority2. The
current three commands use texture12 for the UI background and existing
textures19/14 for the two controllers. No replacement sprite is fabricated.
The global start-flag4 reflection projects x→490-x and flips horizontal facing;
it is not set in this actual request. Effect/particle/standalone-animation
owners are explicit drawing boundaries when present.

From 0.1.208 effects are drawn inside that reflection too: `BattleDraw`
(libjniproxy c:65466–65478) pushes `Flip(1)`, `Translate(-490)` once and draws
particles, sprites, effects below draw order 7, the status display and the
remaining effects inside it. `BattleEffects::draw(..., mirrored)` starts from
the matrix x→490-x. `mirrored_effect_canvas` checks the reflection of a retail
effect raster. Since 0.1.320 the desktop status overlay projects through this
same matrix. The retail ailment raster contract checks the icon pixels from
both actor facings. The matrix follows `BattleDraw` and `StatusDispDraw` in
the original ARM disassembly.

For effect sprites covering at least 4096 pixels in the clipped bounding
box, blend modes 1 and 2 use four local 256-entry tables. These store the
same palette and opacity conversions used by smaller sprites. The tables
last for one draw so animated tint and palette changes apply immediately.
`battle_effects_contracts` compares a 64 by 64 sprite with two half-height
draws across both texture environments and blend modes.

On the archived formation 13 route, all 203 frames sampled every 89 ticks
matched the previous renderer byte for byte. The first 200 samples averaged
55.1 ms before and 30.9 ms after in an instrumented Windows Release build.
These measurements cover `renderBattleStory` alone and exclude the HUD,
display and simulation. Console frame rates still require hardware testing.

`drawBattleRectangle` is a headless flat CPU seam with clipping, pixel-center
nearest sampling, palette multiply/add, part tint and alpha composition. It
returns an RGBA640x384 raster for the Windows adapter to enlarge uniformly1.5x.
Nonneutral blend modes and unsupported transforms stop explicitly.

## Inspection versus gameplay

Normal `sceneVisibility` mode respects each original native object's visibility
and actual object position. Both live objects are still hidden, so it draws
only the background. `setupInspection` can display their loaded controllers
without changing those flags. It projects a stationary FFL base layout:
Sol anchor(400,80), enemy anchor(156,140). Sol's actual actor base remains(0,80)
and its scene object has not been positioned by AppearBtlCharacter. The player
X formula is taken from SetPlayerBasePos/AppearBtlCharacter, but neither call
runs. Script1000 could later alter this composition; its effects are not guessed.
The enemy center is the already-completed real initialization result.

The old `sharedSizes` controller marker denotes App's screen-ratio XY scale,
not a size-list pointer. App::setScreenRatio sets it to(1,1) for a640x384 logical
viewport; the Windows adapter enlarges that viewport uniformly. This establishes
the neutral preparation seam, not all original controller/object transforms.
Converted PNGs lack ICP logical-size/filter metadata. Their measured pixel
extents are an explicit desktop presentation choice where metadata is absent;
Android filtering, half-texel sampling and exact GL output are not claimed.
Full object transforms, status drawing, battle menus, screen layers, particles,
effects and appearance/movement remain later integration work.

## Evidence

Frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96 remains gameplay
authority. The battle-core contract delegates this native presentation seam.
Nine complete original functions and btlbg0_0.png are newly pinned alongside
the unchanged previous source/assets. Forty-eight literal source background
projections and three grouped raster/controller/live contracts are separate
from ARM gameplay totals. No new FFOracle vector intake or expectation change.

The live regression runs New Game with the same scheduled inputs, proves the
actual background and controller texture owners, hidden normal-mode output,
inspection draw order and repeated read-only battle/field drawing. It checks
BattleClass, all21 persistent members, field actors, animation parents/bindings/
calls/phases, object positions, pool ownership, RNG and retained retry. Shared
texture12 remains uninstalled; actor visibility and field raster stay intact.
Battle2,405/0/1,632, field920/0/3,085, all150 actions pending.

Next: resume the live initializer at InitBtlStatus using the frozen initiative/
escape contract, then preserve background/script/appearance/ATB/BGM ordering.
This remains ordinary native implementation. No new Opus semantic question.
No field event script may survive the eventual init_reload after battle.

[Reproduction, screenshots and hashes](../reports/battle-render-0.1.65.md).

## Summon images: btlanm bank 5 (0.1.212)

`EffectPlay` (libjniproxy.so_new.c:85770) gives a kind-3 layer on btlanm bank 5
its own animation controller. Its image list's second half-word names the
image: below 0x200 `mon{id}_0`, otherwise the character image id − 0x200
(`LoadCharaImage`); the texture is shared under reference key 0x5000000 | id.
`FieldResources::acquireCharacterEffectImage` owns that key; the references
are released with the effect. Summon frames run up to four rows past their
128- or 256-pixel textures (Judgment Bolt: 104 × 132 on 128 × 128); the
original textures are `GL_CLAMP_TO_EDGE` (`MtxTexture::CreateTexture`,
`LoadTextureFromPNGFile`), so those rows repeat the edge texel. Test:
`summon_effect_canvas` (5/4 and 5/5). Confidence HIGH for binding and clamp,
MEDIUM for the picture (checked by eye, no ARM raster).

## Animation records without a size (0.1.215)

`MtxAnmCtrl::SetAnimeData(long, int)` (libjniproxy.so_new.c:36640) stores
`table base + offset` and the six subsection pointers; it keeps no size.
FFSeraph still bounds every read, but by what the original can reach:

- An empty entry (its offset equals the next one) reads the record stored at
  that offset, i.e. the next non-empty entry's. btlanm bank 4 has 53 such
  entries (4/9–4/12 read 4/13); bank 6 has one. HIGH (pointer arithmetic in
  the decompile; `summon_effect_canvas` checks it).
- Loop records are bounded by the record, not by the loop table: btlanm 4/97
  sequence 5 has one loop over an empty table and reads `{1, 1, 0}` from the
  key table. MEDIUM: no effect has been seen playing that sequence.

An empty entry at the very end of a table still stops ("Truncated animation
entry"): the original would read past the bank.

## Effect anchors on actors (0.1.217)

`MtxEfcData::CalcAnchorPosition` (libjniproxy.so_new.c:38781) takes a base /
target anchor from the object's `+0x1c` / `+0x20` (ARM run, HIGH). Only
MovePos callers write that pair, with the move's destination (MoveBasePos,
MoveActionPos, ChrActionStart, ChrActionAttack, ChrActionProtection,
ChrActionMoveBasePos, ChrActionEnd, AppearBtlCharacter, BSC MOVE); FFSeraph
keeps it as `placement.home`. A layer bound to the object writes the drawn
position `+0x28..+0x30` (`SetViewParam`, c:39415). `BattleEffects::exec`
therefore hands each actor object's `home` to the anchor (`EffectObjectView::
origin`) for the pass and clears it afterwards; field effects are unchanged.
Status since 0.1.218: the destination anchors are off by default
(`FieldStoryRuntime::legacyEffectAnchors_`), because they change the timing of
nearly every battle and the exact-frame goldens with it; only 0.1.217 journals
replay with them (`battleEffectAnchorProfile`, see `docs/ACTOR_FREQUENCY.md`
for the profile-epoch pattern). With the default, a layer bound to the actor
it is anchored on drifts (every hit knockback; Moogle Dance far off screen):
a known divergence, HIGH, waiting on that decision
(`reports/player-abilities-milestone-218.md`).
