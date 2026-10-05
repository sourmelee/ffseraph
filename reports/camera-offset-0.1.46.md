# Live Map1 flags and camera offsets - 0.1.46

2026-10-05. Started clean at **a21a08b24d40e0b2fe7c210bb9df1faa3de1ab20**
(0.1.45). Ending HEAD is the commit containing this report (`git log -1`).
Starting turn HEAD was d4c018385635516c61d54a08c11e92d26c53e220;
0.1.43/44/45 were committed independently. No push, FFOracle or FFSmith edits.

Start **2255 / Map1 / event0 / block3 / payload44295 / opcode0x64**:
6401401000. Finish **2255 / Map1 / common280 (0x118) / block6 /
payload18693 / opcode0x3d**:
**3d00020701a2000300000000040a000000000000000100040008**.
The comparison requests GetReferenceItem(item418,type3,index0), stock count,
against1 with comparator4 (greater/equal); false jumps to block8. Stock ownership
is absent, so the instruction and its PC remain unexecuted. The next work is
ordinary implementation from the frozen subref contract, not an Opus blocker.

## Original semantics and native implementation

[Camera/offset contract](../docs/FIELD_CAMERA_OFFSETS.md) identifies exact source
functions, bytes and scope.0x64 bit8 replaces raw0x1000/mirror dc34 after existing
bit6/raw0x200/dc33, preserving other bits and unselected mirrors. Other defined
selectors are refused atomically; they are not acknowledged as no-ops.
0x22/0x23 write actor word13/14 from signed BE16 pixels and unsigned byte ID,
selecting the first matching actor. Missing IDs return without actor mutation;
generic service completion requires the persistent owner.

The live camera uses dc34 and the selected actor's word13/14 offsets, correcting
the host's previously unused word8/9 inputs. Earlier route had dc34 clear;
standalone original camera math is reused. LoadMapInfo initializes dc34 to0,
so lifecycle reset keeps the original behavior.

128 original MoveScript flag cases and128 actor-offset cases compare unchanged
ARM expected outputs. Offset cases also execute256 native GetScrollPosX/Y reads.
No prescribed services/helper stubs; clean NULL guards. Flag runs preserve the
entire other field memory and script result; offset runs preserve all other
actor/field words, including duplicate later actors. Signed offsets, clamps,
parallax/frozen factors, enabled/disabled mirrors and combined selectors covered.
Each focused suite adds one grouped boundary test (129+129 passing). No combined
unique count or whole-field/frame equivalence is inferred.

Binary SHA256:4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e.
Flag fixture:eb3bda8e342128e64046df36333d47ce46152cf6de11d78eac31623253503b42.
Offset fixture:0aff6f910f56e32aa112344e1a719d9c6b1b22318cdd4c28af014f3e7d8a0d75.
[Flag ARM scope](map-camera-flag-arm.json), [offset ARM scope](actor-offset-arm.json).

## Live story and owners proven

All five real transitions remain: Map101 at832, Map100 at1082, Map101 at1396,
Map200 at1616 and Map1 at2254. Actor6 finishes26 elevated right steps1562.
At2255 Map1 event0 runs its flags; event14 executes actor19 offsetX16, selects
camera slot10, teleports layer0/tile66,80/pixels2128,2576/direction0, sets angle70,
starts its fade and14 upward commands, then waits for owner14. Actual actor19
retains image-slot3/animation parent0, selects sequence5, state4/queue1/14/elapsed0.
The parallel common reaches its item query **before the2255 movement/view tail**.
No actor step, fade tick, frame increment or Map300 entry is claimed.

Map1 generation6 retains23 locals+26 commons,10 actual character events+player,
resource111..114/image1..4/palette0/one owner each,65 shadows and all real
character bindings. Player125/member0 remains3,1/direction0, initial party and
wallets[300,0] persist. No battle or party mutation. Retried boundary calls freeze
PC, all actor words, far work and wallets; no synthetic scene or skipped opcode.

ReleaseProcess/InitInit are unchanged. Existing ordered teardown, initialization,
MapSelectReset and destination load still execute the real requests and preserve
scene/actor/resource registry identity. This milestone adds no lifecycle no-op.

## Frozen inputs and checks

FFOracle **35d1207868f7ef3b072d0d529b5b08a56b4bdb96 / v0.13.0** remains the
consumed checkpoint. Newer observed sibling HEAD3f64692fac7703b45f4f9e121c49ae86bac1fa83
and concurrent mobile changes are excluded. No new portable intake:55 event
sources,2 economy files,8 battle/effect fixtures and prior local ARM fixtures
remain hash-verified. Field inventory **300/0/3,325**, battle **2,137/0/1,900**,
150 actions pending. Expected outputs preserved.
[Exact input hashes](camera-offset-fixtures.json) include common Map10000 and
the five retail map chunks, all imported vector families and ARM fixtures.

Release/all **30 CTest targets pass**. Existing retail suites:327 reconstruction,
302 field,62 walking,792 collision and553 actor checks, zero failures.68 lifecycle
cases prove the live setup, exact boundary and retries. No manual unique total.
All frozen hash/import checks and `git diff --check` pass.

Logs: [build](camera-offset-build.txt), [flag cases](camera-offset-flags.txt),
[offset cases](camera-offset-actors.txt), [live story](camera-offset-story.txt),
[preview boundary](camera-offset-preview.txt), [field inventory](camera-offset-inventory.txt),
[battle inventory](camera-offset-conformance.txt).
[GitHub Desktop Summary/Description](commit-0.1.46.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_map_camera_flag_tests.exe tests/fixtures/field_map_camera_flag_arm.txt
./build/Release/seraph_actor_offset_tests.exe tests/fixtures/field_actor_offset_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/camera-offset-0.1.46.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200
git diff --check
```

Changed files: native actor/runtime/view/camera owners, two focused test/exporter/
fixture pairs, live lifecycle regression, CMake/version and current documentation/
reports. Whole event references/scheduler/reload remain partially conformant as
[the reconciliation](../docs/FIELD_RUNTIME_RECONCILIATION.md) records.
