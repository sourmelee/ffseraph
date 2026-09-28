# Field actor validation — 2026-09-28

Continued from FFSeraph dbf43ec plus the uncommitted action-vector intake, which
was preserved. No commits made. Final FFOracle HEAD remains5f5af6f, clean and
untouched; action-vector SHA remains8734c87db143359d8370a119efe51d43ea03dd6c5e9029ffd7a2aecc4113536c.
No delivered effect contract was found on the final local check; Opus still owns it.

`./build.ps1 -Retail` succeeds: Release build,9/9 CTest targets, and all five
retail-inclusive executables. Raw output: `field-actors-build.txt`.

| Suite | Passing checks | Failures |
|---|---:|---:|
| Core, retail inclusive |327|0|
| Field, retail inclusive |280|0|
| Walking, retail inclusive |54|0|
| Collision, retail inclusive |792|0|
| Actors, retail inclusive |553|0|
| Camera |788|0|
| Controller |3226|0|
| Oracle BSC |2137|0|
| Windows presentation |11|0|

Total8168 unique passing checks. The actor suite's536 CTest checks are included
in553, not added again. Its512 ARM reference records are likewise included.
The oracle separately inventories1740 pending records, including all150 actions.
The existing field regression still verifies the opening stop at659, event3/block3,
payload922/opcode0x25 after explicit narration confirmation at533.

New fixture SHA-256:
`8a68b328bb46354fcf363a22f0fe93308e91beecbe2381bb1b90fa37bba7c1e0`.
`field-actors-arm.json` records pinned binary, input seed, case categories and
all accepted seams. Every original run used the NULL guard and zero unexpected
callee/low-address accesses. SetAnimeID is a prescribed sequence/phase-reset
service; native preserve-phase behavior, full actor words and rate writes are
compared. This is not full native animation-controller execution.

Integration checks include real room501 event2 header/image, explicit appearance
flags, same-pass script refresh, correct boot1 talk trigger, no talk from a bump,
hidden-image retention and image sharing, registry capacity, live palette binding,
missing-service refusal and retry-safe actor appearance state. The retail talk
body is replaced with a tiny test script; this is not the retail conversation.

No actor renderer, autonomous/scripted motor, global RNG stream, map transition
or opening effect playback is claimed. Existing preview remains a one-player
inspection fixture. See `../docs/FIELD_ACTORS.md` for implementation and next steps.
