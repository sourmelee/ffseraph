# Battle Item menu and shared windows (0.1.99)

Item opens the real bag, using its original slot ordering, item filters, quantities,
localized names/descriptions and command metadata. Arrows move through the grid;
Enter/Space picks an enabled item and opens its original target class. Backspace
returns from targets to the same Item cursor, then from Item to commands. Target
selection does not consume an item or a turn. The first opening battle has no
usable bag items: its empty list is usable and Backspace returns normally.

Native ownership follows StartBattleMenuSkill's item branch: columns, all-empty
row removal, original rounding (including3-column over-padding), enabled bytes,
play-kind/pick/pass records and original target overrides. Item counts read the
live count array. Selection/cancellation never writes quantities. Unsupported
spell/mixed-category generation, equipment, remembered hand selections and other
menu branches remain explicit. Real consumption and item effects are not yet
implemented; confirming a queued unsupported action retains that later boundary.
No healing, battle result or inventory is invented to make an item appear usable.

Change was separately tested in the actual opening: its original row-change
command reaches ChrActionExec action4/step0, which remains unfinished. Attack,
Defend and Counter retain their earlier behavior. The original Memorandom memory
correction remains a separately scoped opportunity, with its old boundary intact.

Battle command/target/Item lists, headings and messages share a reusable PC window
skin: opaque blue panels, beveled borders, a clear selected row, disabled labels,
quantities and a scroll thumb. Dialogue, Help and name entry use the same frame.
The original content/selection owners remain in charge. The full game canvas,
including text and windows, renders at640x384, then scales only by whole numbers
with nearest-neighbor filtering. It is a desktop skin, not an Android font or
widget implementation. Full field/equipment/configuration menus remain future work.

[Committed evidence intake](../reports/battle-item-menu-intake.json),
[validation](../reports/item-ui-0.1.99.md).
