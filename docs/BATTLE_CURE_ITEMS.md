# Common battle status cures (0.1.134)

| Item | Item ID | Effect ID | Clear mask |
|---|---:|---:|---:|
| Echo Grass | 430 | 309 | Silence 0x0008 |
| Eye Drops | 431 | 310 | Blind 0x0004 |
| Antidote | 432 | 311 | Poison/Venom 0x0003 |
| Sacred Candle | 433 | 312 | Curse 0x4000 |
| Remedy | 434 | 313 | Native 0xdf7f; actual removed bits checked |

The existing item owner keeps raw IDs until mapping, checks stock/command
eligibility, consumes once, performs the item pose and retail EFD 26, restores
palettes and returns. Cures spend no caster MP. An already healthy target
still consumes one item. Original signed halfword clear masks are preserved;
Remedy's request becomes 0xffffdf7f in the actor word. The request is not proof
that every possible bit is owned: removal intersects it with actual status.

New Curse clearing preserves original ClsStatus order: the 0x614c portion
(first Curse/Blind/Silence here), poison, then Paralysis/Sleep command and
native timer cleanup. Existing independently verified helpers are reused.
The new helper preflights the full actual removal against 0x580f before writing.
Mixed actual Stone, Mini/Frog, Confuse/Berserk or unknown bits retain a boundary;
no partial cure silently discards the unimplemented part. Golden Needle,
Maiden's Kiss and Mallet are not admitted by the new family. Basuna/Esuna can
clear the newly owned Curse bit through the same removal owner, with their
other unowned bits guarded. Curse infliction and its pre-cure presentation are
not added by this milestone. No new persisted state or fingerprint fields.

The baseline 133 core/header/helper independently captured Echo Grass's stop
on a real Silence source. Its whole failed state verifies before rebuilding
the successful prefix. Changed captures reject. Generic status migration tests
only the first failing actual removal; a mixed/unowned request cannot migrate.
Item migration retains the exact stamped actor and original raw/mapped family.

Real inputs use Echo Grass on Silence, Remedy on another Silence, Antidote on
Poison and Remedy on Sleep. An enemy physical hit wakes the first Sleep target
before Remedy arrives; that legal empty consumption is retained. A second
real cast/cure proves Sleep removal. Healthy Eye Drops, Sacred Candle and
Antidote uses are preserved. Nacht completes a real attack and the route
finishes victory/results and field handoff at 11470. A separate saved-input
continuation reaches the fully restored, controllable field at 11486, Map 1/
generation 15, after 16 neutral frames. All successful new saved states replay
completely. No HP/MP/status/RNG/action/inventory is injected
into these real routes.

Separate isolated adapters cover meaningful Blind, Curse and mixed removals.
Blind/incapacitation/poison pending requests run through existing runtime
reflection/addition owners; the Curse bit is explicitly seeded. Actual item
selection, stock mutation, effects and cure handlers then run. These sessions
cannot write or verify replayable-looking checkpoints, and report only their
isolated scope. They are not proof of real player-selected Blind/Curse
infliction or complete Curse presentation.

Independent fixtures compare 1,088 original cast/use/effect calls and 512 original
ClsStatus calls: full normalized battle images, ordered inventory and effect
requests, command/ready-ring state, signed masks and actual-bit intersections.
Stock mutation uses the existing independently verified AddItem owner; the
original item fixture records its requests. Five retail asset probes execute
EFD 26 and clean up owners. Actual game renders are inspected separately. No
Android GPU pixel parity is claimed. Source/asset/fixture hashes, regression
counts and save preservation are recorded in the milestone report/manifest.
