# Retail NPC owner census — 2026-11-04

Runtime0.1.152. All1,679 map records across the15 retail chapter indices are scanned.

| Outcome | NPC records |
|---|---:|
| Isolated owner pass | 264 |
| Motor wrap implementation gap | 108 |
| Total | 372 |

There are370 pattern2 records and two pattern3 records. The pattern3 records are map1203/event3 in chapters1 and2; both pass. This extends the older370/type2-only Oracle census.

Each passing record runs four fixed raw-choice streams for400 ticks, then repeats each context. Appearance is forced and real NPC resources/map/chip data are loaded. This is2,328 contexts including repeats and844,800 successful native actor ticks. Other actors, event obstacles, story conditions, scheduler and drawing are outside these isolated contexts.

The108 failures retain the existing motor wrap guard at the earliest attempted tick. They are known implementation gaps, not original-game uncertainty. No guard is weakened. The264 passes are broad flat-owner execution evidence; they are not264 whole-map admissions or natural story encounters.

The JSON records every chapter/map/event/index identity, pattern, first boundary, outcome, successful ticks, draw count and deterministic scalar-state check. No retail packets, text, image data or decoded script bodies are exported.

The Castle Lux journal is the separate natural integration proof: one NPC moves through the generic owner, the gate dialogue completes and normal field control returns. Battle admission stays67 learned IDs. No overall game-completion percentage is inferred.
