# Lux reunion and Castle Lux continuation

FFSeraph 0.1.161 resumes the retail story from Lux at frame 15181. Ordinary
movement and interaction enter Diana's house on map 501, complete her
conversation, and return to town for the reunion. Diana and Glaive rejoin
Sol through the event's own party operations. The stable playable
checkpoint is frame 15823, map 500, generation 24, at (37, 30).
The party is `[0, 6, -1, 7, -1]` across the five playable positions.

## Shared actor capability

The retained 0.1.160 run reached frame 15783 in Lux. Event 16, block 30
stopped when it tried to start actor 16's relative walk, command `0x08`.
The new owner resolves walk toward, away, and ahead, plus face toward and
away, through the existing cardinal movement and turning code.

The actor commands appear in **187 queues across 76** indexed chapter/map
records. The static count includes 338 occurrences in a scan of 18,586
queue sites. This identifies where the shared capability is used.
Other commands in those queues retain their own prerequisites.

The Oracle event contract identifies the family and delegates queue
execution. The pinned original ARM functions resolved the same-cell
refusal, the difference between validation facing and look direction,
and the pre-dispatch wait. Four hundred ARM queue cases cover movement,
facing, timing, collision refusal, queue progression, and animation
scalars on synthetic flat geometry. The original 0.1.160 failure is
checked in full before replay rebuilds its successful prefix. A recorded
profile preserves older wait timing where a journal used it.

## Next boundary

A separate ordinary-input continuation leaves town, reaches Castle Lux,
and talks to Wedge. The following scene reaches frame 17030, map 600,
generation 26, player (13, 42), event 7 block 46, payload offset 25187.
It stops at `0x2F`, **FillMapRect**. The before/failed pair records the
exact request for the next milestone.

FillMapRect is an **implementation gap**. FFOracle's event contract
lists it as source-delegated and counts 2,617 retail sites. The next
batch should own scripted tile rectangle mutations through the shared
map layer, drawing, and collision paths and resume this Castle scene.
The original `MoveScript` branch at decompile line 126395 decodes four
indirect-capable short operands. It writes tile words for enabled tile
layers and byte values for enabled attribute planes. Use both branches
when testing the shared owner, then verify the replay fingerprint of the
mutated map and the transition after the Castle scene.
The current evidence demonstrates no unresolved original behavior
for the relative actor scope.

## Verification

All 274 Release checks passed. Two independent runs of the ordinary route
and the archived-failure recovery produced the same playable journal.
The field and party screenshots also matched across the two replay paths.
The route adds map 501 as the eleventh reached map. All 4,580 battle census
outcomes matched the baseline, and the preservation audit matched 3,131
historical artifacts and all four real saves.

- [Actor authority and ARM fixture](lux-reunion-authority-161.json)
- [Retail actor queue census](lux-reunion-actor-census-161.json)
- [Route and replay evidence](lux-reunion-integration-161.json)
- [Battle corpus comparison](lux-reunion-battle-census-161.json)
- [Release checks and preservation](lux-reunion-validation-161.json)
