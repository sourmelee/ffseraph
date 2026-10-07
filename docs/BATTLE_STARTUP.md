# Real InitBtl completion and manager ownership

Current 0.1.71 executes the original ten-frame scene fade-in after this initializer.
It retains4285/Map300 before BattleMain, after state2 adoption. The original
initializer below is preserved; its final outer frame also performs PaletteSync.
[Current fade scope](BATTLE_FADE.md), [validation](../reports/battle-fade-0.1.71.md).

## Historical 0.1.70 initializer checkpoint

The actual New Game encounter continues from frame4274 / Map300 / generation9 /
game4 before ReserveBGM, source62864. Its original InitBtl now returns1 on that
frame. The next boundary is **frame4275 before BattleScene state1 fade-in**,
before the next caller's counter/soft-reservation/state changes (entry62647;
next state1 mutation62667).
Current/requested scene states remain **0/1**. No formation main script, battle
turn, action or field return has executed.

Last field source remains4238/common257/block11/payload406/opcode0x50,
packet `5001000001000101000201000301000401000501000600`, operands
`150,0,0,2,31,18,2`. This is the same real request and persistent party.

## Exact initializer tail

1. Shared SoundCtrl ReserveBGM31,false: reservation mode0, source byte1c clear.
   Known playback determines restart; unknown playback stays explicitly unknown.
   The leaf does not change the field map's BGM word or pretend audio played.
2. Clear6e08, request state1 at6dec, clear the eight-byte6e00 work, set6dfc to
   `(startFlags & 7)==0`. Forced start26 leaves phase0. Current6de8 stays0.
3. Restore the original allocation-category stack. Battle scene initialization
   and InitBtl have separate balanced category5 scopes. Native category returns
   to1 with depth0. This metadata is separate from desktop allocation; actual
   C++ texture/controller/widget ownership is retained.
4. Run the standalone animation manager, whose real used list is empty here.
5. Run the object manager in original used-list order31 then30. Resolve the
   actual actor/model owners, cache position+offset and flip before movement,
   advance each enabled embedded clock once and increment each active object's
   execution counter. Sol and enemy48 are stationary; positions stay400,80,0
   and156,140,0, flips1/0. Both phases and execution counters become1. Enemy
   template controllers stay at phase0; they are not standalone allocations.
6. Return1, leave state1 requested for the next frame, and advance the host frame.

The state0 caller reserves soft controls0,0. Its frame counter increment is
subsequently cleared by InitBtl, as original. Standalone animation ownership,
unconnected object bindings and moving objects are explicit remaining manager
boundaries. Complete-list preflight prevents partial object ticking on an
unsupported retry. Stage cursors preserve completed preceding tail work.

## Corrected release and draw semantics

Earlier FFSeraph checkpoints misnamed object byte18 as visibility. Original
player/enemy setup writes `object+0x18 = 0x100`: byte18 is release ownership and
byte19 is active. Sprite-manager object collection checks byte19; the embedded
animation's draw byte1e separately controls model visibility. No later actor
reveal store is required by this setup. The native property is now autoRelease;
changing it does not suppress drawing or ticking. The older hidden-object
wording is historical and is superseded by this source-backed correction.

Original BattleSceneDraw state0 paints white without BattleDraw. The separately
labelled stationary inspection displays actual prepared assets and cached
positions. It does not execute fade-in or advance the game. The production scene
fade/result presentation stays explicit until implemented. Painting and retained
retries preserve models, texture owners, event roots, persistent members and RNG.

## Evidence and remaining work

Gameplay authority remains committed FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
The already frozen start.py, original InitBtl/caller/SoundCtrl/memory-stack/
manager/draw/setup/release functions and existing vectors remain authority.
[Source slices](../reports/battle-startup-source-manifest.json) separate this
recovered implementation from whole-InitBtl ARM verification, which is not claimed.
Five grouped category/BGM/tail/manager/resume contracts and the actual opening
regression are source/native evidence. No fixture expectations or new vector
families change; all150 whole actions remain pending.

Next ordinary implementation is the original ten-frame state1 fade-in and its
caller/drawing order, then BattleMain phase0 and formation monitoring. There is
no identified new Opus semantic question. Audio playback, player battle controls,
combat and battle-return reload remain pending. No event script may survive that
future reload. [Validation](../reports/battle-startup-0.1.70.md).
