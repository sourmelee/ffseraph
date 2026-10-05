# View tail and live Map100 entry — 0.1.42

2026-10-05. Starting HEAD: `64540a9678ed3f4cfa76f3664b9b71a03aa4c08f`,
clean0.1.41 checkpoint. Ending HEAD is the commit containing this report;
inspect `git log -1`. No upstream source edits or pushes.

## Exact live corridor

Start:833 / Map101 / event261 / block13 / payload2591 / opcode0x5e,
`5e00ffff000000000000`. Finish: **1083 / Map100 / event1 / block0 /
payload2490 / opcode0x07**, `07000000012c` (AddMoney300, unexecuted).

DungeonReset writes persistent[-1,0,0,0] game state and clears/fills its parameter
scratch in the verified order. The following0x42 schedules view mode1. At the
end of the actual833 main frame, minimap texture110 is created from Map101's
real tile/chip/color data:27x45 logical,32x64 padded. The actor, scroll/far,
fade/effect/palette owners all remain the ones established by LoadMap101.

Actor8's first tail tick moves pixels400,1104→400,1102. Fourteen upward walks
finish at1028, tile12,20/pixels400,656;0x14(slot7) is queued for the next event
pass. Its owner wait releases; existing timer/fade/call code continues. At1081
common0x104 requests`100,0,1,1,0,0`. At1082 the actual pending request follows
ReleaseProcess→InitInit→MapSelectReset→LoadMap100; Map100 is installed before
the next main frame. No unsupported op was skipped or synthetic scene loaded.

The same scene, bank, actor registry and resources persist. Old Map101 actor
animation data expires. Map100 has4 local events +26 commons, player125/member0
at layer0/tile1,1/pixels48,48/direction0, NPC2 at13,9 and NPC3 at13,10. Actual
image slots and animation bindings are printed in the story log; shadow resources
111(image1)/112(image2) remain owned. Persistent DungeonReset state and texture110
survive map release; original ReleaseMiniMap is empty. The unsupported0x07 is
retained after UpdateEventAppear; retries preserve every actor and far-work word.

## Implementation and evidence

`FieldMachine` decodes0x5e from frozen `ffd/field/vm_ops.py`, requires its game
state owner, preserves a,d,b,c parameter order and writes a,b,c,d. Twelve portable
DungeonReset cases replay those owned outputs, scratch and bank preservation;
other original memory projections are not claimed.

`FieldViewServices` schedules0x42 from current mode. `FieldStoryRuntime` commits
view change after ModeMain, builds minimap pixels through `FieldResources`, and
executes native far accumulation before existing far clocks. Read
[FIELD_VIEW_TAIL.md](../docs/FIELD_VIEW_TAIL.md) for exact source references and
pixel/scroll rules. No timers/menu/save/BG/player input or whole-frame claims.

184 new isolated original ARM records:128 far scroll (including signed overflow,
zero period and wrap correction),32 deferred view requests,24 minimap pixels/wrap
arguments. Far/view use no helper stubs. Minimap runs native CPU loops, with
prescribed platform allocation/GPU methods; no native GPU-rendering claim.
Original binary SHA256:
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
New fixture SHA256:
`c0b69181beb6b508408fa6cf87f0e87b0966c86a05b52fda3bb447bea247fe08`.
[ARM seam report](field-view-tail-arm.json) records the exact prescribed services.

## Frozen intake and validation

FFOracle0.13.0 / tagv0.13.0 / commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96` remains the exact release pin.
[Manifest](field-runtime-0.13.0-manifest.json) covers55 frozen reference files.
New sibling untracked mobile work observed on October5 is excluded.
VM-op200 joins the previous ten families. All eleven lossless transports and
expected outputs are preserved: **0 passing/0 failing/2,625 pending**. The twelve
isolated DungeonReset checks do not promote full-family passes.
VM-op SHA256:`aa99b35a7db6dbf58bd8cf0077a6282c2fb7a79b60df53a5b133ce3a2a0e5227`.

- Release/24 CTest targets pass;196 view-tail/DungeonReset checks, zero failures.
- 68 lifecycle cases include both actual map transitions, full actor8 movement,
 original request words and retained-boundary retry preservation.
- Retail327 reconstruction/302 field/62 walking/792 collision/553 actor checks,
 all zero failures. No combined unique-test count inferred.
- Battle inventory2,137 passing/0 failures/1,900 pending, all150 actions pending;
350 separate effect cases. The frozen eight-file hashes remain unchanged.
-`git diff --check` and all frozen source/import/hash checks pass.

Logs: [build](view-tail-build.txt), [native contracts](view-tail-tests.txt),
[story](view-tail-story.txt), [preview trace](view-tail-preview.txt),
[field inventory](view-tail-inventory.txt), [battle inventory](view-tail-conformance.txt),
[all fixture hashes](view-tail-fixtures.json).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_view_tail_tests.exe tests/fixtures/field_view_tail_arm.txt build/event-oracle/field_vmop_vectors.fov
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map100-0.1.42.png --tick 1600 --confirm-tick 533 --key-tick 700 --key-tick 800
git diff --check
```

Regenerate isolated ARM evidence with existing Python runtime and
`-B tools/export_field_view_tail_arm.py`. Keep expectations unchanged.

Changed files: view/runtime/resource/story ownership; version/CMake; native
test/exporter/fixture; event importer/inventory; live regression; current
handoff/progress/changelog/readme/conformance/map/actor/reconciliation docs;
validation reports and [GitHub Desktop text](commit-0.1.42.txt).

Next0x07/AddMoney300 is ordinary implementation from the existing party/economy
contract. The first battle has not been reached. No new Opus question.
