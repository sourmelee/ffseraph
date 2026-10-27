# Battle recovery consumables (0.1.133)

The shared original item action supports nine actual items:

| Item | ID | Effect | Recovery |
|---|---:|---:|---|
| Potion | 420 | 298 | 100 HP |
| Hi-Potion | 421 | 299 | 500 HP |
| X-Potion | 422 | 300 | 2,000 HP |
| Ether | 423 | 301 | 50 MP |
| Dry Ether | 424 | 302 | 150 MP |
| Elixir | 425 | 303 | Full HP/MP, one target |
| Phoenix Down | 426 | 304 | Original fractional KO recovery |
| Dirty Magazine | 441 | 297 | 10 MP in battle |
| Megalixir | 504 | 303 | Full HP/MP, living party |

The action preserves the raw item ID until step 1. Preflight checks its mapped
effect without mutation; this avoids treating the item ID as a magic record.
It uses the existing command and inventory owners, including original command
cancellation, stock checks, equipped-item exceptions, enemy/playback consumption
skips, flag-controlled consumption and missing-stock step 500. Consumption
happens before effects, including when a target already has full resources.
Items spend no caster MP. Original item glyph, pose 8, wait and return animations
are kept. No new persistent state or fingerprint fields are introduced.

Fixed formula 6 uses original signed word arithmetic, target element/undead
rules, pending HP/MP queues and native reflection caps. The MP helper originally
clamps pending C8 rather than D0; that quirk is preserved. Elixir sets 9999 HP
and 999 MP; Megalixir uses the same effect through its actual all-party target
request. Phoenix Down uses the original KO-clear and ReturnBtlCharacter owner,
restoring the job model and turn state. Other special formulas, scripts,
compound/throw, raw weapon use and unowned cures remain explicit boundaries.
Item effects are not admitted as unrelated learned/enemy spell contexts.

An independent old132 build captured the Phoenix Down failure before any
production edits. Loading reproduces the whole failed image before rebuilding
its successful prefix. The loader checks the exact stamped failing actor and
mapped item family; a generic item stop does not automatically migrate an
unowned weapon or other effect. Altered saves reject. The source KO came from
a real Comet cast; no HP/MP/status/RNG/action/inventory state is injected.

Nine real menu uses exercise every compatible item. The native HP/MP queues,
restoration caps, one decrement per use and no caster MP spending are checked.
Full-MP uses still consume once. Backing out of the target selector and item
list consumes nothing. Native self-target selection is confirmed for Defend.
The revived Nacht attacks, and victory/results return to the field at 10725.
Every new saved checkpoint is replayed completely before freezing.

Independent original ARM fixtures compare 1,088 cast/use/effect phases, full
battle images, RNG and ordered inventory requests. Actual inventory mutation
uses the existing independently verified AddItem owner, also exercised by live
uses and complete save replay. Synthetic callbacks record AddItem requests;
they do not claim another original inventory-mutation comparison. Eight retail
EFD probes execute and clean up original nested effects with visible raster
samples. Actual game renders are inspected separately. No Android GPU pixel
parity is claimed.

Field-specific events/screens for Dirty Magazine and other items are unchanged.
Golden Needle, Maiden's Kiss, Mallet, Echo Grass, Eye Drops, Antidote, Sacred
Candle and Remedy retain their actual native family/service boundaries. No
silent no-op substitutes for an unowned cure. Known story and friendly physical
target stops are preserved. Ordinary Slot 3 and the Slot 4 debug lab remain intact.
Exact source, asset, exporter and fixture hashes and final regression counts
are in reports/consumable-magic-0.1.133.md and its fixture manifest.
