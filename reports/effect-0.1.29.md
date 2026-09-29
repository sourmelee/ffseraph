# Opening effect validation — 2026-09-29

Baseline: FFSeraph79e749c with the entire uncommitted0.1.28 motor/NPC milestone
preserved. No commits made. FFOracle2d4155d and its concurrent changes were read
only; Opus's c48ae62 effect contract supplies the research.

`./build.ps1 -Retail`: Release and11/11 CTest targets pass. No compiler warnings.
Raw output: `effect-build.txt`. Individual effect results: `effect-conformance.txt`.

| Suite | Passing checks | Failures |
|---|---:|---:|
| Core, retail inclusive |327|0|
| Field, retail inclusive |287|0|
| Walking, retail inclusive |62|0|
| Collision, retail inclusive |792|0|
| Actors, retail inclusive |553|0|
| Motor |581|0|
| Camera |788|0|
| Controller |3226|0|
| Oracle BSC |2137|0|
| Effects |356|0|
| Windows presentation |11|0|

**9,120 unique passing checks.** Retail counts already include CTest subsets.
Effects comprise150 keyframe/draw vectors,200 lifecycle vectors and6 additional
boundary checks. The six-file battle/progression inventory stays2,137 pass /
0 fail /1,740 pending, including all150 whole-action scenarios. No battle action
implementation or expectation changes.

The two new fixtures use the existing lossless FOV1 importer through a separate
effect manifest. `effect-vector-manifest.json` preserves source hashes:

- Keyframe: `45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387`
- Lifecycle: `ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284`
- Original ARM64 binary: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
- Unchanged whole actions: `8734c87db143359d8370a119efe51d43ea03dd6c5e9029ffd7a2aecc4113536c`

Every keyframe byte and draw argument is compared exactly, across each vector's
frame sequence. Lifecycle comparison includes all exported snapshot fields and
uses the real native FieldMachine for scripts. Added checks cover pair exhaustion,
original NULL failures, duration1's indefinite wait, wrong trigger type/record,
and shared trigger-queue overflow. Fixture counts are asserted; none are skipped.

Retail evidence: with confirmation at533, frame659 allocates record0, actors0/1,
objects31/30, controller255, animations1023/1022/1021 and3 texture references.
After the tail, elapsed1/state2/trigger(0x10,0); frame660 resumes event3 block4.
The actual next stop is697/event1/block10/payload417/opcode0x67, with live logo
controller elapsed38. The retained instruction is not acknowledged. Retail
removal is tested separately through0x26, because the live script has not reached
that command. Actors/objects free immediately; controllers/animations free on
the next tick; all3 texture references remain.

Snapshots `../build/diagnostics/opening-logo.png` and
`../build/diagnostics/opening-boundary-697.png` were generated. Logo placement and
preview layout were visually inspected. Live keyboard/monitor behavior was not
assessed. The viewport retains an inspection backdrop; full map/fade composition
is pending.

`effect-pixel-comparison.json` records both phase0/1 comparisons. Native RGBA SHA
is `7881206170e21aba6b49b5586846687e8d15246e8d7102a7fb018501767f9606` for both.
The two phases select identical retail sprite artwork. Against FFOracle's float
canvas,38/245760 pixels differ by one channel level; against the same geometry
and blending with byte storage per draw,0 pixels differ. This establishes the
documented rounding difference, not original GL framebuffer parity. Upstream
fixture expectations and renderer code were never modified.

Current scope and reproduction: `../docs/EFFECT_PLAYBACK.md`. Next implementation
is original opcode0x67 dispatch/mode ownership at the retained scene boundary.
