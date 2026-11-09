# Scripted diagonal walking in 0.1.199

Field opcode `0x68` now runs diagonal walk rows `0x04–0x07` through
the shared actor queue and motor. Each step advances both axes while
using the original vertical facing for animation. The original
destination and collision rules determine whether it moves, waits,
skips, or emits a passive contact. The actor still emits the ordinary
movement-end trigger when the queue finishes.

FFOracle `6352ff8` identifies the command family in
`docs/formats/events.md` and specifies the contact trigger in
`ffd/field/hits.py`. The [exporter](../tools/export_diagonal_actor_walk_arm.py)
runs original Android `MoveScript` and `MoveCharaEvent` against library
SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The [36 ARM fixtures](../tests/fixtures/diagonal_actor_walk_arm_199.txt)
cover all four directions, intermediate frames, arrival, locked facing,
clamping, wrapping, terrain refusal, actor blocking, and both contact
and completion triggers. The fixture SHA-256 is
`7e12e6692d03805d8dcf5fe36dc17fd8ee0bc44c86dcf02f71a19b57897e1040`.

A read-only pass over the Android event packs found 308 diagonal rows
in 124 queues across 30 maps. Thirty rows are inside a jump sequence.
This milestone implements direct walking. Diagonal jump lookahead
still has its existing implementation boundary.

## Campaign replay

The archived 0.1.198 stop reproduced fingerprint
`17465405506814624150` at frame 102461 on Map 1400. The retry resumed
from successful-prefix fingerprint `16436417857166737075`. Actor 2
completed the two southeast walks in the original event queue.
The first took 14 frames from tile (12, 8) to (13, 9). The speed
command between them shortened the second to six frames, ending at
(14, 10) on frame 102481.

The ordinary route continued through Maps 1009 and 0 to Map 9. At
frame 104263 it reached the existing field effect binding guard for
bank 7, entry 74, variant 0. The new stop has fingerprint
`7617915276111126702`, reproduced on replay. The continuation and
its saved stop are under `build/diagonal-walk-199/live`.

All ten focused Release tests passed, including the original queued
jump story regression. All eight live save files matched their initial
hashes. The last measured learned-ability count is 107/211. The
battle census and Debug ability sweep were skipped for this field change.
