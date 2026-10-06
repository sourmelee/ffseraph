# Passive reconstruction (0.1.9)

Current0.1.59: reuse this native code in [real member derivation](BATTLE_MEMBERS.md).
60 FFOracle passive/command/castable records and30 innate records now genuinely
pass;24 numeric equipment images cover the eighth stat mask and final totals.
Actual New Game owns its learned state and six cells. Battle actors remain
uninitialized; no whole-InitBtl claim.

Historical0.1.19 reconciliation: retain these bounded native contracts, but use
FFOracle progression.py and battle/derive.py for the recovered complete passive,
member and battle-actor pipeline. Old unrecovered-field/next-step notes below
describe this historical probe, not the current upstream knowledge frontier.
See [FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md).

Native code now reads 113 passive definitions and implements two isolated
stages: selected-list updates and numeric stat bonuses. Full passive application
is still incomplete. The CLI reads the definitions but does not feed guessed
passive lists into its stat probes.

Primary evidence in Decomp/Functions/libjniproxy_c.c:
LoadPassiveAbility 134215, AddPassiveAbility 140517,
SetMemberEquipStatus 138748. Definitions have two byte-length strings followed
by 24 body bytes in boot section +0x0c..+0x10.

Relevant body fields: [1] stat mask, [2] flat bonus, [3] percentage,
[4] replacement category, [5] category priority, [6] command association,
[7..8] signed BE16 rank. Raw bodies retain the remaining fields.

Selection follows source order. IDs below one are ignored. Without a command
association an entry may stack, including duplicates, up to 128 entries.
Command-associated exact duplicates return immediately. A matching command
replaces the old entry only for higher signed rank, but both outcomes continue
to the incoming effect stage. A category upgrade can replace multiple entries;
it is not a general set-deduplication operation. Tests preserve these details.

selectPassive returns whether the caller should continue applying incoming
effects. The new addPassive wrapper consumes that decision and applies recovered
flags, modifiers and command masks using explicit context, described below.

The numeric stage uses the final selected list. Each targeted stat gets the
flat bonus plus, for nonzero percentage, max(1, base * percentage /100).
Every percentage uses the same saved base snapshot, not a compounded subtotal.
Arithmetic wraps at 32 bits. Caps are applied later in the original routine.
The eighth mask bit targets a field outside the recovered seven-stat model;
the primitive stops explicitly for it. Retail passive 6 adds 20% strength:
12 becomes 14 under the isolated numeric test.

Validation: 15 new synthetic and 2 retail checks; 154 total pass. Source-code
reconstruction and retail table checks are not original-runtime equivalence tests.

## Effect application added in 0.1.8

addPassive combines selection with incoming effect application. It ORs body
9..12 into member +0x128, signed BE16 body 13..14 and 15..16 into +0x124/+0x12c,
and byte 17 into +0x130. Signed extension of the two words is deliberate.
Body 18/19 and 20/21 are type/value pairs: type zero is ignored; types 26 and
27 take a maximum; other supported types add with 32-bit wrapping. The recovered
modifier block has 32 words at +0x138..+0x1b4; larger indices stop explicitly.

For command-linked passives, the command's category mask routes the incoming
16-bit rank into 20 member command-level words by OR. Then learned IDs 3..127
from either shared or member masks contribute their ranks when command and
body[0] match, except candidates with body[17] bit 2. Incoming self is skipped.
The source's command-record copy is from/to the same command index on this
matching branch; the native implementation needs no duplicate storage copy.

Command masks load directly from original command records: boot +0x10..+0x14,
two names, 25-byte body, BE32 body+13 to runtime +0x20. This does not reconstruct
other command fields or command execution. Missing required command masks stop
the operation. Unsupported operations leave the supplied state unchanged.

The wrapper preserves the distinction between selected-list changes and incoming
effects: weaker same-command entries can still contribute effects. It does not
recalculate modifiers from the final list. Stat percentage bonuses, by contrast,
use that final list in the separate numeric stage, matching the original order.

13 synthetic plus 1 retail test added; all 168 checks pass. Tests cover flag
extension, both modifier modes, missing context, atomic rejection, shared/member
rank union, exclusions, duplicate suppression and native command decoding.

## Candidate collection added in 0.1.9

collectPassives reconstructs SetMemberPassiveAbility's source traversal from
explicit snapshots: baseline ID 1, job list, equipped ability slots, five item
slots, then qualifying passive definitions in ascending ID order. Initial job
flags seed member +0x128. Each candidate passes through addPassive, preserving
original duplicate/replacement behavior. Empty item slots skip; repeated items
can contribute repeated effects. Item-provided ability ID is body[6].

Magic-derived candidates require passive body[17] bit 0 and a nonzero command.
The first learned spell matching the command category mask adds the candidate
once. Category shift uses the original five-bit mask. magicCategories reads
512 original magic records (54-byte bodies), exposing body[0] as the category.

Important dependency discovered at IsMagicLearn, c:138681: shared/member learned
bits are sufficient for true, but absence of both is not sufficient for false.
For categories 1..13, a linked-spell table can recursively establish knowledge.
Thus the collection API requires explicit resolved IsMagicLearn results, not raw
learned bits. Missing or mismatched results stop magic-derived collection.
The linked-spell table loader is assigned near c:132956 at GameClass +0x4de68;
recover it next, including cycle handling for malformed data.

12 synthetic and 1 retail check added; all 181 checks pass. They cover exact
collection order, repeated item contributions, slot sentinels, magic matching,
single-add behavior and missing-knowledge boundaries. Actual job/equipped-slot
initialization and linked spell resolution remain pending. CLI probes still
omit passives until those snapshots can come from original game state.
