# Field Equipment, 0.1.121

Frozen milestone contract. Existing menu, Items, Magic and story evidence is preserved.

Open the field party menu with Esc, choose Equipment and a member. Up/Down selects
the right hand, left hand, head, body or accessory. Enter opens that part's real
candidate list; Enter equips the chosen item, and Remove returns the old gear to
the shared bag. Esc/Backspace returns through slots and the main menu. Q/E changes
the member while choosing slots, skipping empty party positions. S cycles the
three original sort modes on either slots or candidates.

The screen uses retail item names and descriptions, original equip restrictions,
locks, hand rules, active-bag quantities and thirteen before/after statistics.
Unavailable slots and empty quantities are dimmed. Empty Remove, a full returned
stack and failed equip attempts show a notice and remain navigable. Successful
Remove stays in candidates; equipping an item returns to slots. Optimize and
Remove All are future work and have no placeholder controls in this screen.

`MakeSort` follows occupied bag slots, including duplicate IDs and zero-quantity
slot entries; it does not add a quantity filter. Its three signed-key passes use
the original partition algorithm. Equal keys can stop a partition early, affecting
subsequent dense ranks. A standard library sort does not reproduce this case.
The original fixed table maps hands to Attack / Shields first / Type and armor
to Defense / Magic defense / Type. Candidate commitment still checks quantity.

Comparison temporarily inserts the candidate, clears the opposite hand if needed,
refreshes equipment status, captures thirteen values, restores the original slots
and refreshes again. The first refresh can clamp current HP/MP; native restoration
does not undo that clamp. Displayed Attack uses the original level/strength formula.
The bag is not changed by comparison. Production connects the established real
equipment/passive/knowledge refresh, including the final castable-magic pass.

Manual exchanges use the previously verified equipment inventory owners. A failed
two-hand exchange can have already returned and cleared the opposite hand; that
native side effect is retained. Unequip itself does not check locks; the screen
checks the original selectable-part predicate before opening candidates.

New openings record journal kind7 with separate Equipment capability metadata,
candidate IDs, signed keys, cursor and pending marker in the fingerprint. Kinds4,
5 and6 retain their historical behavior, including 0.1.120 Magic saves. Close and
reopen an older restored menu to enable Equipment. Q/E's low masks are accepted
only on supported member-selection screens, and S's sort bit only in Equipment.
Native MenuClass offsets are not repurposed for capability bookkeeping.

The existing menu reference pin is
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`. The committed equipment model,
contract, format, oracle, tests and vectors are unchanged at inspected Oracle HEAD
`3b798b8beb6b3d5b587182600a2aa6cb926a14e8`; no newer update is adopted.
Gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` and presentation
`c0cc6681b255aace4c8695688b418df374d21897` remain pinned.

The new fixture executes 512 original MakeSort, 512 UnEquip and 512
CalcAfterEquipStatus invocations with zero NULL hits. It checks complete member
and all-three-bag images for removal/preview, visible candidates and final signed
sort keys, thirteen comparison values and ordered temporary/restored slots.
Comparison's two prescribed refresh response images are explicit service inputs;
this fixture does not claim to verify the complete native refresh chain anew.
GetJobData resolves an allocated job record; debug output is a named seam.
Widgets, unused scratch tails, font/GPU pixels and full EquipFunc image parity are
outside the claim. See the native manifest and milestone report in `reports/`.

The live witness starts from the actual Castle Lux field-return checkpoint on
Map 1/generation 14. It grants no items or member state, verifies real gear changes,
exact inventory conservation, active-menu replay, field return and resumed walking.
Separate copied-member checks exercise locks and a full returned stack. Player
slots and the furthest story checkpoint are preserved. Other field screens and
previously unsupported story/actor destinations retain their existing boundaries.
