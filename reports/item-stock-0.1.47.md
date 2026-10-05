# Live inventory reference and Map300 entry - 0.1.47

2026-10-05. Starting HEAD **010560dc225a751f5dbf6e9ab6f7794286996f54**
(0.1.46). Ending HEAD is the commit containing this report. Initial turn HEAD
was d4c018385635516c61d54a08c11e92d26c53e220; earlier milestones were committed
separately. No push or FFOracle/FFSmith writes.

Start **2255/Map1/common280/block6/payload18693/opcode0x3d**, packet
3d00020701a2000300000000040a000000000000000100040008.
Finish **2505/Map300/event3/block2/payload4431/opcode0x24**, packet **247d00**.
This collision flag instruction has not executed. Retried calls freeze the PC,
all actor words, far work, wallet and inventory. The next task is ordinary Astra
implementation from MoveScript/SetCharaFlags, not an Opus research question.
No genuine battle request has been reached.

## Native state and authority

[Item stock ownership](../docs/FIELD_ITEM_STOCK.md) records original functions,
offsets and frozen canonical authority. Target7/type3 selects the active bag,
returns0 for slot==-1, otherwise the signed count unchanged; index is ignored.
GetItemData requires the loaded catalog. New Game parses the actual640 records,
zeroes all three count and slot arrays, and takes bag0 from scenario tail+8.
Other item-reference types/mutations are explicitly unsupported.

FieldBanks owns a shared persistent inventory. The regression caught the initial
value representation replacing its catalog during an existing bank transaction;
shared ownership now preserves both owner and catalog identity through bank
updates and release/init/select/load. Expected outputs were not changed.

Frozen FFOracle **35d1207868f7ef3b072d0d529b5b08a56b4bdb96 / v0.13.0**,
contract_ffseraph_event_vm.md, canonical events.md and references.py govern this
implementation. All200 field_subref vectors are imported losslessly, source
SHA256 **d3312c4b04d702d1c4bccb114ad3b1d95853b6a0d184b5612752ca90b587feb0**.
Ten ARM-derived stock-return projections pass natively; one grouped ownership
case tests actual catalog/zeroing/bags, signed counts, index ignoring, absent
slots and explicit missing owners. These11 checks do not promote the200 complete
subref records; hooks and other reference families still need native replay.
No new ARM research or portable expected-output changes.

## Actual story and destination proof

Stock418=0 takes the original common280 false branch and permits the2255 tail.
Actor19 starts speed2/duration14/offset16,0, scroll1824,2382. Its existing14-up
queue completes **2450**, tile66,66/pixels2128,2128. Original pending load words
**300,0,1,1,0,0** appear **2503**; the runtime enters Map300 **2504**, generation7.
All earlier real transitions and explicit input533/700/800/1360/2000/2200 remain.

ReleaseProcess/InitInit implementation is unchanged: ordered old event/root,
character controller/map/far/background/message/resource teardown; original init
phases, shadows, verified MapSelectReset then actual LoadMap run. Same scene,
actor/resource registries, initial party, wallets[300,0] and inventory owner
persist; old camera controller parent expires. No synthetic destination scene.

Map300 has7 local events+26 commons,3 actual character events+player (four actors),
65 shadows retaining the global parent, real character image/controller bindings,
resource111/112 images1/2/palette0/one reference each; other resource slots free.
Player125/member0 is layer0/tile1,1/pixels48,48/direction0, initial party unchanged.
NPC0:13,16; NPC1:13,1; NPC2:21,24. The destination visibility instruction hides
player125 before the retained0x24. No2505 actor/view tail is claimed.

## Verification and frozen inputs

Release and all **31 CTest targets pass**, including11 stock checks and68 lifecycle
cases. Existing retail suites:327 reconstruction,302 field,62 walking,792 collision,
553 actor checks, zero failures. No combined unique total is inferred.
Sixteen lossless field transports: **300 native passes/0 failures/3,525 pending**;
only the complete message family is passing. Battle **2,137/0/1,900**,150 action
vectors remain pending;350 effects are separately passing.

All55 frozen field sources+2 economy sources,8 battle/effect files and prior local
ARM fixtures are hash-verified. [Exact hashes](item-stock-fixtures.json) also pin
all seven used retail map chunks including common10000/Map300, and boot_data.dat.
Newer observed sibling HEAD3f64692fac7703b45f4f9e121c49ae86bac1fa83 and dirty
mobile work are excluded. `git diff --check` passes.

Logs: [build](item-stock-build.txt), [stock checks](item-stock-tests.txt),
[live story](item-stock-story.txt), [preview boundary](item-stock-preview.txt),
[field inventory](item-stock-inventory.txt), [battle inventory](item-stock-conformance.txt).
[GitHub Desktop Summary/Description](commit-0.1.47.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_item_stock_tests.exe build/event-oracle/field_subref_vectors.fov ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/item-stock-0.1.47.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200
git diff --check
```

Changed files: runtime/header/story persistent item owner, focused stock and live
lifecycle regressions, lossless importer/inventory tests, CMake/version,
HANDOFF/README/PROGRESS/CHANGELOG/CONFORMANCE/reconciliation/lifecycle documents,
new item ownership document and this reproducible report/log/hash/commit-text set.
Whole scheduler/frame/reference/reload conformance remains explicit implementation
debt, not an original-engine blocker.
