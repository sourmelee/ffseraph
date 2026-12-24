# Live command and target controls

Current0.1.99 adds [Item and shared framed windows](BATTLE_ITEM_MENU.md).
The following records the historical0.1.80 ownership milestone. Its old action10
boundary has since been implemented; unsupported Item effects/Change remain.

## Historical0.1.80

The actual opening proceeds from4484/Map300 before SetBtlPlayerCommand to4531
before ChrActionExec action10/step0. Sol's real menu accepts Attack, cancels target
selection, then accepts Attack and confirms enemy48/slot5. EndBattleMenu submits
the command and the original scheduler starts it. No UI code starts an action,
applies damage or creates a synthetic encounter. The encounter is not yet fully
playable: the player-action dispatcher is the next implementation.

## Native ownership and original ordering

SetBtlPlayerCommand finalizes/reinitializes the existing sub-widget0, rebuilds
its borrowed scene list and copies the retail command labels. The list keeps
original id3, rect498/54/140/220 and136×43 rows at default row adjustment0.
Font size is14 for languages1/2 and18 otherwise. Rows begin disabled; the later
CheckBattleMenuCommand refresh enables them. The actual four rows are Attack,
Item, Defend and Change. The actor heading uses the persistent current name,
including a player rename. Widget attachment order is list, name, left, right.
The inactive switch-button owners are retained; their icon extents and queued
actor switching remain unsupported when needed. No visible switch is fabricated.

Labels come from system_message.msd through the original six-language record
layout: header0x18 has command name/help pairs, header0x34 has enemy names.
Enemy48's actual English label is `???`. The numeric boot command records are
not rewritten and their skipped boot strings are not used as localized labels.

BattleMenuMain consumes a selected row, sets the original delay, checks its
enable byte and clears only actor474..4d3 before StartSelectCommand. Original
Memorandom/sub-list/target/no-target routing is retained, with unsupported
downstream callees explicit. Command memory can select the remembered row;
remembered target restoration remains an explicit boundary.

StartSelectTarget preserves flag priority and the original target/pass owners.
The native target list includes present actors with object bindings, filters
KO/Stone enemies and off-field party, sorts enemies by the signed original
left-edge/bottom/slot key descending, and appends original all-target sentinels.
Menu modes0/1/4/5/8/9/11 are represented; this menu API does not claim the optional
non-menu `who` fallback. InitTargetCursor builds list id5 at the original rect,
copies real labels, enables its rows and owns optional all/side buttons in their
original attachment order before the cancel heading. Desktop side switches use
cursor rebuilding; optional touch-button artwork is separate.
SelectTargetExec compares candidate **count**, preserving the source's quirk
when identities change without changing count. Count change rebuilds/defer;
cancel reserves SE1 and clears target-active, leaving command ownership intact.
Confirmation runs SetSelectTarget and BattleMenuExec's original mode, handle,
index and pass stores. Multi-pass flags preserve their store/call ordering.

SetCommand clears readiness, honors KO/Stone, calculates original turn/fixed/
spell charge arithmetic, applies Berserk/Confuse minimum and member Fast Cast,
clears original stances and requests wait-effect/pose callees in source order.
An immediately ready command joins AddCommandQueue; delayed commands retain
their charge state for the scheduler. Live Attack has zero charge. The reached
ClsWaitEffect has a null188 owner, matching the original early return; a nonnull
owned effect remains an explicit release boundary, never discarded.

EndBattleMenu clears active/target/menu timer, calls SetCommand when confirmed,
records ordinary command memory when enabled, clears its owner/command/global
mask and releases all six lists in order. The existing scene list/widget objects,
widget-owned headings, party records, field roots and actor/image owners survive.

## Desktop adapter and presentation limits

Arrows select a row; Enter/Space confirm; Backspace cancels target selection.

