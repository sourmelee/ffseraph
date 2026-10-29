# Smash and Piercing Blast — 0.1.146

Started clean at `b3d5cc0f37d8770c3de5e0d9e738d0adbd63245c`.
The user selected this batch. No newer upstream commit or update is adopted.
All binary, source, retail record, private harness and fixture hashes are
pinned in the accompanying manifest and metadata.

Piercing Blast (retail magic 161, F-Ability category 16, base 18 MP) executes
bank 1/script 161, record [121859,121903), entry 121867. TARGET FB resolves the
original chosen target. ATTACK sub-operation 3 invokes direct magic 161 at
power 100, without a second payment. Its retail HP/damage/formula fields are
1/1/1, base power 43: the existing strength-based spell calculation applies,
rather than an ordinary weapon or intelligence-based approximation. It raises
the actor draw order to 7, plays motion EFD 1:42, waits eight frames, rotates
the hit target palette with color 17, waits for effects, restores target
palettes and native actor draw order, then yields through F5/F6 and ends.

Smash (magic 164, category 16, base 10 MP) executes bank 1/script 164, record
[122125,122163), entry 122133. After TARGET FB it installs impact override
kind 0/entry 31/variant 0 (runtime EFD bank 1), sets attack power 175, and
requests command 1 as a real weapon-action child of the pending parent.
The exact reversed group fade is color 0, strength 128, duration 3. After
three ticks it restores target palettes, waits for effects, resets power
to 100, clears only the active override byte, and ends. Stale override
parameter words remain, as in the original. There is no synthetic F5/F6
in Smash's record: the existing physical child owns damage/apply scheduling.

The new family predicate is separate from all earlier spell predicates.
Only exact 161/164 retail dependency shapes and live bank 1/mode 4 record
ranges are admitted. The direct service accepts only magic 161 here; the
earlier Thunder Slash and Mega Raise services remain unchanged. Original
hit, target resolution/reflection, source attribution, damage, HP clamp and
weapon owners are reused. Unknown scripts, ATTACK sub-operations, party
commands/default targets, field use, Runic/refunds and Auto-battle stay bounded.

ACTOR_ORDER opcode 0xE6 writes the existing selected model's object priority.
Operand 255 restores party actor index+2 when the original side is zero and
the index is below the active party partition; other actors restore priority
1. Invalid selected slots are native no-ops. Actual models/objects are
preflighted before mutation. Quarter-turn facing, non-unit scale, per-part
rotation and other earlier render guards are untouched. The existing stable
priority sort draws the new order. A scoped script-161 fingerprint tag hashes
all 13 model priorities only while that script frame owns them. Old profiles
keep their historical fingerprint bytes. Restored priority enters live
assertions; changing active order changes the new checkpoint fingerprint.

Independent original ARM fixtures cover 4,384 top-level calls, zero NULL
accesses and byte-identical regeneration of all three fixture/manifest pairs:
896 direct-attack/impact/power/child-action/order cases; 704 cost/casting cases;
and 96 palette profiles spanning 4,800 complete controller/texture frames.
Whole normalized battle images, RNG use and ordered services compare where
applicable. Every one of 13 original object-priority words compares for 256
order packets, including invalid selected slots, mirror partitions, explicit
orders and default restoration. Native packet tests use small yielding
programs with actual original-layout objects. Casting records the original
external StartBattleScript request; complete live input proves stack entry
and scheduler continuation separately. Debug _sprintf remains an observed
seam. Palette fixtures resolve allocated textures through GetTexture while
all group selection, event arithmetic and frames run natively. Isolated
zero-texture models retain a valid animation payload for the existing C++
ownership preflight. No synthetic external service is called a full live or
original GPU proof.

Before implementation, the unchanged 145 library, 113 headers and unchanged
frozen 145 helper independently captured Piercing Blast at frame 7663 and
Smash at 7644, both before payment with 111 MP. Six source/before/stop files
are archived with exact library/header/driver hashes. Whole failed states
verify before successful prefix reconstruction; altered state rejects.
Real input completes Piercing Blast at frame 7849, spending 111→93 MP and
12 script packets; draw order goes to 7 and restores to 2. Smash completes
at 7706, spending 111→101 MP and 11 script packets, with the actual physical
child and impact override. Both routes reduce real target HP, then complete
results and controllable field return at frames 8032 and 7911. All 602 battle
continuation frames render without a field fallback. No HP/status/RNG/stock
injection or actual save-slot write supplies these live outcomes.

Every saved checkpoint is read/checksummed, and every distinct complete
input journal fully replays. Only identical entire files are deduplicated.
Two isolated retail EFD probes run every active frame: 1:42 for 135 frames,
and 1:31 for 16. Both render pixels, issue the existing sound requests and
return object, animation and controller counts to baseline. Six inspected
captures cover Piercing Blast, target palette, Smash weapon child/impact,
results and field return. Original GPU/filtering parity is not claimed;
integer viewport scaling and nearest sampling remain unchanged.

Initial test setup used contradictory actor identities in some order cases,
and a zero-texture static model without the existing payload owner. Those
synthetic setups were corrected to satisfy established ownership rules;
the runtime guards were preserved. No earlier expected output was edited.

All 2,451 earlier artifacts and 37 manifests preserve working/raw Git bytes.
All four real saves stay unchanged, including normal Slot 3 (frame 13360,
Map 1/generation 19) and the level-30 Sol/Nacht lab in Slot 4, World Map
catalog-only. Exact gameplay/presentation/menu pins remain unchanged. FFOracle
f2b061fcabb7b15fe212040406983e415ed1e5f7 and Smith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc remain read-only. Newer committed
field presentation and Memorandom work stay review-only; no dirty worktree
is imported and no upstream update is adopted. Final hashes and validation
counts are in the milestone report and manifest.

## Final verification

All 243 Release CTest targets pass (2641.33s, eight workers), including
the complete older replay suite and new native/effect/live checks. All 17
saved files are read/checksummed; all 16 distinct complete journals replay.
All 602 continuation battle frames render, including motion and results.
Original ARM evidence compares 4,384 calls, zero NULL hits, with byte-identical
fixture/manifest regeneration. Two complete retail effect probes and six
canonical inspected captures pass, plus a later Piercing motion inspection.
The 211-spell survey has 66 admitted IDs and 145 explicit family boundaries,
with 111 actual menu entries.

Gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`, presentation
`c0cc6681b255aace4c8695688b418df374d21897`, menu
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`, reviewed Oracle 0.32.0
`f2b061fcabb7b15fe212040406983e415ed1e5f7` and Smith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` remain pinned.
The initial native comparison failure is retained as setup diagnostics;
the final independently regenerated inputs use valid actor identities and
owned zero-texture models. Existing runtime guards and all earlier expected
outputs remain unchanged. No dirty-tree import, sibling write or push occurs.

Next choices: Boost Jump, separately pinned field presentation/story, or
Memorandom. User chooses before implementation.
