# Original screen controllers and real story return path - 0.1.49

2026-10-05. Starting HEAD **71236a81bd2933fc667c607d84340ec65bbe3afd**
(clean0.1.48). Ending HEAD is the commit containing this report. Initial turn HEAD
was d4c018385635516c61d54a08c11e92d26c53e220; each milestone is independently
committed. No push or FFOracle/FFSmith edits.

Start **2618/Map300/event4/block6/payload4574/opcode0x2c**, packet
2c01000000040006000002010700. Finish **3436/Map300/event5/block9/payload4834/
opcode0x68**, packet **680004000430313031**. Actor0/slot1/owner5 requests four
jump commands30/31/30/31; first0x30 refuses before actor/queue commit. Retries freeze
exact PC, all actor words, far work and persistent owners. Next is ordinary native
actor implementation, not an Opus research blocker. No encounter/battle yet.

## Implementation and authority

[Screen contract](../docs/FIELD_SCREEN.md) records canonical/source behavior and
provider limits. Native ScriptShake preserves existing phase/stale word15, decodes
signed periods/duration and unsigned masks/targets, clears selected fields and
builds original actor target masks. Duration0 cancels its wait. The motor follows
signed32 wrapping/period/ramp/wave math, offsets halved toward0, original elapsed
completion and type15 trigger timing. Wait-kind14 observes the shared queue without
consumption; generic acknowledgement refuses absent screen ownership.

Native per-frame shake runs after message/sentence and before scroll/far. Existing
InitInit clears the same shake owner on map loads. Fade ownership now includes
flash color/count and original countdown/clear/trigger behavior. Flash setup0x2b
remains unsupported. Whole frame/scheduler parity is not claimed.

All300 complete frozen field_screen vectors genuinely pass native replay. Every
16-word shake and9-word fade/flash state, ordered/capacity-limited triggers,
prescribed helper names/arguments, random draw counts and overflow diagnostics
match unchanged ARM outputs. The native inventory executes this replay, promoting
screen only after success. Sine/parabola/GetRand answers are explicit portable
presentation/stream seams; the live host receives no synthetic answers. Current
live wave0 is triangle and requires no helpers; other live waves stop explicitly
until original providers are attached.

64 additional original MoveScript/ScriptShake setup records execute all native
helpers, no stubs/NULL accesses, checking other field/actor memory and all20 script
result words. Native compares all16 work words/target masks and the typed wait;
it does not represent the full17-word VM frame. One grouped ownership/wait test
covers completion latency, non-consumption, duration0, truncation and missing-helper
atomic refusal.365 focused checks pass separately; no combined unique total.

FFOracle **35d1207868f7ef3b072d0d529b5b08a56b4bdb96 / v0.13.0** remains the
checkpoint. Canonical events.md and ffd/field/screen.py are already frozen. A single
committed tools/event_oracle.py is additively frozen for the synthetic presentation
answers used by these vectors, [source manifest](field-screen-source-manifest.json).
It is not taken from dirty sibling work. Screen source SHA256
**6d146b25b19f0c67a900ecb2ec3436b4f25692c03d7f85d0bc94fbf32e125db4**.
Setup SHA256 **c979393851bfebb1a155b45a80d0b4a056b7a7232236d472004e2aaaed236236**;
binary4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e.
[ARM setup scope](field-shake-setup-arm.json).

## Actual live path and owners

At2618 the original packet starts steady triangle, amplitude4/period6 X,
0/period2 Y, duration0/flags7. Its wait cancels; first tail has phase1/offset2,0
while root4 begins its following60-frame wait. Explicit confirmations3000/3200
continue the actual event path. Pending words **1,0,0,1,0,0** occur **3205**,
loading Map1 **3206**, generation8. Then **300,0,1,2,0,0** occur **3371**,
loading Map300 **3372**, generation9. Both use the same original release/init/
select-reset/load order, clearing shake at initialization; no synthetic map scene.

Final Map300 owns7 locals+26 commons, actual actors125/0/1/2,65 shadows and
resource111/112 images1/2/palette0/one reference each. Player125/member0 is layer0/
tile1,2/pixels48,80/direction0, hidden and collision-disabled (flags0x803). NPC0
is13,24/pixels432,784/sequence1/state2 with no started jump queue; NPC1 is13,1 and
NPC2 is21,24. Real image/animation/resource registry identity, initial party,
wallets[300,0],bag0/stock418=0 and shared inventory/catalog remain proven.
No3436 actor/view tail or jump action has executed.

## Checks and exact pins

Release/all **33 CTest targets pass**; retail327 reconstruction,302 field,62 walking,
792 collision and553 actor checks pass.68 lifecycle cases prove the opening to the
new exact boundary. No manual unique count. Field **600 passing/0 failures/3,225
pending** across16 lossless transports (message+screen pass). Battle **2,137/0/1,900**,
all150 actions pending,350 separate effects unchanged. No new portable intake.

All58 frozen source files,8 battle/effect files,local ARM fixtures/import manifests,
seven retail map chunks and boot catalog verify. [Exact hashes](screen-fixtures.json).
Newer sibling3f64692fac7703b45f4f9e121c49ae86bac1fa83/mobile work is excluded;
expected outputs preserved and `git diff --check` passes.

Logs: [build](screen-build.txt), [screen/setup cases](screen-tests.txt),
[live path](screen-story.txt), [preview boundary](screen-preview.txt),
[native inventory](screen-inventory.txt). [GitHub Desktop text](commit-0.1.49.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_screen_tests.exe build/event-oracle/field_screen_vectors.fov tests/fixtures/field_shake_setup_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/screen-0.1.49.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200
git diff --check
```

Changed files: new native screen module, runtime/wait/fade/header and story
integration, complete portable replay/inventory and setup ARM exporter/fixture,
focused screen/live tests, CMake/version and current documentation/report/hash/
source-manifest/log/commit-text set. No new map lifecycle teardown/no-op phases.
