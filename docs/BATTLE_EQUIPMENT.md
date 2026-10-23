# Battle equipment (0.1.113)

The Item menu's Equipment header now opens the original two-hand equipment
screen. Select a candidate to apply it immediately; Backspace returns to Items,
then to commands. Back keeps completed swaps, matching BattleMenuEquipChange.
Up from the first candidate row focuses the hand header. Left/Right chooses a
hand, Down returns to candidates, and Enter confirms. This keyboard mapping and
the desktop font/window skin are presentation seams.

## Native rules and owner chain

The list retains bag order, the original odd-index Remove entry, negative blank
cells, minimum two entries and even padding. Availability is rechecked each menu
pass. Locked parts, the other hand's two-handed/grip-able item, job-specific item
masks, equipment-type masks, dual wield and battle-only restrictions use the
original predicates. Job runtime+0x1c is loaded from boot body16 rather than
substituting the job ID. Only the two hands are exposed in battle; the shared
predicate also covers head, body and accessory slots for future field work.

Equip uses the original ordered inventory exchange, including its failure
behavior: a full returned stack refuses the exchange; when the other hand was
already returned before a later failure, it stays empty. The code does not
invent a fully atomic rollback. AddItem retains the native 99 limit, key-item
refusal, slot insertion/removal and arithmetic. The battle caller checks the
stricter battle predicate before calling Equip's field predicate.

Successful swaps run SetMemberEquipStatus with the live passive/knowledge/job
owners, SetMemberStatus, SetBtlEquipParam, SetBtlPlayerAbility, command enable
checks, the Item list rebuild and the equipment list rebuild. The original
battle handler updates these numeric/hand owners; it does not reload the party
sprite or reset its palette. The existing attack/effect path consumes the
updated weapon IDs and hand mask. No turn or RNG draw is manufactured by a swap.
The original equipped-item targeting/memory marker is retained; unsupported
downstream item/magic effect families retain their own guards.

## Authority and verification

FFOracle and FFSmith committed heads are unchanged and clean. No newer model
update was adopted. The existing scoped Item pin
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` contains the equipment reference;
exact Git blobs and SHA-256 values are in
[the upstream review](../reports/upstream-review-0.1.113.json). Gameplay and
presentation pins remain unchanged. Neither sibling is modified.

[The independent native manifest](../reports/battle-equipment-arm.json) pins the
original ARM64 binary, decompile, frozen harness, exporter and new fixture.
1000 predicate profiles check IsEquip in field/battle modes, IsPartEquip and
IsBothHand. 360 Equip profiles compare complete member, count and bag-slot
images, including failures. 100 original battle list profiles verify hand
fallback, candidates, Remove placement/padding and the independently executed
enable pass. All3560 original invocations have zero NULL accesses. The list
constructor is intercepted at the first widget Finalize, after native candidate
construction; the enable pass uses a real allocated empty widget-row owner.
Allocation, lookup/debug hooks and desktop rendering seams are explicit.

Live tests change actual New Game equipment without injecting inventory. Active
equipment saves reconstruct the whole runtime, candidates and keyboard focus.
The real sword20 is removed, re-equipped, then moved from right to left; its
left-hand attack completes its parent command at4600. Three active equipment
save/reload points pass. The completion witness distinguishes incoming hit
reactions from the submitted command.
Drawing remains read-only. The baseline112 executable independently captured
the old header failure at4497/Map300/generation9. Its failed save validates the
complete old tick and partial fingerprint before rebuilding the successful
prefix. The failed and prefix saves open identical equipment screenshots in113.
A checksum-valid altered partial-state fingerprint is rejected. Player saves,
preferences, archived user evidence and prior fixtures are not rewritten.

This completes the equipment swap/return slice of the agreed battle command
batch. Spell/category selection and its downstream magic action remain next.
The separate enemy command branch, throw-item resources, walking Poison and
castle event queries retain their explicit boundaries. See
[the validation report](../reports/battle-equipment-0.1.113.md).
