# Campaign stopper audit in 0.1.235

The ordinary route starts from copied Save 8, SHA-256
`d944b4420671df58353abd8c148349b4b5076c53538e7cfb95c2b668c93949ef`.
It uses field movement, battle confirmation, and Attack through the
normal command menu, with native checkpoint reloads between runs.
The primary route reached nine maps including its start.

| From | Walk toward | Reached | Battles won on that leg |
| --- | --- | --- | --- |
| 2520 | (12, 4) | 2502 | |
| 2502 | (6, 13) | 2512 | 162 |
| 2512 | (2, 16) | 2514 | 161, 167 |
| 2514 | (12, 1) | 2504 | 121 |
| 2504 | (13, 2) | 2500 | 162 |
| 2500 | (25, 29) | 2513 | 121 |
| 2513 | (9, 13) | 2516 | |
| 2516 | (21, 14) | 2517 | |

Both launchers matched at controllable Map 2517 (4, 9) at frame 329794,
with 55083 field RNG draws, native fingerprint `13460613777674427765`,
and runtime fingerprint `1103938831121834527`. The final leg was rerun
against the rebuilt runtime. The copied checkpoints and scripted-input
driver are in `build/campaign-audit` and `build/stoppers-235`. The Map 3000
transition is in Map 2517 event 6, which has no map-walking trigger.
The entrance to that event remains unverified on the ordinary route.

## Stops found through isolated retail entries

- Map 3100 event 11, block 18, offset 38934 starts attached effect 4/206.
  Its three type-3 animation layers now bind their original resources and
  draw through the existing affine path. The controlled Map 2603 probe
  renders 90 live effect frames across five starts and returns to Map 2603
  at frame 318868 on both asset sets. The native regression covers two
  actor bindings, all three layers, visible pixels, release, and the old
  failed-tick path. FFOracle documents the shared attachment and
  animation ownership in `docs/formats/effects.md`.
  The follow-through used ordinary Attack commands in Formation 145,
  returned to Map 3100 at frame 320852, and hit the queued jump boundary
  at frame 320870. Both launchers matched runtime fingerprint
  `16401139280229615263`. Map 3100 event 15 block 9 has a matching
  actor 15 queue with two 0x0d altitude commands inside the jump.
  The original Android `GetAfterPositionOfJump` handles altitude and
  turn accumulation during its queue scan. This is the next live
  dependency to compare against the native motor.
- Map 2902 event 0 grants all four scripted JP awards on each asset set.
  The next boundary is opcode 0x55 (MovePlayer) at block 24. The script
  follows it with opcode 0x54 (wait for battle mode). FFOracle has the
  scheduler-side contracts in `ffd/field/scheduler_ops.py` and
  `ffd/field/dialog_ops.py`.

## Candidate gaps from the static passes

The field-VM pass identified 17 missing opcode families across the indexed
scenario packs. Remaining frequent occurrences include arithmetic branch
0x40 (119), scripted button 0xa0 (45), appearance flags 0x70 (36),
party menu 0x16 (34), and special menu 0xaa (30). These are packet
occurrences, including repeats in different packs. The reachable battle
scan found 12 dispatch gaps before effect roles were implemented.
The next battle candidates near the route include enemy model 0x35,
position change 0x53, and the original revive event owner 0xfb. Static
reachability flags candidates for live verification.

The focused CTest runs cover walking, Poison, field VM, actor commands,
battle scripts, attachment rendering, native saves, historical checkpoints,
the title, and the system menu. FFOracle's frozen field hazard, progression,
and AI suites passed. Direct Android ARM probes matched 320 actor-opacity
states and 60 battle effect-role cases. Save-file hashes matched for all 25
existing files, including Debug. The active stop history was empty.
