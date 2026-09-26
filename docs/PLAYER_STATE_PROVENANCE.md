# Player-state provenance: next battle integration work

Current0.1.19 update: native scenario banks, appearance/triggers and event
dispatch execute map0/event0, then stop at event1/block0's palette service.
No recruitment, party switch, warp or encounter is yet executed; the formation150
roster remains unproven. The member/actor formulas discussed as future research
below are now largely specified in FFOracle; use progression.py and battle/derive.py.
See [FIELD_RUNTIME.md](FIELD_RUNTIME.md) and
[FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md) for current priorities.
The original source traces below remain historical evidence.

Research checkpoint 2026-09-20, updated for version 0.1.18. The native scenario
reader and initial party-array seed now implement the bounded portion documented
in SCENARIO_START.md. The remaining findings are source traces, not proof of the
actual formation150 starting party.
References below use Decomp/Functions/libjniproxy_c.c.

## Party selection

GameClass::GetPartyMemberID (136763) reads:

    GameClass + 0x21428 + activePartyIndex * 0x20 + slot * 4

Active party index is at +0x21424. Each stored party has eight cells; battle
iteration separately uses g_ActivePartyCount. Do not infer that all eight fight.
The assignment of active count to4 at132418 belongs to the FF5/version1 branch,
not evidence for the Dimensions branch's count.

InitGameData (135010) clears three party arrays to -1, sets the active index
from scenario field +0x1a0dc, and seeds party IDs from +0x1a0d4/+0x1a0d8 at
135111-135114. LoadScenarioData (134432, fields near134607) supplies these values.
Following the selected scenario and intervening events remains necessary before
claiming a specific battle roster. Starting character records alone are not enough.

InitBtlPlayerParam (78391) initializes battle player slots. Without formation
overrides (+0x8bb8 null), it gets each party member ID and calls SetBtlPlayerParam
for nonempty slots. With overrides, it first matches existing members, then fills
remaining slots and may change field party membership. Formation150's trailing
override count is zero in current retail data, but the preceding field state is
still required. Do not replace this with the existing enemy-only fixture.

## Member to battle actor

SetBtlPlayerParam (79354) calls SetJobStatus(...,false) and SetMemberStatus, then
copies current HP/MP/status and equips player abilities/model. Member records
have stride0x4c4 and begin at GameClass+0x1a180.

SetMemberStatus (75545) reads at member-relative offsets:

| Member offset | Battle destination | Observation |
| --- | --- | --- |
| +0x114 signed byte | +0x28 | Stored level plus1 |
| +0x1f0 | +0x2c | Maximum HP |
| +0x1f4 | +0x34 | Maximum MP |
| +0x1f8,+0x200,+0x204,+0x208 | +0x3c,+0x40,+0x44,+0x48 | Through CalcParamLimitAdjust |
| +0x1fc | +0x68 | Through CalcParamLimitAdjust |
| +0x20c..+0x220 | +0x4c,+0x54,+0x58,+0x5c,+0x60,+0x64 | Direct derived combat fields |

SetBtlPlayerParam then copies member+0x118 current HP, +0x11c current MP,
+0x120 primary status and +0x134 formation/row field. It sets the low-HP flag
when current HP is at most signed-truncated maximumHP/8. Abilities, model,
palette, status timers and equipment are subsequent dependencies.

FIELD_EVENTS.md now records the native map/event readers and static candidate
route to map300/event5's formation150 request. No direct party mutation occurs
on those local scripts, but common calls and event conditions are unexecuted.
Character6/7 additions occur behind a separate later branch; do not assume them
in the opening roster.

Next implementation target: execute the bounded map0 startup chain from the
recovered scenario seed and recover missing final member-stat stages, then pass a complete member
snapshot into battle initialization. Keep partial-stat probes separate until
those requirements are satisfied. Independent Attack research can proceed using
explicit inputs while this work establishes their real provenance.
