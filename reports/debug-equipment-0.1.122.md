# Debug lab and automatic Equipment, 0.1.122

Started clean at `c566341efceec484046cc838c39183c440a05f8b`. The user continued
the equipment work and requested a separate fully stocked Sol/Nacht test save
before returning to the normal story. Level30 and a catalog-only World Map
exception were explicitly selected. Existing occupied Slots1–3 were not replaced.

## Prepared data and isolation

Slot4 contains Sol0 and Nacht4 at level30 with full initial HP1010/MP111, normal
identity/handedness, mastered compatible jobs and the native six-cell loadout
26/-1/36/-1/46/-1 (White8/Black8/Summon8). All112 nonzero ability records are
learned; helper/debug/guest entries are not forced active. Each hero has13
compatible mastered jobs, respecting original Light/Dark side bytes. Freelancer
uses availability flag2 rather than AP flag1; its mastery20 special case adds two
cells to the original four. The initial failed capacity check caught that setup
error; no native cell limit was increased to make the profile fit.

The player-spell grant is162 named category1–15 records below256 plus49 real
Fusion outputs. It excludes sentinel, blanks, enemy, item-trigger and debug spell
records. Knowledge, castability and actual execution support are distinct.
The lab stocks496 ordinary records with90 gear/other-item or99 type0 quantities.
This leaves native return capacity. All499 named records remain in the catalog;
417/418/419 are inspection-only. Original diagnostic item records remain visible.

Primary boot names are used for ownership, since31 named items lack an English
system-message name. Debug-only Item #ID/Spell #ID labels keep those entries
identifiable without altering ordinary menus or original data records.

Story flags, wallets, map, event roots, NPC registry, RNG and other members are
preserved by preparation. Personal knowledge avoids shared-bank pollution.
The active party becomes0/4/empty… and the real control-member callback binds Sol.
The profile is an explicit desktop journal action, not native campaign progress.

## World Map boundary found by broad stock

The first all-item trial reached event280/block9/payload18765, opcode0xa0,
packet `a0010101e9014c0006006000280001`. Immutable common map10000 script checks
ordinary World Map418 before creating a bank1/message489 button at332,6,96,40.
Excluding native-rejected type25 keys alone did not prevent it. The precise
condition was traced and the user selected catalog-only ownership for418.
The parser still rejects unsupported AddScriptButton; no packet is skipped or
claimed implemented. A later button milestone needs real slot allocation,
visibility/state inheritance, click references and lifecycle, plus its target UI.

## Save behavior

New kind8 records deterministic profile preparation; kind9 enables automatic
Equipment, leaving historical kinds4–7 unchanged. Debug marker and learned-job
metadata are fingerprinted only for debug state. Compatible97–121 checkpoints
remain accepted. The new GUI checkpoint has layout3088041598417776957 and embeds
its entire verified input prefix. It does not need Slot3 after creation. Legacy
creation copies the replay-upgraded successful journal, not a stale failed suffix.

The four-slot UI labels Slot4 Debug Sol / Nacht. Debug sessions cannot write1–3;
ordinary sessions cannot write4. Metadata checks the profile/slot match. Tests
load the actual GUI fixture, refuse normal overwrite, save/reload4 exactly, then
load an ordinary file and verify debug grants disappear. All filesystem probes
use isolated test folders. Installation uses exclusive creation of real Slot4.

The lab source is a verified copy of the earlier actual GUI Slot3 at6348/Map1/
gen13. During this work the real normal Slot3 advanced to11664/Map1/gen15,
SHA2295a897ba77d92ebf6ee08e06c1256e04591f4c0992ca4e1ac7194eba7e9df7,
state9299505771368843700, without a debug action. That newer file is retained and
a copied snapshot fully replays/renders. Slots1/2 keep their initial exact hashes;
installation leaves every currently observed normal file untouched. The frozen
Castle Lux gen14 route is also preserved. Use the newer normal Slot3 for later
story work; no debug progression replaces it.

## Automatic equipment and native proof

O Optimize and R Remove All work from slots, with real bag/member ownership and
native locks, aliases, hand order, strongest lists, dual-wield choices and vitals.
Full equipped stacks refuse safely, including locked-slot preflight cases.
Remove All handles identical hands and native inverted scalar success. Optimize
restores pre-operation HP/MP capped by final maxima after temporary refresh clamps.

The independent new fixture matches1536 original ARM calls with zero NULL hits:
512 removal predicates,512 removal operations and512 Optimize calls. Complete
member/all-three-bag images and ordered refresh/sound inputs match. Native
examples cover weaker-pair fallback, stronger pair, dominant-hand lock quirks and
HP70/MP40 preservation through interim20/10 maxima. Regeneration is byte-identical:
`ac88088a8c283f6109a2c0901a1fd78cde0fc21d6f09c4f55fcd189a412d3b8a`.
Full refresh responses are named seams; production connects existing real owners.
No whole widget/GPU/native-debug-cheat equivalence is claimed.

Six immutable paths compare equipment/job/ability sources at menu pinb17a6a6 and
inspected Oracle3b798b8. They are unchanged; no newer update is adopted. Existing
gameplay35d1207, presentationc0cc668 and Smith02eb9f4 authority remain pinned.
All334 prior frozen artifacts remain intact.

## Broad checks and artifacts

The lab scans26 member/job combinations,299 command lists and390 equipment
lists, with original bounds, restrictions and unlocked ownership. Both heroes
perform real Remove All/Optimize while bag-plus-equipped quantities are conserved.
Five fixed-layout checkpoints replay preparation, both equipment states, field
return and walking. The GUI checkpoint also survives30 normal field frames.
Party/equipment/four-slot screens are visually inspected. Catalog checks do not
assert every action/spell execution handler is implemented; further unsupported
routes remain explicit and available to bounded automatic capture.

All 140 unique Release CTest targets pass: 8 focused (192.22s) and
132 remaining (465.60s). The original ARM fixture regenerates exactly,
all 334 previous frozen artifacts remain intact, and the rendered lab/UI is
visually inspected. The verified GUI checkpoint is installed in real Slot4;
normal save files are not overwritten. The newer normal Slot3 is replay-verified.
Catalog/list checks do not claim every action/spell execution is implemented.

The six full checkpoints, catalog, native manifest, preservation audit and
validation JSON are pinned in `debug-equipment-fixtures.json`. Slot4 is installed
beside the Release game executable. Local commit only; no push.
