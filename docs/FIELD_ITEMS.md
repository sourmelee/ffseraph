# Field Items, 0.1.119

Frozen milestone contract. Earlier field-menu and gameplay evidence remains intact.

Esc on an idle field opens the party menu. Items now opens the actual active bag.
Left/Right move one slot; Up/Down move two slots. The two-column list scrolls and
shows localized item names, actual quantities and descriptions. Enter/Space selects;
Esc/Backspace returns. Empty slots and unavailable services give a notice and error
sound while leaving the screen usable.

Field consumables select actual occupied party positions, skipping holes and
wrapping. Original category4 items select the whole party. Confirmation applies
the item's retail spell, with original HP/MP caps, living/KO/stone eligibility,
status set/cure/toggles, revival amounts, full restores and random draws. An item
is consumed once only if its effect succeeds and its consumption flag is set.
An ineffective item stays in the bag. Repeated use stays on the target screen;
the last item retains the original six-frame depletion delay before returning to
the list. Cancel changes neither the bag nor the target. Equipment opens a
read-only description and attribute-bonus view.

The numeric engine also covers max-HP/MP bonus effects and their two original
job-refresh calls. Retail field eligibility still applies: this milestone does
not enable battle-only stat items in the field. Inventory updates use the existing
native-verified AddItem owner, including the active bag and original slot clearing.
Real member equipment/job refresh and menu model allocation are connected in the
runtime. Field actors/events stay suspended until the menu closes.

## Preserved boundaries

Item events, Memory editing, save-point tents/cottages, items requiring the
unowned field restriction provider and other special field services stay visibly
unavailable. Sort, Discard and touch drag/reordering are future work. The field
Equipment and Magic command screens remain unavailable. This milestone claims
the consumable Use flow, not every branch of MenuClass::ItemFunc or native GPU
pixel parity. Keyboard input, opaque frames, font rendering and resource handles
remain desktop presentation seams; integer-only scaling is unchanged.

## Save and replay ownership

New desktop openings record journal kind5, `fieldMenuItems`. Kind4 keeps historical
menu semantics, including unavailable Items attempts. A separate desktop capability and
fingerprint markers distinguish new openings without aliasing native fields. Older full checkpoint fingerprints therefore validate without changing
their inputs or expected results. New119 journals can contain both kinds.
An old save restored inside the original menu gains functional Items after
closing and reopening it. Compatible97-118 saves remain accepted.

The genuine118 Castle Lux return at frame7209/Map1/generation14 has an empty bag.
Its new list checkpoint, empty-slot refusal, active-menu replay, field return
and subsequent mid-step replay are tested without inventory, status, party or RNG
injection. Consumable-use integration tests are explicitly separate prepared
inventories, using actual retail definitions and copied real members. They never
grant items to the live story or enter its input journal.

## Evidence

The original ARM fixture has512 eligibility,512 effect and128 list profiles:
1152 original top-level calls, with zero NULL accesses. Complete eight-member
images, active-bag count/slot images, return values, ordered SE/SE2, job/equipment
refreshes, occupied-position model reloads and random consumption are checked.
Profiles include missing/aliased party positions and fixed effects without a
caster in slot0. SetMemberEquipStatus, SetJobStatus, allocation/model-clock
services, sound reservations and raw GetRand are explicit isolated seams;
production connects the existing real providers. No full MenuFunc image parity
is inferred from these leaf-routine tests.

All15 retail field-usable consumables run through the full menu flow in separate
test inventories: target navigation/cancellation, one-item depletion, independent
bags, HP/MP recovery, cures, revival and party restore. Full-target no-effect,
equipment details and refused Memory selection are also covered.

See `reports/field-items-fixtures.json` for exact commits, source/blob/fixture
hashes, validation and preserved artifacts. The field-use reference files are
identical at menu pinb17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b and inspected
Oracle head3b798b8beb6b3d5b587182600a2aa6cb926a14e8. Gameplay35d1207 and
presentationc0cc668 pins are unchanged. FFOracle and FFSmith remain untouched.
