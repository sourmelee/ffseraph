# Player commands in the real opening —0.1.81

## Authority and scope

Frozen FFOracle0.13.0 commit35d1207868f7ef3b072d0d529b5b08a56b4bdb96:
`action.py` ChrActionStart/CheckInvokeFusion/Backup, existing commands/physical/
scheduler models, and original source. The existing battle-core contract assigns
these routines to native implementation. No newer sibling model/vector intake,
new ARM execution or whole-action-family promotion is claimed.

[Pinned functions, model/fixture SHA-256s and retail inputs](../reports/battle-player-action-fixtures.json).
Original source includes ChrActionStart87744, CheckInvokeFusion85514,
LoadFusionData134357, IsMagicLearn138681, IsBothHand168523 and MovePos72754.

## Native implementation

`battle_fusion` owns the actual boot section7 table separately from battle actor
lifetime. BE signed count and nine-byte records decode into ordered recipes.
An absent loader is distinct from a proven empty table. CheckInvokeFusion excludes
side1/null member/member+bc bit1, then resolves learned ownership through signed
member+30. Shared/personal knowledge and lazy linked-spell traversal precede each
random draw. Every unlearned recipe draws Rand256 before chance/component tests,
including zero-rate and irrelevant recipes. Original command eligibility and
castable spell/Silence/Toad rules determine the partner and result. A positive
match returns recipe identity; original learning/presentation remains a retained
boundary in the parent. No learned flag is fabricated. Out-of-owner negative
knowledge aliases or malformed/cyclic data retain explicit boundaries.

`battleIsBothHand` uses the exact direct MEMBER_STATUS index supplied by
CheckClitical (actor+4), not a substituted actor member handle. Valid hands0/1
read equipment4e/50, item flags26 and member12c bit1. No RNG occurs in the query.
The existing ARM-correct critical guard and physical formulas remain intact.

ChrActionStart now preserves the original step/fallthrough structure:

| Step | Native work |
| --- | --- |
| 0 | Clear hands174/178; equipment break-limit; enemy rows; phase/control/status gate; real Fusion eligibility. |
| 1 | Forward movement for command flag0/actor62c. Party x=slot*12+376, or+400 for result bit15; enemy base position otherwise. Set movement wait4. |
| 2 | Current pass spell, optional localized command message; exact blocked-command wait/step202 behavior. |
| 3 | Command flags12/13/14/15/6 map to action masks; bank1 script or child play action; save parent100/202 at the old record offset. |
| 100 | Increment pass; queued command/type restore; next pass300, otherwise fall through200. |
| 300/301 | Apply request when not script-held, then original ability/living-side/control checks before another pass. |
| 200/201 | Backup eligibility/descending ally order/first-sequence restore; apply and effect wait before epilogue. |
| 202/203 | Focus and expiring Confuse cleanup, Backup allies home, self home wait, original command/stack/ATB/pose epilogue. |

Backup retains allies' existing action ownership, pass target/mode and first
attack command search, uses command1 at50 percent, and marks result bit27. These
branches have focused source-contract coverage; this encounter does not fabricate
extra allies to exercise them in the story.

Forward movement uses the existing real object/controller. MovePos(-1,-1)
derives duration from truncated x delta/12, honors off-field flag400, preserves
the negative completion-pose sentinel, and keeps the manager's cache-before-move
and one-later-tick completion behavior. Return/Backup use existing MoveBasePos.
No scene replacement or new actor is constructed.

## Exact live proof

Same real opening confirmations through4200, then Attack4500, cancel4504,
Attack4508 and target4512. Existing controls test now ends at the completed4531
prefix; it no longer expects the removed action10 boundary. Its gate/scene counts
exclude the former failing call. The new player-action test owns the continuation.

At4531: Map300/generation9/game4/phase2/formation150, HP55/43, RNG12. Sol's
member+bc=1 and learned owner0 prove Fusion is enabled. Actual table50 includes
49 unlearned results: RNG61 at4532. Forward x400→388→376, moving through4533,
cleared4534. Parent100/child1 installed4536; pending-14 at4537/RNG64, HP still43.
Original motion/effects/reaction/number/apply then return-home finish4564 with
HP55/29, x400, inactive actor0/depth-1. No direct command-selection damage.

With no later player commands, native combat continues. Formation monitor F0
at BSC108119 requests phase6 and returns at108121. Retain5285/Map300 before
BattleScaduleEnd, HP10/23/RNG144, flags7dec=0x200. This is a script-controlled
ending request, not victory. Both actors have completed their action stacks.
Full counters/owners and reproducible validation are in the [report](../reports/battle-player-action-0.1.81.md).

## Remaining work

Next is BattleScaduleEnd followed by BattleScene/EndBattle writeback/release and
the verified field reload contract. No original event script may survive battle
return. Current authority covers the path; no new Opus question is required.

Positive Fusion learning/effects, item/skill/Change/Auto, remembered-target and
queued-owner branches, persistent wait-effect release, wider statuses/reactions,
original HUD/touch/audio and other action handlers remain unsupported where not
previously implemented. Attack is usable; this milestone does not claim a complete
encounter, full battle rendering parity or a complete playable game.
