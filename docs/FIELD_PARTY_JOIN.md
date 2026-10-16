# Party mutation and live Diana/Glaive joins — 0.1.86

Opcode 0x18 borrows the active side's existing eight slots, persistent member
records and control-appearance callback. The live post-battle root executes both
original additions at frame 7870: Diana/member 6 goes to slot 1 with value 1;
Glaive/member 7 goes to slot 3 with value 0. Sol/member 0 stays in control.
No actor or persistent member is fabricated for the fixture or story.

## Original mutation order

The seven-byte packet has flags, an indirect mask and four unsigned-byte operands.
Mask bits resolve character/on/value/slot through bank 2 as signed 32-bit values.
Clear all ten script-work words, then store the four resolved operands unchanged.
If flag 1 is absent, retain the selected member's +0x134 value; out-of-range
character IDs produce the original diagnostic and value zero.

Flag 2 selects the explicit slot. Without flag 4, an occupied slot falls back to
the first empty slot. Otherwise choose the character's existing slot, or the first
empty slot. Explicit slots outside 0–7 remain unsupported, matching the frozen
contract's refusal to model out-of-table reads. On=0 removes the first match;
any other on value adds. An existing character vetoes addition even with force.

SetPartyMember writes the table and the member value (+0x134). It calls
SetControlMember(first occupied slot) only when the modified slot is at or before
that first slot; an empty party uses control position zero. Both actual joins are
behind Sol, so his image and animation owners stay intact. The shared production
control refresh retains original image/palette/animation fields and guards both
image and animation work when actor flag 0x8000 is set.

PartyMemberAway then runs even after a no-op. If any current-party member has
status bits 0xc0, clear those bits on every current-party member and repair HP 0
to 1. Otherwise HP 0 remains unchanged. Inactive sides and nonparty records survive.
Finally, observed party appearance (observer bit 0x10) refreshes before PC advance.
This does not implement the still-pending member appearance condition evaluator;
if needed, it raises an explicit boundary instead of being silently bypassed.

The live host latches Unsupported and refuses to retry partial work. A failing
appearance refresh retains the already-applied mutation at the current opcode,
without rollback. Incoming member ownership is resolved before the table write,
so an unavailable owner cannot become a duplicate no-op on retry. Null fixture
member pointers remain distinct from absent production ownership.

## Authority and evidence

Gameplay authority remains FFOracle 0.13.0 commit
35d1207868f7ef3b072d0d529b5b08a56b4bdb96. Frozen party_ops.py lines 189–281,
original MoveScript 126026, SetPartyMember 108000, PartyMemberAway 108161 and
SetControlMember 108253 supply the implementation. MoveEventScript 125332 and
IsUpdateEventAppear 123848 establish post-mutation/pre-PC observer refresh.
No new ARM research or FFSmith battle approximation is involved.

The separately imported field_party file preserves all 200 expected records.
The native replay compares all seven expected fields of its 113 opcode-0x18
records: both tables, all members, entry list, ten scratch words, ordered hooks,
diagnostics and null count. It also checks unrelated member bytes and bank state.
The remaining 56 opcode-0x17 and 31 opcode-0x14 records stay pending. These records
do not contain a raw-frame output; no raw-frame comparison is claimed.
Ten grouped native tests cover additional ownership, slot/value/duplicate,
condition repair, dispatch, scratch, truncation and appearance-order behavior.
Full field_op and all 150 whole-action vectors remain pending.

See [validation](../reports/party-join-0.1.86.md),
[new intake pins](../reports/party-join-intake.json) and the unchanged
[82-file prior input manifest](../reports/field-return-fixtures.json).
