# Unbound attached animation layers, 0.1.306

During the castle escape, Map 1140 event 17 block 38 starts an effect on
the actor at both endpoints. Effect 6/8 contains three type-3 layers with
bank and entry `-1`, and two type-3 animations from 4/43. The original
allocator leaves negative references unbound. The field validator now
accepts those layers. The shared renderer already draws only bound
animations, and the archive replay retains the original validation path.

The hash-pinned original Android allocator ran the retail asset in a
coordinate-owned test, keeping the six layers and allocating two animation
controllers. The field attachment suite passed its 90 original
projections. A retail-shaped actor attachment test rendered the full
duration and checked that only two layers acquired animation controllers
and that teardown released all allocations. The ARM allocation script and
log are in `build/campaign-file2/v306/unbound-effect-arm.py` and
`unbound-effect-arm.log`.

Both asset sets restored state `13812067982642161998` at frame 1622429,
rendered the resumed scene and started Formation 158 at frame 1622827.
The next boundary is Shango's Voltage Cross, spell 470. Both stopped at
frame 1623777 with matching state `17040129607519316353` and neutral retry.
The saved continuation is `build/campaign-file2/v306/escape-android/stopped-session.ffsave`,
SHA-256 `6174392ec977b67a4fca0eca80d6b5867aec5e0aa7f3506c8ca735f4bb885cd2`.
The encounter reached its spell admission gate. Its result has not been verified.
