# Starting character data and party dependencies

Version 0.1.4 provides native `startingData` and `startingKnowledge` readers and a CLI inspection mode.
It does not yet create the original prologue party or calculate player HP/MP.

Primary evidence: `Decomp/Functions/libjniproxy_c.c`, GameClass::ReadStartData
at line 135141, SetBtlPlayerParam at 79353, and BattleSceneInit at 61339.
Toolkit reference: `Python/ffd/characters/parser.py`. No Toolkit files changed.

Android chara_set uses a 16-byte little-endian header: version 2, character
section pointer, additional ability section pointer, file size. The supplied
file is 1603 bytes; sections start at 16 and 1060. It contains 21 characters.
Each character has a byte-length source name followed by 41 bytes:

| Body offset | Data |
| --- | --- |
| 0..1 | Raw identity bytes |
| 2 | Job |
| 3 | Raw starting level |
| 4..10 | Seven base attribute bytes |
| 11 | Raw equipment flag |
| 12..21 | Five big-endian equipment words |
| 22 | Raw ability flag |
| 23..34 | Six signed big-endian ability IDs |
| 35..40 | Six appearance bytes |

The original skips source names and obtains displayed names from a separate
localized table. We retain source name bytes without claiming they are display
names. The second section is retained verbatim (543 bytes) and now decoded into
ordered learned lists and their original bit masks. Stat/slot refresh callbacks
are not invoked yet.
The source consumes six initial ability words, despite an ambiguous Toolkit
comment saying 'up to 7'; its actual parser also consumes six.

Character 0 has job 1, raw level 3, equipment {20,0,0,315,0}, and ability 5.
These are starting records, not proof of state at formation 150. ReadStartData
clamps the level index using a game limit and looks up experience; it calls
SetJobStatus and initializes abilities. Field events can then change membership,
equipment, and character state. SetBtlPlayerParam calls SetJobStatus again,
copies member status through SetMemberStatus, and then copies persistent current
HP/MP. It also initializes abilities, models, status palettes, timers and equipment.
Those dependencies must be recovered before turning these records into actors.

Return-mode evidence: BattleSceneInit copies GameClass +0x17608 into battle
+0x8bb0. EndBattle passes that value (with conditional overrides documented in
BATTLE_CLEANUP.md) to ModeChange. GameClass::ModeChange at line 136435 writes the
requested mode +0x17600 and clears byte +0x17604. It does not itself reload a field.
The meaning/producer of +0x17608 still needs tracing; do not assume mode 3 is
always the correct destination.

Verification: 8 new synthetic checks for field layout, signed values and malformed
boundaries; 3 new retail checks. All 21 job/level/equipment/ability tuples were
also compared with Toolkit output during development. Total: 96 passing checks.
Saved native inspection is reports/starting-characters.txt.

Next: recover SetJobStatus/SetMemberStatus
and the opening field's membership changes, then initialize the actual battle
party. Current inspection exits successfully for data decoding only.

## Learned abilities and magic (0.1.4)

ReadStartData lines 135355..135433 reads a byte count followed by pairs of
byte-counted signed BE16 lists. The retail count is 42: 21 character pairs.
The first list writes MEMBER_STATUS +0x9c (16 bytes, IDs below 128); the second
writes +0x5c (32 bytes, IDs below 256). Higher positive IDs are consumed but do
not set bits. Zero is not skipped. Duplicates retain their input order and OR
the same bit. Negative IDs would address outside the intended mask in the
original; this reader rejects them rather than reproducing an invalid write.

The source increments the outer counter by two and checks the count only after
reading both lists. An odd nonzero count therefore still consumes a complete
pair. The member count also limits traversal. These details are tested.

The first list also calls InitMemberAbilitySlot(false) and SetJobStatus(false)
for each accepted ID. Our masks are data reconstruction, not a replacement for
these callbacks. After both sections, the source enables a job flag, recalculates
each member, clears status, and copies calculated max HP/MP into current HP/MP.
That final initialization remains dependent on job and equipment calculations.

Character 8 illustrates why learned and equipped lists must stay separate:
its initial equipped slots are empty, but its learned list contains ability 51.
Character 0's magic list contains ID 0; its meaning is not inferred here.

Ten new synthetic and four retail checks bring the total to 110 passing checks.
The CLI now displays both learned lists alongside the equipped slots.

## Stat calculation evidence for the next implementation

SetJobStatus begins at line 135845. It derives level from experience using a
9-byte-row table at GameClass +0x213f8, then uses job records of stride 0x98 at
+0x4ddd0. HP/MP bases use two-byte values, five remaining stats use a shared
byte base; intermediate arithmetic has eight fractional bits. Job multipliers
live at +0x1d..+0x23, with mastery bonuses and character additions applied before
right-shifting and clamping (HP 9999, MP 999, other stats 255, minimum 1).
SetMemberEquipStatus runs afterward, so those base results are not final HP/MP.

ReadStartData puts seven attribute bytes into MEMBER_STATUS +0x40..+0x4c.
SetJobStatus adds +0x40 to HP and +0x42 to MP; the five remaining shorts feed
the other stats. Thus the Toolkit's dictionary labels starting at STR for the
first of these seven bytes are not suitable evidence for player-stat formulas.
The native reader retains the seven bytes in source order without those labels.
Toolkit files remain unchanged.

SetMemberStatus at line 75545 copies final maxima from MEMBER_STATUS +0x1f0/+0x1f4
and level index +0x114 plus one. It does not calculate them. Required next reads:
level-table loading around 133409, job loading around 133905, and
SetMemberEquipStatus before integrating the resulting player actors.
