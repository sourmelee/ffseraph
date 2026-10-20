# FFSeraph0.1.99 — Item, field random query and framed windows

Validated 2026-10-20. Starting HEAD5dc47c82d9c951bad07e7efc7536b61fb6d7e4de
(0.1.98), clean after the walking checkpoint. The user reported two actual stops
and requested proper menu/message UI. Both reached stops now complete their
implemented work. No unsupported effect, battle result or inventory is fabricated.

## Committed FFOracle review and scoped intake

The read-only metadata review observed FFOracle0.30.0 at
34bdd2510de1e3e47a7a1d55604e4e998247dc8b. Its0.25–0.30 developments advertise
animation/party-model, field draw-order, OpenGL stream, map-layer, actor drawing
and Mobile character evidence. Those are later presentation opportunities; their
models were not consumed or adopted here. Existing gameplay0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96 and presentation0.19.0 /
c0cc6681b255aace4c8695688b418df374d21897 remain the pins for existing code.

The relevant menu evidence is frozen from exact committed FFOracle0.22.1 /
**b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b**. It supplies32 routine families
and918 original ARM records. The intake describes a correction to Memorandom's
remembered command (bit30 leaves member494 at-1), the target side/one-all button
differences, and original Item/skill list ownership and cancel rules. The user
requested Item and UI, so this implementation adopts the Item subset. The other
corrections remain recorded opportunities with their existing boundaries intact.
No working-tree Python/Engine models were imported or executed. FFOracle and
FFSmith were not modified.

[Exact intake manifest](battle-item-menu-intake.json) pins10 committed inputs,
including the model, layout providers, contract, oracle and source fixture.
Original fixture SHA-256:
`1848492621e95b52e50ba1fc423093e6248784549be4770b95a22c5aaa45e9b8`.
All918 records are transported losslessly. Commands/presentation models and
original command/presentation fixtures are byte-identical to their respective
old authority pins. auto.py is frozen for context; its separate memory correction
is not adopted. No original expected output or whole-family promotion changes.

## Item and Change

StartSelectCommand now delegates Item to the original item branch of
StartBattleMenuSkill. The real inventory supplies slot order/counts and original
command filters. The sub-list preserves2/3-column shape, all-empty-row removal,
original rounding, enabled flags, play kind/pick/pass records and target override
rules. Item Back clears play kind and returns to commands; target Back keeps the
Item cursor and quantities. A source-derived PC list adapter owns labels,
quantities, layout, scroll and keyboard results. Names/help come from retail
system_message.msd header1c, not fabricated item labels.

The first actual battle menu opens at4487 with Item row1 and Change row3.
Item opens a padded two-cell list plus the original Equipment header. There are
currently no usable bag items in that real opening state. Idle/Back completes
without a retained boundary. A separately labelled in-memory Potion fixture
uses the real item record, proves original filtering, item/play-kind recording,
target cancellation and unchanged stock/RNG, then restores the original bag.
It does not claim a retail item grant, consumption or healing.

35 unchanged original ARM records replay: **24SelectItem,10item skillstart,
1item skillcheck**. Complete BattleClass images match after documented menu-actor
address-to-handle normalization; SelectItem returns and hooks match exactly.
MakeList output is prescribed for the original list-opening records. Widget
allocation/heap/hook parity is not claimed. Native live integration tests cover
actual inventory generation, displayed rows, quantity ownership and cancel.
Other918-record families remain pending.

Change was checked through ordinary menu selection after the Item/cancel tests:
**4554 /Map300 /formation150**, exact retained boundary:
`BattleScene retained ChrActionExec action 4 step 0 requires its native handler: formation 150 from Map 300`.
This is its real row-change action. Retried state remains frozen. Item effects,
consumption, battle equipment changes, spell lists, Auto/member switching and
remembered-hand paths remain explicit unfinished services. The new UI does not
pretend to implement them.

## Field screenshot continuation

The first screenshot's common262/block34/payload3920 query is target15, original
GetReferenceRandom: **Rand((maximum-minimum)*10)/10+minimum**. It now reads the
existing live PC field RNG owner, preserves32-bit arithmetic/truncation and
consumes no raw draw for zero bounds. Bank copies/resets keep the same owner.
Missing owners and negative scaled bounds retain explicit boundaries.

