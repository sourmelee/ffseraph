# Opening key-wait validation — 2026-09-29

FFSeraph baseline79e749c with all existing0.1.28 and0.1.29 work preserved.
No commits made. FFOracle remains at2d4155d with concurrent dirty work, read only.
Its local package and README currently report0.11.1. The174-test0.11.0 release
check remains historical evidence in `action-intake-0.1.26.md`; it is not a test
count claimed for the present concurrent FFOracle checkout.

Release build and12/12 CTest targets pass. `key-wait-build.txt` contains the full
build and retail run; `key-wait-conformance.txt` contains individual CTest output.

| Suite | Passing checks | Failures |
|---|---:|---:|
| Core, retail inclusive |327|0|
| Field, retail inclusive |290|0|
| Walking, retail inclusive |62|0|
| Collision, retail inclusive |792|0|
| Actors, retail inclusive |553|0|
| Motor |581|0|
| Camera |788|0|
| Controller |3226|0|
| Keyboard wait |580|0|
| Oracle BSC |2137|0|
| Effects |356|0|
| Windows presentation |11|0|

**9,703 unique passing checks, zero failures.** Retail totals include their
CTest subsets. The battle/progression inventory is still2,137 pass /0 fail /
1,740 pending, including all150 whole-action vectors. No battle actions added.
The350 upstream effect records and their expected outputs are unchanged.

## Reference provenance

`field-key-wait-arm.json` records576 original ARM cases, seed20260929:512 polling
chains plus64 opcode packets. NULL guard enabled, no unexpected calls. Explicit
seams: a supplied zeroed touch object and overflow logging. This verifies the
keyboard path with global3 as the wait destination, not touch or every variable
bank. Mode scheduling uses the original decompile; it is not included in these
576 ARM records. Four local boundary checks bring the key suite to580.

- Binary SHA256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
- Key-wait fixture SHA256: `8ebca5742cf5b6e81ddc7a68fe9ad2e229d79924780d22d815641c9b84082ef0`
- Whole-action SHA256 unchanged: `8734c87db143359d8370a119efe51d43ea03dd6c5e9029ffd7a2aecc4113536c`
- Effect keyframe SHA256 unchanged: `45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387`
- Effect lifecycle SHA256 unchanged: `ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284`

## Executed opening route

The prior milestone's opcode0x67 boundary is now identified as a key wait with
same-scene mode0x20100, not a map dispatch. Explicit initialized mode and keyboard
providers service it at697. With no input, polling writes zero to global3 and the
logo stays live. Confirm at700 writes16 and resumes the original script; its0x26
removes the logo at737. Actors, objects and controllers/animations are released
through their existing ownership path. Three texture references remain retained.
The next explicit unsupported request is0x25 at748/event4/block3/payload1212.

Generated and visually inspected `../build/diagnostics/opening-key-wait.png`
(counter750, live logo and confirmation prompt) and
`../build/diagnostics/opening-after-logo.png` (counter748, logo removed, retained
unsupported effect request). Snapshot inputs are explicit; no auto-confirmation
exists in interactive mode. Live keyboard/monitor behavior was not assessed.
The blue inspection backdrop remains; full map and fade composition are pending.

Next: inspect the retained next effect's existing asset/contract evidence and
implement its required resource/draw binding. Do not repeat Opus's delivered
effect7/72 evaluation/lifecycle research or bypass unsupported services.
