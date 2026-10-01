# Actor wait and frozen field-runtime intake — 0.1.41

2026-10-01. Starting HEAD `e023684ba8cc17476ad5b30078283d9bd3eafec0` was the
user's intermediate commit containing unfinished wait/frame code. It was preserved
and validated forward. Last green baseline: `aaf83e1954e9de60a0cf478cd905f1a21c448261`.
Ending HEAD is the commit containing this report (inspect `git log -1`).

## Live execution

Start:833 / Map101 / event10 / block7 / payload3484 / opcode0x69, packet `69`.
Finish: **833 / Map101 / event261 / block13 / payload2591 / opcode0x5e**,
packet `5e00ffff000000000000`. No instruction was skipped and no synthetic map
was substituted. The original pending request enters Map101 at832 with
`101,0,1,1,0,0`; direction0 remains distinct from header default1.

Event10 waits for its actor8 command owner. The same indexed pass continues
parallel common0x105, which executes0x1f `1f7dff`. Player125's speed becomes-1;
the global animation duration takes constant0x11e. Actor8/slot7 remains state4,
owner10, frequency4, commandIndex1/count14, action2, elapsed0/duration14, tile12,34,
pixels400,1104. No destination frame tail has run. Actor6 remains hidden z64 with
image77 and animation ownership. Player member0 remains at1,1/layer0/direction0.
Nine actors,37 events,65 shadows, far parent2, four layers and resource slots111–114
are retained and checked by the live lifecycle test. Battle has not been reached.

## Native behavior and evidence

-0x69 waits on flag0x800/state4/current executing event owner. Inactive-owner
 polling produces0x15(owner) during MoveWait, respecting32-entry queue capacity;
 matches do not consume triggers. Calls suspend their root. Synchronous waits
 request0x20100(root index); later synchronous top records are dropped while
 parallel events run. Authority: frozen scheduler/model contract, not new research.
-0x1f preserves unsigned high speeds, maps0xff to-1, clamps low speeds in original
 MAX-then-MIN order, and updates player duration only for the player. Missing NPCs
 are source-defined no-ops. Source MoveScript at126123 / CalcCharaAnimeSpeed105644.
-Stationary elevated actors retain z while receiving native motor/animation work.
 Moving elevation/jump stays unsupported.128 speed and64 stationary motor runs
 execute original ARM with no helper stubs and clean NULL guards; compare all50
 actor words plus relevant global/controller state.
-The in-progress frame integration runs actors after events, then counters5/7,
 sentence and view before fade/effect/palette; hidden actors are not skipped.
 Map0 exercises this path. Full Map101 far/BG, player input, wait-state return,
 timers/menu/save and whole scheduler protocol remain explicit implementation debt.
 Unsupported exceptions are retained so retries cannot re-run partial frames.

These are isolated contracts and live-path tests, not full field-frame conformance.
[Reconciliation](../docs/FIELD_RUNTIME_RECONCILIATION.md) records all six requested
subsystems, contradictions and the remaining progressive implementation order.

## Frozen inputs and validation

FFOracle0.13.0 / tagv0.13.0 / commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`, observed clean.55 files are frozen
in [the release manifest](field-runtime-0.13.0-manifest.json). Ten field families
are imported unchanged: sched217, frame231, calls237, evref300, reload140,
mapinfo200, select300, scene200, screen300, hits300. **0 passing/0 failing/2,425
pending**; native decode/re-encode checks complete transport. Earlier eight
hashes match the prior pin. Other frozen families are references, not imported
passes. [Hash verification](actor-wait-fixtures.json) records all tested files.

- Release build and **23/23 CTest** targets pass.
-194 actor-wait/speed cases (192 ARM +2 grouped local contracts), zero failures.
-68 map-lifecycle cases, including real New Game transition/retry preservation.
-Retail:327 reconstruction,302 field,62 walking,792 collision,553 actor checks,
 all zero failures. No combined unique total inferred.
-Battle inventory remains2,137 passing/0 failures/1,900 pending; all150 actions
 pending.350 separate effect cases unchanged. No battle/AI/Fusion/win intake.
-Frozen source/import hashes and `git diff --check` pass. FFOracle/FFSmith untouched.

Logs: [build](actor-wait-build.txt), [focused tests](actor-wait-tests.txt),
[story](actor-wait-story.txt), [preview trace](actor-wait-preview.txt),
[event inventory](actor-wait-inventory.txt), [battle inventory](actor-wait-conformance.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_actor_wait_tests.exe tests/fixtures/field_actor_speed_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map101-0.1.41.png --tick 1200 --confirm-tick 533 --key-tick 700 --key-tick 800
git diff --check
```

Regenerate isolated evidence with the existing Python runtime and
`-B tools/export_actor_speed_arm.py`. Do not mutate upstream vectors.
Next0x5e is ordinary implementation from frozen `vm_ops.py`; no new Opus question.

Changed: actors/runtime/motor/story integration (motor/story inherited from user
intermediate commit), version/CMake, focused tests/exporter/fixture, lifecycle
assertions, event importer/inventory, reconciliation/current docs, validation
reports and [GitHub Desktop text](commit-0.1.41.txt).
