# 0.1.26 stabilization — 2026-09-28

Code baseline: FFSeraph8f9a6f2 (clean before this documentation/report refresh).
Previous commits b2b48dd field collision and dde5bf8 walk preview are preserved.
FFOracle dd0ae2f and FFSmith189e0ce were clean and untouched. No native code,
fixture expectations, asset or upstream file was changed during stabilization.

Release build succeeded. `./build.ps1 -Retail` ran all8 CTest targets successfully,
then all four retail-inclusive executables. No failures or unsupported-boundary
workarounds were introduced.

| Suite | CTest checks | Retail-inclusive checks | Failures |
|---|---:|---:|---:|
| Core reconstruction |264|327|0|
| Field/runtime |241|280|0|
| Walking |31|54|0|
| Collision/interaction |786|792|0|
| Camera |788|same|0|
| Controller |3226|same|0|
| FFOracle BSC |2137|same|0|
| Windows presentation |11|same|0|

Retail-inclusive counts include their CTest subset. BSC inventory separately
reports1590 pending cases;150 new whole-action cases remain upstream, not imported.
Total unique checks across these suites:7615, all passing. All five imported
file hashes match current upstream bytes. The saved manifest/conformance report
had older hashes: compared with FFOracle d0f752d, each JSON changed only its top-level
`schema` metadata; vector inputs/expected outputs are equal. Both saved reports
were refreshed from the current import/native replay, with no fixture edits.
Collision's768 vector worlds contain5376 original ARM calls; they are not5376
additional native test cases. Its prescribed appearance/destination services are
documented in `field-collision-arm.json`. Camera768/controller3216 ARM reference
cases likewise sit inside their suite totals.

Reproduction from FFSeraph (use the configured Python interpreter):

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_walk.exe ../Android/proper_obb --snapshot build/diagnostics/field-walk.png --scene build/diagnostics/field-walk-scene.png
./build/Release/ffseraph_walk.exe ../Android/proper_obb --route UUUUUUUU --snapshot build/diagnostics/field-walk-wall.png
./build/Release/ffseraph_walk.exe ../Android/proper_obb --route UUUUUUUR --snapshot build/diagnostics/field-walk-turn.png
python -B tools/compare_walk_oracle.py
python -B tools/audit_binary.py
python -B tools/audit_field_binary.py
```

All completed successfully. Snapshot output initially encountered sandbox write
denials; the same commands were rerun successfully with approved file access.
Spawn: cell6,10/pixel208,336/sequence1. Wall: cell6,3/pixel208,112/tick48,
7 completed steps/sequence5. Blocked turn: same cell/tick/steps, sequence4.
Pixel comparison:0 changed of245760; native and reference RGBA SHA-256 both
`0897088ea4f2ecac1b50b6585505b6234f15a222e8e9764bc2133be74820aa0d`.
Both original binary audits pass. This does not measure live monitor flicker.

The retail field suite verifies explicit confirm at533, narration completion and
subsequent waits to659, then retained event3/block3/payload922/effect0x25. Parsed
effect resources are available; live effect objects/wait completion are unsupported.
That expected boundary is a passing contract, not a playable opening claim.

Raw build output: `build-and-tests.txt`; individual CTest output is also in ignored
`../build/Testing/Temporary/LastTest.log`. Pixel/audit reports retain their existing
paths. `../HANDOFF.md` is the authoritative next-step and Opus/Astra ownership record.

## Commit-ready handoff diff

The implementation is already committed through8f9a6f2; do not recommit or revert it.
Commit exactly these ten paths relative to FFSeraph as the documentation/validation
checkpoint (suggested message: `Document stabilized 0.1.26 and scoped Oracle handoff`):

- `HANDOFF.md`
- `CHANGELOG.md`
- `docs/PROGRESS.md`
- `docs/CONFORMANCE.md`
- `docs/FFORACLE_RECONCILIATION.md`
- `docs/CHECKPOINT_0_1_19.md`
- `reports/build-and-tests.txt`
- `reports/oracle-conformance.txt`
- `reports/oracle-vector-manifest.json`
- `reports/stabilization-0.1.26.md`

`git diff --check` passes. No code/fixture change awaits commit; no commit was made
during stabilization. Snapshot outputs and transient build files remain ignored.
