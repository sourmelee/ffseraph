# Battle equipment validation — 0.1.113

Started with a clean tree at `d0ed7a3d040bc1fe3f1f1bec88faaf7e2c387e1a`.
The agreed battle command batch continues with equipment swapping and return.
Change and Focus remain supported; spell/category selection is the next slice.

## Result and native scope

Item → Equipment now opens the two-hand screen, builds the native eligible bag
list, applies a selected swap or Remove, updates member/actor/command ownership,
and returns through Items to battle commands. Back retains already applied
changes, as the original does. The original inventory exchange order and its
partial failure behavior are preserved. Field and battle predicates differ for
two-handed/dual-wield combinations; the battle caller checks its stricter rule
before calling Equip. Job equipment class comes from boot body16/runtime+0x1c.
The original battle handler updates numbers and hand parameters rather than
reloading the sprite or palette. Attack motion/effect consumers reuse those
updated hand/weapon owners.

The desktop adapter uses the original hand/header/list regions and the existing
window skin. Up from the first row focuses the hand selector, Left/Right changes
hands, Down returns to candidates, Enter selects and Backspace returns to Items.
Font, raster, keyboard and widget allocation remain explicit display seams.
Equipped-item targeting/memory still uses the original marker; downstream magic
and item effect families are not promoted by opening this screen.

## Independent original executable evidence

[Native manifest](battle-equipment-arm.json), [fixture](../tests/fixtures/battle_equipment_arm.txt),
[exporter](../tools/export_battle_equipment_arm.py):

- 1000 predicate profiles, each executing IsEquip, IsPartEquip and IsBothHand:
  field/battle modes, type/job masks, locks, grip, two-handed items, dual wield,
  all five equipment parts and invalid item/part ranges where the original guards.
- 360 original Equip profiles compare full member, count and bag-slot images,
  plus success/refusal and bag-full results.40 succeed; the remaining profiles
  preserve the native refusal/failure image rather than expecting a swap.
- 100 original StartBattleMenuEquipChange list prefixes compare selected-hand
  fallback, ordered candidates, odd-index Remove, gaps and padding. Each also
  executes the original CheckBattleMenuSkill availability pass independently.

3560 original invocations, zero NULL accesses. The original list constructor
stops at its first MenuWidget::Finalize, after candidate construction; the
availability pass uses an allocated empty widget-row owner. GetJobData resolves
the allocated job record and debug calls are recorded. No GPU/widget allocation
equivalence is claimed. Original executable, decompile and frozen harness hashes
are unchanged and pinned; no original expected output was edited.

## Live flow, saves and display

The real New Game bag starts empty. The test removes Sol's actual Short Sword20,
checks its returned quantity/slot, bare-hand parameters and reduced attack, then
re-equips it and checks the complete original bag and derived-number round trip.
It switches to the empty left hand, returns through Items while keeping the
committed removal, and later moves that same real sword from right to left.
No item or quantity is injected. Three active equipment saves reconstruct the
entire runtime, list and keyboard focus. Drawing preserves the fingerprint.
The subsequent actual Attack submits at4537 and completes at4600 with hand1,
weapon20 and mask2. Its completion witness waits for the actual parent command,
excluding a preceding incoming-hit reaction. Equipment choices draw no RNG.
See [final affected-check detail](battle-equipment-affected-detail.log).

Before rebuilding, the unchanged112 executable captured the exact old header
stop at4497/Map300/generation9: partial state14113290117284214574,
successful prefix5045546879362958117, assets12678790212838797241,
desktop glyph layout3088041598417776957, seed1397051969.
The [failed checkpoint](battle-equipment-stop-112.ffs) verifies its complete
old failed tick before prefix reconstruction; the
[preceding checkpoint](battle-equipment-before-112.ffs) verifies normally.
Both then open equipment at4505 with identical screenshots, SHA-256
`345baf4f5962574798b6ded2ab01d411883e7d15e4511b9585f97f664f65c59d`.
The Remove snapshot shows the empty right hand and the sword in its real bag.
All three final views were visually inspected. A checksum-valid altered partial
fingerprint is rejected with `Save could not reproduce its checkpoint`.
Original player saves, preferences and archived user evidence are untouched.
113 accepts verified97–112 checkpoints with compatible assets and text layout.

## Regression and limits

All120 CTest targets pass in the full sweep (404.78s). After strengthening the
left-hand completion witness and retaining the exact old unowned submenu guard,
all six affected equipment/Item/member/Change/Focus checks pass again (43.91s).
The initial live test requested the intentionally guarded arena-only render
entry; it now uses the existing read-only inspection mode. An extra hand test
initially mistook a hit reaction for the submitted command; the final assertion
requires the command and its weapon. These were test-harness corrections, not
runtime stops bypassed. Initial diagnostic logs remain archived separately.

The full sweep covers random encounter entry, physical attacks, disappearance,
EXP/results/field return, frozen native fixtures, saves, automatic capture and
the actual Windows title frontend. No new full-game coverage percentage is
inferred. Spell/category lists, the separate enemy scriptPC4188/opcode101
branch, throw-item resources, walking Poison and castle event queries remain
guarded. Isolated menu callers without equipment services retain their previous
unsupported outputs.

FFOracle `3b798b8beb6b3d5b587182600a2aa6cb926a14e8` and FFSmith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` are still clean and unchanged.
No newer committed updates exist since112 and no model update is adopted.
The existing scoped Item pin also contains the studied equipment reference;
[exact source/fixture Git blobs and hashes](upstream-review-0.1.113.json) are
recorded. Gameplay/presentation pins stay unchanged. This is one verified local
milestone; nothing is pushed. [GitHub Desktop description](commit-0.1.113.txt).
