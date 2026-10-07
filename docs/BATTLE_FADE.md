# Original battle fade-in on the live opening (0.1.71)

This records the historical fade checkpoint. [0.1.72 BattleMain startup](BATTLE_MAIN.md)
now continues the same opening through five wait frames to the scheduler call at4290.

The actual New Game opening continues from frame4275/Map300 before the next
BattleScene caller. Its pending formation150 request and all scene, actor,
resource, party and field owners are reused. No synthetic encounter is created.
Ten state1 calls execute at4275..4284. The caller at4285 adopts state2 and retains
the exact next call, **BattleMain/source62697**. Current/requested2/2, scene
counter11, fade work6df0..6dfb zero. BattleMain has not executed.

## Caller and frame order

Before dispatch, increment7dbc unless the old current state is5; reserve soft
controls0,0; adopt a different requested state and clear6df8u32/6df0u64. The
state1 body increments6df0. Steps1..9 use trunc(step*255/10); step10 uses255 and
requests2 without adopting it until the next caller. Phase6dfc remains0.

Present actors with a nonnull object648 receive cached draw color object+d4.
Party-side14==0 stays white; other sides use gray in RGB and min(gray+128,255)
alpha. This does not alter base color44, active/update/release/model visibility,
position, animation time or object counters. Animated parts multiply each
cached color channel by their key color with integer division255; static models
use the cached color directly.

GameClass::run synchronizes palette after MainFunc. The native host now does
that for InitBtl's returned frame and all ten completed fade frames. It does not
call the field tail or PaletteExec during state1. No wait, ATB, script, effect,
particle, standalone animation or object manager runs in this fade branch.

## Drawing and its original mutation

BattleSceneDraw calls BattleDraw, then covers it with white alpha
trunc((10-step)*255/10):229,204,178,153,127,102,76,51,25,0. The existing native
background projection supplies original zoom/alpha; the desktop raster draws
actual installed texture12 and actor textures19/14 with cached tint. Android
filtering/GL pixel parity and original battle windows/menu rendering are not
claimed. The labelled startup art inspection is an explicit presentation seam.
State0 still displays source white, and B at the stop shows captured Map300.

Original DrawEnemyParamWindow calls CalcEnemyGroup. Native execution prepares
that mutation exactly once after palette synchronization on each completed
fade frame, independent of desktop repaint cadence. Headless ticks and visible
ticks therefore have the same preparation. This is an explicit desktop frame
policy; it is not a claim that arbitrary skipped Android draws are equivalent.
The reached other effect/particle/standalone drawing lists and screen layers
are empty; nonempty unported drawing producers remain explicit boundaries.

CalcEnemyGroup calls the existing original enemy-row calculation, resets only
five pairs816c..8193 to id-1/count0, scans actors5..12 in order excluding
absent/KO/Stone, groups ordinary IDs into the five slots, and appends special
state-bit16 actors as id223. A sixth ordinary distinct ID is dropped. Five
ordinary groups plus specials writes a sixth raw pair8194/8198, aliasing later
work; this quirk is preserved, including the untouched upper pointer word.
No specials leaves the sixth pair unchanged. The actual enemy48 gives48/1 and
four empty pairs, preserving hand-item handle21. Geometry is preflighted before
committing row/group bytes; actor/resource owners are never reconstructed.

## Retained state and evidence

Sol home/current/cached400,80,0/flip1, enemy156,140,0/flip0, both clocks and
execution counts1. Sol gauge0/1440, enemy1568/1568, row0, wait5/flags6, phase0,
escape59/debt1, RNG0. Script1000/main108018/op09 remains deferred. The original
Map300 root/33 events, captured raster, actors/banks and21 persistent members
remain owned. Repainting and retained retry cannot repeat the caller or mutate
those owners. No event script survives the eventual battle-return reload.

Authority remains frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96
and the same pinned original decompile. Ten new source slices and five grouped
native contracts are separate source evidence, with no new ARM vectors, changed
expected outputs or promoted whole actions. Battle2443/0/1594; field920/0/3085
over17 transports. [Source pins](../reports/battle-fade-source-manifest.json),
[complete pins](../reports/battle-fade-fixtures.json),
[validation](../reports/battle-fade-0.1.71.md).

Next ordinary implementation is BattleMain's input/menu and initial wait path,
then formation monitoring. Its first callee is MenuWidget::Update/source62935.
There is no new Opus research question. Audio, playable combat and field return
remain pending.
