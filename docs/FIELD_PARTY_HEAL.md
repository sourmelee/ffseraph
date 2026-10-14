# FullHeal and the actual post-battle party — 0.1.85

Opcode `0x13` now executes in the live field VM using the current party side and
the same persistent member images written by EndBattle. It cannot be completed
by the generic service acknowledgement. An absent owner leaves the service and
PC intact. The dispatcher executes it synchronously and continues the same root.

`fieldFullHeal` decodes the already sign-extended character operand: `-1` visits
slots 0–7 in order; other values select the first matching character ID. A null
member is skipped, including a null first match before later duplicate IDs.
Each resolved record receives `status &= 0xffffdf02`; HP 0 is first repaired to
1; absolute HP 9999 and MP 999 then clamp to their signed maximum fields.
No extra lower clamp is introduced. Other member bytes, party membership,
nonparty members, banks, event scratch and wait state are preserved.

Authority is frozen FFOracle 0.13.0 commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`: `ffd/field/party_ops.py:136`,
`docs/formats/events.md:188`, plus original MoveScript lines 125942–125990,
GetMemberPosition 108062, HP helper 123317, MP helper 127311 and current-side
GetPartyMemberData 138254 in `Decomp/Functions/libjniproxy_c.c`. This is source
integration using existing ARM evidence, not new independent reverse engineering.

The 50 frozen field_op FullHeal records independently stub party IDs and member
slots. The adapter preserves that seam: all-slot processing can heal a nonnull
synthetic slot whose ID is -1; a selected null first match does not search again.
Production instead resolves each active-side ID through actual persistent owners.
Tests compare complete member bytes with the expected output projected into the
unchanged original record, and check native selector/bank/scratch/PC behavior.
The fixture's entire raw script frame and pre-seeded scratch are not represented;
all 200 full field_op records remain pending, with these 50 projections reported
separately. Eight grouped tests cover additional ownership and edge cases.

The live New Game reaches `13ff` at frame 5306, Map 300, generation 10, event 6,
block 5, payload 5146. Sol's real battle result is HP 10/MP 21/status 0; FullHeal
produces HP 71/MP 21/status 0 while all other member bytes/records remain intact.
The same rebuilt root advances through the original fade, name entry, dialogue,
actor queues and waits. With the recorded confirmation inputs it retains frame
7870/event 6/block 112/payload 5900: `18030006010101` (party addition).
The lineup remains `[0,-1,-1,-1,-1,-1,-1,-1]`; no pending member is fabricated.

Next is the ordinary party-table implementation described by the same frozen
`party_ops.py` contract. It must preserve active-side slots, member party values
and SetControlMember appearance effects. It is not a new Opus question. Repeat
encounter rearming and broader free-field/UI/audio/save work remain separate.
See [validation and exact pins](../reports/full-heal-0.1.85.md).
