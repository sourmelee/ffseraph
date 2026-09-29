# Motor / NPC validation — 2026-09-28

Baseline: clean FFSeraph79e749c. Previous work was committed externally and
preserved. No commits made during this continuation; FFOracle not edited.

`./build.ps1 -Retail` passes: Release,10/10 CTest targets and all five
retail-inclusive executables. Raw output: `field-motor-build.txt`.

| Suite | Passing checks | Failures |
|---|---:|---:|
| Core, retail inclusive |327|0|
| Field, retail inclusive |280|0|
| Walking, retail inclusive |62|0|
| Collision, retail inclusive |792|0|
| Actors, retail inclusive |553|0|
| Motor |581|0|
| Camera |788|0|
| Controller |3226|0|
| Oracle BSC |2137|0|
| Windows presentation |11|0|

Total8757 unique passing checks. CTest subsets are included in retail totals;
576 ARM motor cases are included in581, not additional checks. Oracle inventory
remains1740 pending, including all150 whole-action cases.

Motor fixture SHA-256:
`7359a4fe3af5b48369daacbdca55674c0e9455d14fac9b4a94d5ffb98ef7e863`.
Original execution has no helper stubs and uses the release NULL guard. Full
actor state plus destination, running result and animation sequence/phase/rate
are compared. See `field-motor-arm.json` for binary hash and scope.

NPC inspection snapshots were generated and visually inspected at
`../build/diagnostics/npc-spawn.png` and `../build/diagnostics/npc-talk.png`.
Spawn is cell6,10, pixel208,336; approach route UUULLU stops at4,7, pixel144,240,
five completed steps. Interaction selects event2. No dialogue/story execution
is claimed. Hidden-NPC initial pixels equal the original one-player fixture.
Live keyboard input/flicker was not measured by these headless checks.

The existing retail field suite preserves the exact frame659/effect0x25 opening
boundary. No effect research was duplicated and no battle action expectations
or implementation were changed.

## Delivered effect contract review

At final review, FFOracle had advanced externally from5f5af6f to2d4155d; commit
c48ae62 delivers Opus's `docs/development/contract_opcode_0x25.md` and expanded
`docs/formats/effects.md`. Both were read. FFOracle has concurrent unrelated
working changes; none was edited or reverted. The earlier174-test release check
applies to5f5af6f, not a new test run of this later checkout. Action fixture SHA
remains `8734c87db143359d8370a119efe51d43ea03dd6c5e9029ffd7a2aecc4113536c`.

Next implementation is the opening effect lifecycle and per-tick layer playback.
The contract specifies creation/evaluation and trigger(0x10,0) on659, wait15
release with same-call script continuation on660, then persistent looping until
explicit0x26 removal. Ownership includes borrowed actors, ordered controller pools
and three retained texture references. Duration2 is not a removal deadline.
Per-tick layers use animation IDs3,0,1 and phase0/1. The draw-call contract is
ARM-verified upstream; final rasterization remains decompile/preview evidence.

New fixture inventory inspected read-only (not imported or natively replayed):

| Fixture | Cases | SHA-256 |
|---|---:|---|
| effect_lifecycle_vectors.json |200|`ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284`|
| effect_keyframe_vectors.json |150|`45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387`|

Both declare the pinned binary hash above. These350 cases are outside the current
six-file import inventory; native totals and1,740 pending are unchanged.