The menu looks (after 0.3.5) lay the classic windows out again from text
measurements (`src/battle_strip.h`, FFSeraph's own; `battle_strip_contracts`):
the party columns are sized from the widest name and from "9999", so a wider
font moves the columns instead of running them together, and the command
window is side by side (FFD), a raised pop-up against the party window
(Advance), or at the left edge (Remaster). Row contents, gauge colours and
status rules are those of `battlePartyHud` and `battleEnemyHud` (HIGH for
the content, which is unchanged; the arrangement is a design choice).

The list pages of the looks (`src/battle_page.h`, `battle_page_contracts`)
draw the same rows the game's list owns, in the same column count, because
Left and Right move by it. Geometry and scrolling are the frontend's; the
original list rects, `scroll` and selection rules are not changed (HIGH).

Since 0.3.5 the adapter's directions depart from the original list on purpose
(owner decision; the original is touch-first and has no such keys). Lists and
grids wrap, a held direction repeats (`MenuKeyRepeat`: nine frames, then every
three), and while a target is chosen Left and Right move over the battlefield
by the actors' drawn positions (`0x63c`, `0x640`): to the nearest column, past
the outer edge to the all-of-a-side row when flags `0x7c50` allow it (bit 8
opponents, bit 2 allies), back with the opposite direction, and past the inner
edge to the other side through the original `targetCursor` switch. `0x7de8 & 4`
(back attack) mirrors left and right. The rows, sentinels (-2, -4, -6) and the
submitted result tuple are the original's; only which row a key reaches
changed (HIGH; `battle_controls_contracts`).
The adapter submits the result tuple that the original list widget produces.
It does not pretend to reproduce Android touch gestures. The top system widget
continues its neutral touch update while confirmation also reaches IsBtlWait.
Holding a key does not repeatedly select commands: the runtime uses key edges.
Delayed menu frames discard that frame's input as before. Item/skill/equipment,
Auto, queued actor switches and remembered targets retain explicit boundaries.

The Windows preview draws localized rows and headings at source geometry with
a desktop font/panel/highlight. It is a presentation adapter, not a claim of
pixel-identical original skins, full HUD, touch controls or audio playback.
Drawing reads native owners and never advances the simulation. Battle stops
now show their actual missing handler instead of the stale player-controls text.

## Live evidence

Original opening confirmations533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200.
At4500 choose Attack;4504 Backspace cancels;4508 choose Attack again;4512 confirms
the real target. The frame counter advances after a completed tick, so menu
construction completes at4485, target setup4501, cancellation4505 and submit4513.
This deliberately records actual input timing: a second enemy action proceeds
during selection. Sol HP63→55, enemy remains43, combat RNG6→12.

At retained4531: Map300/generation9/game4/phase2/formation150; actor0 action10,
step0/depth0/acting1, pendingcount1/slot0; current command1/passcount1/targetmode4/
targethandle6. Main246 completed/gates247, scene257, scheduler132 passes. BSC
cursor108121/instructions1057/pops107.21 members,7 local/33 total events,1 root,
objects31/30, images14/19 survive. Last field source remains4238/common257/
block11/payload406/op50. No new field opcode or BSC packet is being skipped.
The retained action boundary rejects retries without repeating submission.

## Authority and remaining work

[Pins](../reports/battle-controls-fixtures.json) preserve FFOracle0.13.0 commit
35d1207868f7ef3b072d0d529b5b08a56b4bdb96, existing commands.py/auto.py and original
source. Eight fixtures remain byte-identical; no new imports/family promotions.
Native2635/0/1402, field920/0/3085 and separate350 effects are unchanged.
Focused source/model tests do not claim whole ARM menu or whole-action conformance.

Next is ordinary implementation: ChrActionStart/action10, its reached Fusion
eligibility check and presentation/actions, then continue the actual encounter.
Use the existing battle contract. There is no research blocker on the current
route. Save this coherent controls milestone before extending the action subsystem.

One isolated future discrepancy is retained explicitly: frozen auto.py
record_last_command writes member494 before checking Memorandom bit30; original
EndBattleMenu first writes -1 and only copies the command if bit30 is clear.
The smallest Opus question is whether ARM preserves -1 in member494 for
EndBattleMenu(true), configCommandMemory1, actor act-bit30 set. Native execution
stops before that combination mutates state. New Game memory0 and this live
Attack path are unaffected; no disputed expected output was changed.
