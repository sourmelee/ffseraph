# Live player model ownership (0.1.63)

Current0.1.70 completes InitBtl on the real formation150 request at4274.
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
[Current scope](BATTLE_STARTUP.md), [validation](../reports/battle-startup-0.1.70.md).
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

Historical0.1.67 preserves the same player/member/model owners through native
background12, field-element reset and absent formation init hook. Retain4274/
Map300 before AppearBtlCharacter; the live object remains hidden, clock0.
[Current scope](BATTLE_BACKGROUND.md).

Historical0.1.66 preserves the same player/member/model owners through initiative
and caller debt. Retain4274/Map300 before background load; no appearance or model
tick is executed early. [Scope](BATTLE_INITIATIVE.md). Earlier boundaries are historical.

Historical0.1.65 reads these same owners in a stationary battle art preview. The
App::setScreenRatio source establishes neutral XYscale(1,1) on the640x384 logical
viewport for the sharedSizes association. It is not a size-list pointer. No
appearance, controller tick or arbitrary object-transform execution is claimed.
[Rendering scope](BATTLE_RENDER.md).

Historical0.1.64 preserves all player ownership below and completes the actual
formation enemy48 setup. Retain4274/Map300 before InitBtlStatus; counts are now
player1/enemy1. [Enemy ownership](BATTLE_ENEMY_SETUP.md),
[validation](../reports/battle-enemy-0.1.64.md). The0.1.63 live boundary below is
historical. The existing sharedSizes marker represents a deferred global
transform association, not a verified size-list pointer or complete battle draw.

The real opening completes Sol's SetBtlPlayerParam on the same member, actor
and scene object. It now stops **before SetBtlEnemyParam**, actor5/enemy48,
inside InitBtl at scheduled **frame4274 / Map300 / generation9 / game4**.
The source enemy call is line62824. Last field instruction is still
4238/common257/block11/payload406/opcode0x50, packet
`5001000001000101000201000301000401000501000600`, operands
`150,0,0,2,31,18,2`. No field packet is skipped or synthetic scene installed.

## Authority and evidence

Frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96 stays authoritative.
The battle-core handoff delegates image/MtxAnm/status-palette presentation while
requiring original timing and ownership. Original source is pinned at SHA-256
9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12.
Ten complete function ranges, five original retail resources and256 literal
appearance branch projections are in the [source manifest](../reports/battle-player-source-manifest.json).
These projections and three grouped native contracts are separate from ARM
gameplay vectors. Whole InitBtl and whole presentation ARM execution are not claimed.
No new FFOracle vector file or changed expected output is consumed.

## Original ordered continuation

1. SetBtlPlayerModel acts only on player-side actors and sets animated-model
   byte628. Select appearance from the same immutable member: Toad before Mini,
   then override, then enabled job image unless forced Stone, then base image.
   Preserve original signed16 image and byte palette/animation packing.
2. If packed image/palette/sub is unchanged, leave image/controller ownership
   and playback state untouched. Otherwise ResetPaletteEvent, DisposeImage and
   LoadCharaImage in that order, using reserved texture14+actorSlot. Resolve
   the requested palette file, falling back to palette0 only when absent.
3. On a valid image, parse the original btlanm_sp.dat bank0/subentry, reset the
   embedded controller to sequence0/phase0/rate1, enable execution and drawing,
   clear separate controller flag18 and associate the shared size-list seam.
   Bind animation image slot0 to the existing reserved texture object even
   when image load fails. Failure preserves prior controller data/playback.
4. On a changed packed appearance, set object and embedded controller priority
   to actorSlot+2 for valid party slots, otherwise1; set both boxes to32x48.
   Store image/palette/sub in actor20/24/1c. Keep the same shared object pool.
5. SetStatusPal clears actor62a, then resets each bound texture's palette-event
   aliases and restores its original palette. The live neutral path and Stone
   path end with FlushPalette; original FlushPalette returns its argument
   without mutation. Other color/fade/pulse paths remain explicit unsupported
   services. They are not acknowledged as neutral.
6. Run the existing original player numeric tail: conditional poison timer,
   completion834=1 and838=-1, then actual member equipment setup. Increment
   BC7dfc only after the complete player call returns. Visit all five battle
   party slots in place, preserving holes. After the party loop, clear enemy
   completion count7e00 before the first enemy initialization call.

ResetPaletteEvent clears aliases4/8/c/14/18, preserving flags0, change-loop
alias10 and unrelated target/color state. SetOriginalPalette resets work only
for valid images. Native battle images have separate payload owners from old
field registry metadata; texture14 is shared through PaletteCtrl. The embedded
player controller does not allocate from the separate1024-animation pool.

## Proven live state and remaining scope

Sol actor0/member0 retains object31/handle32, baseY80, HP71/MP21/ATK12,
commands1/2/3/4 and same persistent member identity. Actual image13/palette0/sub0
owns fldchr13_0.png and parsed btlanm_sp.dat. Texture14 is valid with original
white palette, controller box32x48/priority2, sequence0/phase0/rate1. Actor628
and834 are1,838 isFFFFFFFF; hands20/0, types2/0 and hand mask1. BC7dfc=1.
The original object is still invisible: AppearBtlCharacter has not run.
No battle RNG draw or animation execution occurs during these calls.

Other12 actors remain absent; enemy count is0. Formation150 still requests
enemy48 at140,116, with flags10/startflags26 and script1000. All21 members,
field map/actors/events, wallets300/0, inventory, scene menus, bsc.dat reference1
and captured actual field raster survive. Retry is latched before mutation,
reallocation, tick, resource reload or repeated lifecycle work.

The next call is ordinary native enemy initialization using frozen contracts
and actual formation data. Enemy model/position/status work, initiative,
background/script1000, appearance/start ATB, playable battle and field return
remain pending. Event scripts must be rebuilt on eventual init_reload.
No new Opus question is identified. [Validation](../reports/battle-player-0.1.63.md).
