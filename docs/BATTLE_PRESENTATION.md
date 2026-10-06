# Battle presentation reconstruction, 0.1.16

Current0.1.68 executes original character placement and startup wait on the same
real encounter. Sol home/current400,80/facing1 and enemy48 at156,140/facing0,
stack depths-1, wait5/flags6, no RNG. Both scene objects remain hidden until later
reveal. Retain4274/Map300 before CheckEnemyPosition.
[Current scope](BATTLE_APPEARANCE.md), [validation](../reports/battle-appearance-0.1.68.md).
Earlier boundaries below are historical.

Historical0.1.65 connects a read-only rendering seam to the actual live encounter's
background and Sol/enemy controllers. The story stop remains before InitBtlStatus;
its labelled stationary composition does not execute appearance or scripts.
[Current scope](BATTLE_RENDER.md), [validation](../reports/battle-render-0.1.65.md).
The enemy-only0.1.16 fixture and its limits below remain historical.

Scope: enemy-only resting presentation on a steady battle canvas. The original
battle scheduler and startup scripts are not running. No compatibility layer.

Source: Decomp/Functions/libjniproxy_c.c, pinned Android library identity recorded
in reports/animation-axis-audit.txt. Frame axes additionally verified in ARM64.

## Formation and coordinates

LoadFormation (93160) reads signed BE16 enemy ID,X,Y and one flags byte.
Native formation() now retains both positions and bounds records against the
next greater formation offset. Formation150 enemy48 raw position is(140,116).

SetBtlEnemyParam (79726-79727) stores X/Y at actor+0x63c/+0x640.
SetBtlEnemyModel animated branch (79320-79340) assigns controller width32,
height48 at actor+0x690/+0x694. SetBtlEnemyParam (79824-79831) copies the
controller and adds half those dimensions to the stored base coordinates.
The resulting anchor is(156,140), not(164,140): sprite rectangles happen to be
48x48 but the controller box is32x48. MoveBasePos (72605) and MoveActionPos
(86879) use the stored enemy coordinates. ObjCtrl Exec (49230) passes object
position to its animation controller. Local animation part offsets are applied
relative to that anchor.

BattleDraw (63720) and DrawBtlBg (64942) use a640x384 scene. For the steady
background path, no shake and no phase1 entry zoom, destination dimensions are
(textureWidth+4,textureHeight); its origin is the centered offset cast to int,
truncating negative halves toward zero. For exported PNG650x398 this gives
(-7,-7,654,398). Native rendering clips to640x384 and uniformly enlarges scene
by1.5 inside the960x704 diagnostic window. Window resize preserves the layout.

Not yet represented: battle type flips/490-axis shift, movement, actor-level
transforms from statuses, phase1 background zoom/alpha, camera shake, effects,
true encounter background selection and startup state. Fixed neutral assumptions
are shown in the footer rather than claimed as the live original encounter.

## Enemy resting appearance

EnemyWaitAppearance reconstructs the selection portion of SetChrWaitAnim
(66788-66909) for enemy actor type1, from explicit actor-state snapshots:

- +0x629 lock leaves the previous animation unchanged.
- Start with +0x638; +0xb8 bit0x20000 overrides it to10 or0 depending on
  +0xb4 mask0x30.
- When action state+0x504 is zero: +0xb4 bit0x80 chooses9; otherwise masks
  +0xb4&0x594f or +0xb8&0x20000001 choose3; otherwise +0xb8&0x13900000 or
  +0xc0&0x100 choose1. That ordering is significant.
- Horizontal facing comes from +0xbc bit0x8000 or enemy +0xb4 bit0x400.
- +0xb8 mask0x2 (bit index1) supplies controller byte+0x1f; its broader
  rendering behavior is not interpreted by this selector.

The player-only escape branch is inapplicable. The function does not implement
status-effect allocation, release or visibility side effects. BTLACT::Init
(94698+) clears the relevant state including +0x638; enemy48 original initial
status is0 and formation flags0. A neutral snapshot therefore selects sequence0.
Startup scripts run at62840-62860 and can change animation. Later commands and
opcode0x15 also change it. The preview does not claim to have reproduced those.

## Validation

Meaningful contracts cover signed coordinate reads, next-record bounds, controller
center adjustment, truncation, status precedence, action/lock behavior, facing
and neutral selection. Retail checks preserve formation150's coordinates and all
17 corrected sprite rectangles. Resting/walking PNGs visually inspected; no
runtime reference capture from the original game or interactive UI test yet.
