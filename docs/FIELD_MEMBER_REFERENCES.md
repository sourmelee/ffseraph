# Persistent member and item references

Implemented in 0.1.91 against gameplay 0.13.0 commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`. Presentation remains 0.19.0 commit
`c0cc6681b255aace4c8695688b418df374d21897`.

Target 4 borrows the persistent `MemberStatusImage` records initialized by New
Game and later updated by battle, FullHeal and party services. It does not read
field actor slots. Type 0 reads the signed identity byte or original zero;
type 1 reads current job, signed job level/AP; type 2 reads signed level byte + 1
or the original 32-bit status words. Type 3 reads signed magic halfwords, type 4
the five signed equipment slots, type 5 shared/personal ability bits, type 6
active party position or the +0x134 word, and type 7 the five +0x58 flag bits.
Party scans return the first match or -1. Shared ability success short-circuits
the personal read; abilities above 127 return false without requiring an owner.

Target 7's record branches borrow existing loaded `BattleItemImage` records.
They preserve item identity/zero, byte fields, unsigned-word bit patterns,
signed halfwords, ignored-index branches and invalid-parameter diagnostics.
The previously verified type-3 stock implementation still uses the real active
inventory bag. This milestone changes neither stock expectations nor quantities.

Invalid member/type/index branches produce the original zero and diagnostic.
An absent persistent owner remains unsupported. New Game initializes 21 member
records; the remaining valid native IDs are not synthesized as empty records.
Negative ability indices and magic addresses outside the owned 0x4c4-byte image
remain unsupported because the binary aliases other GameClass memory there.
Magic indices whose addresses remain inside that image preserve the original
alias behavior, including negative indices. Invalid item IDs are refused before
attempting a null record read. These are deliberate ownership boundaries.

All reads preserve member/item/party/ability images and consume no RNG. Bank
copies and map selection retain the borrowed providers. No generic service
acknowledgment, item mutation, learning/progression operation or new menu is added.

The live common-281 comparison reads member 0 equipment slot 4 and item 393's
identity, follows the actual equipment loop through work31=7, and returns into
common 262 and common 267. Both routes next retain common 267/block 32/payload
7882, opcode 0x3d, querying target 11/type 4/index 4: GetSceneEffectActive.
Their frames remain 7852/8212 because the new stop is in the same event pass.
The original pending view/fade tail remains deferred.

Validation uses 768 separate original ARM records, plus 51 member records from
the existing evref transport and 51 item records from the existing subref
transport. These compare unchanged expectations, diagnostics and applicable
lookup/pass/null behavior; the full mixed families remain pending. Existing
registered conformance counts and all original fixture bytes remain unchanged.
See [validation](../reports/member-references-0.1.91.md) and
[input hashes](../reports/member-reference-fixtures.json).
