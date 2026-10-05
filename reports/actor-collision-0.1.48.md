# Real Map300 collision and camera walking - 0.1.48

2026-10-05. Starting HEAD **149d32653516db7d761a18fd8e0724d7a7ef416b**
(clean0.1.47). Ending HEAD is the commit containing this report. No push,
FFOracle/FFSmith edits or additional portable-vector intake.

Start **2505/Map300/event3/block2/payload4431/opcode0x24**, packet247d00.
Finish **2618/Map300/event4/block6/payload4574/opcode0x2c**,
packet **2c01000000040006000002010700**. This ScriptShake instruction remains
unexecuted. Frozen canonical events/screen.py and field_screen cover the next
native work; it is ordinary Astra implementation, not an Opus semantic blocker.
No actual encounter or battle has been reached.

## Native implementation and evidence

[Collision contract](../docs/FIELD_ACTOR_COLLISION.md) records exact source:
MoveScript c126253..126264/common nonzero path126231..235 and SetCharaFlags102831.
Unsigned byte ID selects the first matching actor; boolean byte enables/clears
flag0x40 only. Missing ID returns without mutation. Persistent actor ownership
must apply the retained service; generic completion and unowned hosts refuse.
No action/queue/position/controller/image/palette/visibility mutation is added.
The existing fieldMovePass consumes this flag, including original early bypass
before map/bounds lookup when collision bits are incomplete.

64 original ARM MoveScript packets run native lookup/flag helpers, comparing all
64 actor records and preserving other field/script-result words. Only missing-ID
diagnostics are prescribed; no actor helper stubs, clean NULL guards. IDs0/6/125/
255, nonzero128/255, duplicates, free-slot sentinel and missing targets covered.
Fixture SHA256 **01cc4526bca31176d2164c1a219270bb716a4269354d00febebcdbf8468fda98**.
Binary4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e.
[ARM scope](field-actor-collision-arm.json). Two grouped native tests verify
collision bypass/re-enable and image/palette retention, unowned VM refusal,
boolean parsing, truncation and retained-PC retries.66 checks pass.

## Actual story and proven owners

Map300 entry2504/generation7 is still the real pending request2503 from Map1.
At2505 event3 clears the already-hidden player125 collision bit; flags become
0x803. Event4 selects actual NPC0/slot1 for camera, sets its original flag/fade
and eight-down queue. Root4 waits on that actor owner. Its speed2/duration14 queue
completes **2616**, tile13,24/pixels432,784; wait polling then resumes to SE66 and
the retained shake instruction at2618. No2618 actor/view/shake tail runs.

Real Map300 has7 locals+26 commons and actual actors125/0/1/2. Player/member0 is
layer0/tile1,1/direction0, hidden and collision-disabled. NPC1 stays13,1; NPC2
stays21,24.65 shadows, images/character animation bindings and resource111/112
images1/2/palette0/one owner each remain real. Initial party, wallets[300,0],
active bag0/stock418=0 and shared inventory/catalog identity persist. Same scene/
actor/resource registries and original lifecycle ordering; no synthetic scene.
Retries freeze precise PC, all actor words, far work and persistent game owners.

## Validation and intake

Release and **all32 CTest targets pass**. Existing retail suites:327 reconstruction,
302 field,62 walking,792 collision and553 actor checks, zero failures.68 lifecycle
cases prove the full live path and retained boundary. No combined unique total.
Field **300 native passes/0 failures/3,525 pending**,16 lossless transports;
battle **2,137/0/1,900**,150 actions pending and350 separate effect passes unchanged.

FFOracle35d1207868f7ef3b072d0d529b5b08a56b4bdb96/0.13.0 remains frozen authority.
All57 source files,8 battle/effect fixtures,import manifests and prior local ARM
outputs verify unchanged; collision fixture is additive. [Exact hashes](actor-collision-fixtures.json).
Newer sibling3f64692fac7703b45f4f9e121c49ae86bac1fa83/mobile work excluded.
`git diff --check` passes. Whole scheduler/frame/reload parity is not claimed.

Logs: [build](actor-collision-build.txt), [native collision checks](actor-collision-tests.txt),
[live story](actor-collision-story.txt), [preview](actor-collision-preview.txt).
[GitHub Desktop Summary/Description](commit-0.1.48.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_actor_collision_tests.exe tests/fixtures/field_actor_collision_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/actor-collision-0.1.48.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200
git diff --check
```

Changed files: actor registry and retained service/header integration, collision
ARM exporter/fixture/focused test, live regression, CMake/version and current
HANDOFF/README/PROGRESS/CHANGELOG/CONFORMANCE/reconciliation/lifecycle/actor-command
documentation, new collision contract and reproducible report/log/hash/commit text.