The exact original common-map packet is asserted byte-for-byte:
`3d04050f00000000000000000103000000020000000100040024`.
512 new original ARM leaf/wrapper pairs (1,024 executions) execute native Rand;
only raw GetRand input is prescribed. Signed endpoints, high-bit raw values,
large valid ranges and10zero ranges agree, with zero NULL accesses or heap
mutations. Native replay checks scaled arguments, returns, draw counts and
bank-copy/reset ownership. This verifies query/Rand arithmetic, not the Android
platform PRNG; the existing PC seed/input-journal policy remains unchanged.

Both earlier Map1 handoffs and four Right steps remain unchanged. Counter then
walks120 Left ticks after its idle prefix: **8034 /Map1 /generation12 /cell65,84**,
four real common262 random-query executions, field RNG391, **no unsupported stop**.
Battle RNG230, battle words and party ownership remain unchanged. Blocked held
input continues consuming original control Rand(1) draws. The actual desktop
capture also reaches8034/Map1 without a stop. Real hazard damage and other field
services remain pending; this does not invent a new story destination.

## Shared UI and compatibility

A reusable opaque blue window skin replaces temporary transparent panels for
battle commands/targets/Item, headings/top messages, dialogue, Help and naming.
It provides beveled borders, selected-row cursor, disabled labels, quantities and
scroll indication. The complete640x384 scene, including text/windows/fades,
renders before integer-only nearest-neighbor desktop scaling. This is a PC skin;
original Android widget/font pixel parity and full field/equipment menus are not
claimed. Existing content and interaction owners stay in control.

Actual Item1x/2x crops agree across**2,949,120 RGB channels, zero differences**.
Map1 at7892 matches0.1.98 across**737,280 RGB channels, zero differences**.
Command, Item, dialogue and continued-world captures were inspected.

0.1.99 saves use the same PC journal service. Verified0.1.97 and0.1.98 records
load after exact asset/layout/state checks; two additional unmodified0.1.98
completed-walking fixtures are pinned to5dc47c8 in
[checkpoint-0.1.98-intake.json](checkpoint-0.1.98-intake.json). Known old failed
walking/Item/random-query actions verify their complete old failed-tick state
before rebuilding the successful prefix. Other boundaries still reproduce
exactly. Loading never rewrites player files. The old stopped Item/query paths
are narrow source-backed compatibility guards; the historical fixtures directly
exercise0.1.97 stopped walking and0.1.98 successful walking, not an archived
user Item/query save. A mismatch still rejects without replacing the live game.

## Validation

- Release build passed; build/item-ui-final-compile-0.1.99.log.
- **102/102 CTest targets passed, zero failures,192.76seconds**;
  build/item-ui-final-ctest-0.1.99.log and final-detail log.
- Both soundtracks on both existing real routes match silent gameplay every tick.
  Existing Attack/Defend/Counter, ending/handover and prior fixture expectations pass.
-35 scoped original menu records,512 random leaf/wrapper pairs and37 Windows
  presentation checks pass; existing512 world-collision records remain unchanged.
- Twelve current-version disk round trips, three0.1.97 and two0.1.98 fixtures,
  actual Windows save/load/options/menu controls and failed-load protection pass.
-570 immutable input/source references verify across411 paths (overlaps retained),
  including55 frozen gameplay files,10 exact menu blobs and all261 retail audio.
- Final native UI scale/map pixel comparisons pass; captured dialogue shows the
  actual message50 at1358/Map100. Continued world capture reaches8034/Map1.
- git diff --check passed. One local commit per verified milestone; no push.

Registered inventories stay native2635/0/1402, field1033/0/3172 across18 transports,
350 separate effects,presentation200/0/400;150 whole actions remain pending.
The new local comparisons are separate evidence and are not added to those totals.

Next choices: Change's row-change action; real item effects/consumption and
battle equipment; or the next story destination from Map1. Let the user choose
before another milestone.

[Input/artifact pins](item-ui-fixtures.json), [menu scope](../docs/BATTLE_ITEM_MENU.md),
[field scope](../docs/FIELD_RANDOM_REFERENCE.md),
[GitHub Desktop description](commit-0.1.99.txt).
