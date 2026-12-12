# Field script key queries and Lufenia entry

Stop 1211 occurred at frame 2174758 on story bank 11 Map 1, event
11 block 2, payload offset 258965. Recovery 1210 cold-loads from
Map 502 into this same event. FFSeraph 0.1.325 reproduces the error
after the first field tick, before any additional input.

The event reads `GetReferenceEtc(0, 4, 1)` and uses the Confirm press
to enter the staged Lufenia scene. Original ARM dispatches indices
0, 1 and 2 to held, trigger and repeat masks respectively. All three
use the original eight-entry field-script mask table. The runtime
now supplies the press edge and the original four-tick repeat delay
through the same translation used by the held query. Older archived
reference stops keep their recorded boundary.

The Android retail map and common-event scan counted 64 held-key
reference sites, 20 press-edge sites, and no direct repeat references
in the conditional and variable-assignment opcode census. The
press-edge sites include the Lufenia entrance, a common event,
and repeated encounters on the late-game maps 1405, 1452 and 7777.

The original 1.1.9 and 1.2.0 ARM binaries returned identical masks over
37 input frames. The harness called their native `SetKeyData`,
`GetReferenceEtc`, and key-query routines. Focused C++ coverage checks
the hold, press, repeat delay, release, and multi-button sequence.

The recovered route stayed on Map 1 for 12 neutral ticks, separately
handled a Confirm press that boarded the ship, and reached Lufenia
on Map 600 when Sol walked north. Formation 21 (Imperial Elites)
completed through live battle commands and returned to Map 502 at
frame 2178729, state `8151413135479117450`. The bounded exact
checkpoint at that endpoint also rendered in the desktop game.
The source save, the archived reproduction and these traces are under
`build/lufenia-stop-1211`.
