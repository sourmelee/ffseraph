# Persistent field item stock - 0.1.47

The live Map1 common280 query is target7, item418, type3, index0. Native
GetReferenceItem stock now reads the real New Game inventory owner; an absent
owner or catalog still stops explicitly. This does not implement item mutations,
equipment or the other GetReferenceItem record types.

## Authority and initialization

Frozen FFOracle35d1207868f7ef3b072d0d529b5b08a56b4bdb96 (0.13.0):
`ffd/field/references.py::get_reference_item`, canonical `docs/formats/events.md`
and field_subref vectors. Original GetReferenceItem c122296..122390 calls
GetItemData even for type3. For type3 it tests slot==-1, returning0 then; otherwise
it returns the signed count word unchanged. Index is ignored.

GetItemData c141623 validates item0..639 and selects the loaded item record.
The existing native equipmentRecords parser loads all640 records from actual
boot_data.dat, rather than creating placeholder item definitions.
InitGameData c135010/c135104 clears GameClass+21734 for0x3c00 bytes: three640-word
count arrays, then three640-word slot arrays. Both arrays start at ZERO, not-1.
LoadScenarioData c134600..134620 writes scenario tail+8 to GameClass+1a0e0,
selecting the active bag. Actual scenario0 chooses bag0.

FieldItemInventory owns the catalog and all three count/slot arrays. FieldBanks
holds a shared persistent owner, so bank transaction copies do not replace it.
Map release/init/select preserve it, like persistent party and money. No bag is
inferred when ownership is absent; invalid IDs/bags and unimplemented types stop.

## Evidence and live continuation

Import all200 field_subref records losslessly from the frozen checkpoint.
SHA256 d3312c4b04d702d1c4bccb114ad3b1d95853b6a0d184b5612752ca90b587feb0.
All200 full records stay pending. Ten stock-return projections run natively;
one grouped ownership test covers real catalog/zeroing/active bags, signed stock,
ignored indices, slot absence, reset preservation and explicit missing owners.
These11 checks do not promote the complete reference family.

The real query returns0, so common280 takes its original false branch. The first
2255 tail runs actor19's upward motor and camera with offset16. All14 steps finish
2450, at66,66/pixels2128,2128. Request300,0,1,1,0,0 occurs2503; the same ordered
release/init/reset/load path enters Map300 at2504, generation7. The live regression
checks shared inventory/catalog identity throughout bank updates and map changes.
It also verifies real actors0/1/2 plus player125/member0,65 shadow bindings and
resource111/112 images1/2 with one reference each; other resource slots are free.

Retain2505/Map300/event3/block2/payload4431/opcode0x24, packet247d00.
The preceding visibility instruction hides player125. Collisionflag0x40 clearing
is the next ordinary source-defined Astra implementation. No encounter yet.
[Reproducible validation](../reports/item-stock-0.1.47.md).
