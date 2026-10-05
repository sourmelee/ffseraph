# Live dialogue and third map transition - 0.1.44

2026-10-05. Starting HEAD `2b917ed344a8ea1c762e1bd4c78de127f7f9a701` (clean0.1.43).
Ending HEAD is the commit containing this report (`git log -1`). No pushes or
FFOracle/FFSmith edits. Starting turn HEAD was d4c0183;0.1.43 was committed first.

Start1289/Map100/event1/block6/payload2528/opcode0x36, `36000042`.
Finish **1407/Map101/event7/block9/payload3108/opcode0x68**:
`680604001b250303030303030303030303030303030303030303030303030303`.
The retained first actor command is0x25, frequency increment, actor6/slot6/owner7.
Its27-entry queue is not committed. Retry freezes the exact PC, all actor words,
far work and persistent wallets. No instruction was skipped or auto-acknowledged.

## Real story and ownership proven

The existing New Game route still enters Map101 at832 and Map100 at1082; actor8
completes fourteen walks1028 and Map100 awards300 gil1083. This milestone executes
sound66, waits60 and displays actual story message50 at1349. The same-frame
message tail enters mode3/flags6/timer1 with "This noise--I can almost feel it.".
Explicit confirmation1360 schedules close,1361 queues trigger9, and the root
resumes through its existing event wait. At1395 common0x104 requests
`101,0,2,1,0,0`;1396 executes the same release/init/reset/load lifecycle.
The original event installs the actual destination fields before reaching1407.

Map101 generation4:11 local+26 commons, nine real actors; player125/member0
layer0/tile2,1/pixels80,48/direction0. Actor6 flags19466 include visibility/active
state; it remains state2, z64,
tile0,21/pixels16,688, animation parent11/sequence4, image-slot1. Actor8 is at12,20,
actor9 at11,16; all bindings come from real map/event data. Resource111..114
own images1..4, palette0, one owner each;65 shadow bindings/far ownership remain.
The scene/actor/resource registries persist through all three transitions;
wallets[300,0] and dungeon state survive. No party mutation or battle is claimed.

## Native systems and exact evidence

[FIELD_MESSAGE.md](../docs/FIELD_MESSAGE.md) records packet/source references,
ownership, message timing and presentation limits. Fresh SetMessage requires the
actual lookup/layout provider; generic acknowledgement refuses. Append, system
message lookup and substitutions are explicit boundaries. Message update follows
the supplied FFOracle contract, including deferred modes, typing quirks,
page/auto-close behavior,32-trigger limit and applet input effects. Root wait8
observes non-consuming trigger9 on the next pass. Whole event/frame parity remains
pending. Keyboard edges and minimal retail paged-box inspection are connected.

-300 complete original `field_message` cases pass natively, every frame/output;
the inventory executes the replay before recording those passes.
-128 original sound MoveScript/ReserveSE cases, no stubs, clean NULL guards.
-64 original fresh SetMessage cases, native SetMessage/InitMessageInfo/MATH with
prescribed lookup/font parser/allocator seams; clean NULL guards and verified
heap-backed line/speaker ownership. Append is excluded.
-30 dialog SetMessage and42 flow SE operand projections, plus one grouped
ownership/wait-timing case:565 message/sound checks, zero failures. Projection
passes do not promote full dialog/flow families. No unique combined count inferred.

Binary SHA256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Sound fixture SHA256 `b56bfb53c8de83afbb7842e934b2477bf130fedf0c0f04c68a31240857430b83`.
Setup fixture SHA256 `553a461e3e26c3eea337d905b214ccbfcb0e764196c2d18b51b50a0f8bd9fec6`.
[ARM seam report](field-message-setup-arm.json) lists prescribed calls exactly.

## Frozen intake and checks

FFOracle0.13.0 / v0.13.0 / commit35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
All55 frozen event sources plus the additive two economy files retain their
hashes. The moving sibling mobile work is excluded. New intake:

| File | SHA256 | Native status |
|---|---|---|
| field_flow_vectors.json | d034731d73ee7563c7ec72c8c95378a412af8d8ecbdc3181a6eb73bc8aabe287 |250 pending |
| field_dialog_vectors.json | c09a85bd183b3788e21feb45189d3e38499d595c16cd9b5b6e69bddcfe54cad5 |250 pending |
| field_message_vectors.json |3250458e292cb385c9f4e8bdaea7878fdd1272fa8b729d789476d3e55ed7b462 |300 passing |

Fifteen lossless transports, **300 passing/0 failing/3,325 pending**. Expected
outputs unchanged. Battle inventory remains2,137/0/1,900, all150 action vectors
pending, plus350 separate effects, against the same eight frozen hashes.

Release/all27 CTest targets pass. Existing retail suites:327 reconstruction,
302 field,62 walking,792 collision,553 actor checks, zero failures.68 lifecycle
cases now cover three genuine transitions, message/root-wait/input timing,
destination provenance and the exact retained packet/retry. All frozen
hash/import checks and `git diff --check` pass. Windows message snapshot1350 was
visually inspected; text/status are readable. Backdrop/font/box are inspection
presentation, not original Android pixels, audio or map rendering.

Logs: [build](field-message-build.txt), [contracts](field-message-tests.txt),
[story](field-message-story.txt), [preview boundary](field-message-preview.txt),
[visible message](field-message-visible.txt), [native inventory](field-message-inventory.txt),
[battle inventory](field-message-conformance.txt), [hash manifest](field-message-fixtures.json).
[GitHub Desktop text](commit-0.1.44.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_message_tests.exe build/event-oracle/field_message_vectors.fov build/event-oracle/field_flow_vectors.fov build/event-oracle/field_dialog_vectors.fov tests/fixtures/field_sound_effect_arm.txt tests/fixtures/field_message_setup_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map101-0.1.44.png --tick 1700 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/message-0.1.44.png --tick 1350 --confirm-tick 533 --key-tick 700 --key-tick 800
git diff --check
```

Regenerate isolated setup/sound evidence with the existing Python runtime and
`-B tools/export_field_message_setup_arm.py`; portable message outputs remain
the exact FFOracle source bytes. Changed: native message/runtime/story/audio
reservation, UI seam, CMake/version, importer/native inventory, focused and live
tests, ARM exporter/fixtures, current docs and reports. Next0x25 actor property
and its elevated walk are ordinary source/ARM implementation; no new Opus blocker.
