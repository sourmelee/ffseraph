# Altitude-changing field jumps in 0.1.236

The field actor jump planner now folds altitude commands 0x0c and 0x0d
into the jump before its first frame. The motor interpolates the signed
altitude displacement alongside horizontal movement and the original
parabola. It snaps the landing height and keeps the original collision
layer, queue end markers, and release behavior.

FFOracle `94b763edcf02af689f900c1cd165d3afc747d149` identifies the
`GetAfterPositionOfJump` constant at 0x5b. The Android
`GetAfterPositionOfJump`, `SetCharaAction`, and
`MoveCharaActionOfJump` routines establish the interpolation and packed
height behavior. The new fixture captures 48 synthetic profiles through
315 calls to the hash-pinned original ARM executable. It compares full
actor and animation controller state, command storage, owner release,
triggers, and RNG. It covers ascent, descent, limits, unaligned starts,
horizontal movement, and zero-parabola jumps.

Fixture SHA-256
`fc275300f348d4b017914e07a8202602343369657660ea7933107cfce1095dc9`.
Original ARM library SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The 512 existing queued-jump and 256 existing actor-jump fixtures
remain intact. Eight focused CTest cases passed, including the older
live jump story and historical checkpoint replay.

## Live reproduction

The controlled Map 2603 entry uses copied recovery 518, SHA-256
`8a0c6aea3bdd5d459f291e58d6c1818611581fc3d57e7b7804155b448b71f3d6`.
After Formation 145, actor 15 starts the Map 3100 jump at frame 320871
at (91, 23), Z 63. The jump travels eight cells west and descends two
altitude cells. Both asset sets land at frame 320914 at (83, 23), Z 0.
Event 15 reaches block 74 and the scene transitions through Map 3101
to Map 2900 at frame 321355.

The Android and Mobile runs wrote identical direct recovery files before
the Map 2900 transition. The files and input logs are in
`build/jump-236`. Recovery SHA-256
`994dffa2529f528c5b17f1588d008a3579c76f0323e23d397e1772befff3322f`.
All 25 existing save files matched their pre-test hashes.

Replaying that recovery with sentence confirmations completes Map 2900
and enters Map 2901 at frame 322655. Both launchers then stop at event 2,
block 3, offset 571 on screen effect 7/73 at frame 322715. The matching
runtime fingerprint is `12160526660398898629`, with 55956 RNG draws.
This request uses screen coordinates for both endpoints and three type-3
animation layers. It reaches a distinct screen-effect admission boundary.

The ordinary Save 8 route remains at controllable Map 2517. The retail
scenario-0 scripts name Map 3000 in Map 2517 event 6 and the Map 3001
return exit. Event 6 has no walking trigger. The ordinary launch path
into that event remains unverified.
