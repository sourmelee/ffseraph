# Persistent member-name substitution

Current0.1.52. `fieldNameText` ports the member-name branch of original
StrParseMessageOneLine141706, StrParseWords145132, StrGetTagEnd145184,
StrParseRegular144695, StrRegularToType144727 and StrGetRegularName144880.
Original GetMessageData/GetMessageNameData108473/108498 parse both body and
speaker before layout. Name-entry prompts also use this parser, retaining their
verified parse/reset/backup order.

`<chaN>` reads the current persistent member status name (+0x1a180+N*0x4c4).
It does not use the localized default or a cached copy. Original ATOI accepts
empty, signed, whitespace and partial numeric suffixes. Nested words resolve the
prefix plus first nested result, discarding the suffix before the outer close;
replacement names are not recursively parsed. Original regular-type priority
(tmp/cha/par/ite/job/abc/abp/mag/blv/bsv/usv/usm) is retained. Providers other than
cha, invalid owned indices, malformed tags and signed-index overflow refuse
explicitly. This is not full regular-name or non-ASCII font conformance.

192 original ARM cases execute all six parser/lookup functions and MATH helpers,
with exact member status data and clean NULL guards. Allocation, C-string
operations, concatenation and memory-list markers are prescribed seams. Outputs
and all member records are checked; the hex transport preserves every text byte.
One separate grouped case covers custom names, fresh ownership, substitution
before wrapping and unsupported transactions.193 focused cases pass; no portable
field family is promoted by these isolated checks.

Actual message63 commits on4056 with body "Always with your head in the clouds,
Sol!" and speaker "???". Input4200 closes it. The real event calls common257,
retaining4238/Map300/common257/block1/payload240/opcode03, packet
0305000000000a00000000000100000001. Target5/type1/index1 requests the player's
X coordinate through GetReferenceParty. Frozen field_subref already specifies
this next implementation. No battle, synthetic scene or new Opus question.

[Validation](../reports/name-text-0.1.52.md),
[exact fixture hashes](../reports/name-text-fixtures.json).
