# Scripted battle ending —0.1.82

Current0.1.84 continues the former5302 boundary through same-frame BattleSceneEnd,
FieldSceneInit and mode4→3, then actual Map300 reload5305. Rebuilt events retain
5306/event6/block5/payload5146/0x13. See [return lifecycle](BATTLE_RETURN.md).
The following0.1.82 ending checkpoint and its isolated evidence remain historical.

## Authority

Use the frozen FFOracle0.13.0 battle-core contract, commit
35d1207868f7ef3b072d0d529b5b08a56b4bdb96, existing ARM-verified
`writeBackParty`, and pinned original source. No new vectors, expected-output
changes, whole-family promotion or new ARM execution are claimed.
[Exact input/function hashes](../reports/battle-end-fixtures.json).

Original functions: BattleScaduleEnd72223, EndBattle63427,
MtxAnmCtrl::Release36665, ReleaseEffectWork62143, ScreenEffectDraw65089,
GameClass::GetColor132323 and GameClass::run129189. The latter calls
MainFunc, PaletteSync, then ChangeMainFunc in the same simulation frame.

## Live implementation

The original scheduler's phase6 follows its existing damage, action, script and
wait gates. Step0 configures black screen-B fade0→255 over15 ticks and wait0x20,
unless result bit11 suppresses it. Full native BattleMain screen/wait execution
owns timing; the isolated end_phase test driver is not used by the live runtime.
Step1 requests BattleScene4. Scene switching still occurs in the next
BattleScene caller, which invokes EndBattle without another BattleMain tail.

EndBattle performs these operations in source order:

1. Clear start flags7de8; end the actual bottom-message owner (null on this route).
2. Write back the present party through actual persistent-member handles.
   Reuse the verified recovery kernel: aggregate eligible party recovery,
   apply recovery only for victory0x100, clamp only above persistent maxima,
   convert Venom to Poison in actor status, mask persistent status with0x20ff
   and clear only member appearance byteb0.
3. Release actor controllers650/740 for each present actor, slot order0..12,
   preserving unrelated raw words. These are distinct from the scene object's
   embedded animation; its own binding list survives until BattleSceneEnd.
4. Reset palette events and dispose images12..511 in ascending order. Slots0..11
   survive. Disposal drops native image payloads and resets palette work while
   preserving registry keys, raw texture-reference counts and field bindings.
   The texture's manager attachment is gone; later effect finalizers must not
   decrement a detached image's reference count. InitReferenceWork later owns
   the reset of reference metadata.
5. Clear current/requested BattleScene states; apply the original return-mode
   override only when encounter flags8/2 and result0x200 are all present.
6. Reserve BGM0,false unless encounter flag4 suppresses it. Start flag0x100 was
   already cleared in step1; its old value cannot suppress this reservation.
7. Execute the reached category5 release with an explicit allocation inventory:
   bottom strings already freed, formation override null. BSC/animation parent
   buffers use category1; effects9, image binding arrays10, image loads11. Native
   widgets use separate C++ allocation. None is prematurely destroyed here.
8. Request the original return mode; ModeChange writes requested mode and clears
   requestFlag. The old game mode is retained until ChangeMainFunc runs.

Completed preceding stages are not replayed when a later native owner is absent.
Non-null bottom-message or formation-override ownership remains explicit.
Other battle outcomes and reward/progression/result windows are separate paths.

The desktop draws screen-B after message/menu presentation, using source integer
interpolation and raw GetColor packing. The command menu is only drawn in phase2.
After image disposal, the retained opaque ending layer is shown without reading
released assets. Nonopaque/no-fade ending snapshots remain explicit boundaries.

## Separate manager contract

`FieldEffects::releaseBattleManagers` is source-derived and tested in isolation.
It finalizes particles, effects, then objects in physical slot order and rebuilds
those free lists. It preserves unrelated animation-manager nodes, field records,
actor associations and configuration. Effect-owned animation/nested bindings are
returned individually; object embedded animation requires its external owner
callback. Unknown particle payloads, untracked field texture ownership and invalid
or cyclic bindings retain explicit boundaries before mutation.

This is preparation for BattleSceneEnd, **not evidence that live BattleSceneEnd
or field return has executed**. It is not called from EndBattle.

## Next lifecycle

After EndBattle and PaletteSync, finish ChangeMainFunc in that same frame:
ReserveSE0/SE2(0), BattleSceneEnd, FieldSceneInit, then update game mode.
BattleSceneEnd orders bottom-message release, manager release, BSC buffer release,
formation pointer clearing, Auto selection capture, main widget release, six
subwidgets and six lists. Preserve raw aliases where the original leaves them.

FieldSceneInit recreates field controls/primitives without resetting actor
position or the battle-pause mode. Existing ModeBattlePause then reaches0x10003
reload. Consume the frozen field contract: rebuild event roots from persistent
state, never resume the old battle-calling field script and never manufacture a
fresh destination scene. This is ordinary implementation, not an Opus blocker.

[Live trace and validation](../reports/battle-end-0.1.82.md).
