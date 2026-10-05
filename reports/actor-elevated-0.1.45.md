# Elevated actor movement and live Map1 entry - 0.1.45

2026-10-05. Starting HEAD fc0a245d9f5bd4c50605b2c71f5896e0a321b35b
(clean0.1.44). Ending HEAD is the commit containing this report (`git log -1`).
Turn began at d4c018385635516c61d54a08c11e92d26c53e220;0.1.43 and0.1.44
were committed separately. No pushes or FFOracle/FFSmith edits.

Start **1407 / Map101 / event7 / block9 / payload3108 / opcode0x68**:
680604001b250303030303030303030303030303030303030303030303030303.
Finish **2255 / Map1 / event0 / block3 / payload44295 / opcode0x64**,
packet **6401401000** (selector0x0140, value0x1000). Retry retains the PC,
all actor words, far work and wallets. No instruction is skipped/acknowledged.

## Native implementation and original evidence

[Actor ownership](../docs/FIELD_ACTOR_ELEVATED.md) records the original
SetCharaCommand/MoveCharaAction paths. Commands0x25..0x29 restore temporary
speed then apply speed increment/decrement/minimum/maximum/base semantics,
preserving frequency. Original action0 permits the next command in the same call.
Cardinal walking retains Z while updating pixel X/Y and existing animation.
Packed origin includes signed z/32. Existing collision/queue/parent owners remain.

The0.1.44 report called0x25 a frequency increment. That packet label was wrong:
the unchanged ARM outputs identify the speed word. The previous boundary stopped
before this command; historical trace/test outcomes remain valid. This correction
changes the native implementation, never the expected outputs.

128 native speed setups and192 elevated cardinal setup/motor runs compare all50
actor words and controller sequence/phase/rate, with no helper stubs and clean
NULL guards. This covers temporary/base/normal speed and positive/negative Z,
0..12 motor ticks and unrelated frequency preservation. Flat no-wrap geometry;
no jump/terrain/wrap/layer-change or whole-frame equivalence claim.

Binary SHA256:4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e.
New fixture SHA256:b7f860edd88d897b0885ae8e726bd63e17272251e359a8523b36450d460028e2.
[ARM scope](actor-elevated-arm.json) names the native helpers and empty seams.

## Actual story and destination provenance

At1407 actor6/slot6/owner7 has speed3, frequency4, queue2/27, duration6, z64:
property0x25 and the first walk execute in the same call. All26 right steps
finish1562 at tile26,21/pixels848,688/z64. The actual event requests
200,0,1,1,0,0 at1615; existing release/init/reset/load enters Map200 at1616,
generation5,5 locals+26 commons,3 character events. Explicit message inputs2000
and2200 advance the real dialogue, after which the event requests1,0,3,1,0,0
at2253. Map1 loads2254, generation6. No destination is constructed independently.

The same scene, actor and resource registries survive. Map1 has23 local+26
common entries,10 character events and11 real actors. Player125/member0 is
layer0/tile3,1/pixels112,48/direction0 (header default1 is not substituted),
image-slot5/animation parent1/sequence1. NPC IDs1,2,3,4,5,13,15,16,18,19 have
actual map/event image and animation bindings; the trace lists their exact words.
Resource111..114 own actual images1..4/palette0/one owner each, with65 shadows
and the preserved resource parent. Wallets[300,0] and original persistent game
state survive. Event-driven party mutation and the first battle are not reached.

No new ReleaseProcess/InitInit phase is invented: this milestone runs the already
verified release of event/controller/map/image owners, subsequent effect/shadow/
subsystem initialization, then MapSelectReset and destination load. Regression
checks keep that ordering and persistent owner identity intact across five loads.

## Frozen intake and validation

Consumed FFOracle **35d1207868f7ef3b072d0d529b5b08a56b4bdb96 / v0.13.0**.
No new portable intake. Actual sibling HEAD at inspection was
3f64692fac7703b45f4f9e121c49ae86bac1fa83 with dirty mobile work; both are
excluded.55 frozen event sources,2 economy files and8 battle/effect fixtures
are hash-verified. Fifteen lossless field transports retain300 native message
passes/0 failures/3,325 pending; battle2,137/0/1,900 with150 actions pending.
Expected outputs are unchanged. [All exact hashes](actor-elevated-fixtures.json),
including original Map0/100/101/200/1 chunks and every local ARM fixture.

Release build and **all28 CTest targets pass**. Existing retail suites:
327 reconstruction,302 field,62 walking,792 collision and553 actor checks,
zero failures.320 new speed/elevated cases and68 lifecycle cases pass separately;
the latter cover exact requests/load/completion times, event/actor/resource/
wallet provenance and boundary retries. No manually inferred unique total.
`git diff --check` and all frozen import/hash checks pass.

Logs: [build](actor-elevated-build.txt), [contracts](actor-elevated-tests.txt),
[live story](actor-elevated-story.txt), [preview boundary](actor-elevated-preview.txt),
[field inventory](actor-elevated-inventory.txt), [battle inventory](actor-elevated-conformance.txt).
[GitHub Desktop Summary/Description](commit-0.1.45.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_actor_elevated_tests.exe tests/fixtures/field_actor_elevated_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map1-0.1.45.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200
git diff --check
```

Next ordinary implementation:0x64 selectorbit8 updates raw0x1000/dc34 while
bit6 clears0x200/dc33, in original selector order. Current source/ARM is clear;
no Opus question. Other map-flag owners and remaining whole scheduler/references/
reload work stay explicit until implemented against the existing contract.
