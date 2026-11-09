# Map 9 screen logo effects in 0.1.200

Map 9's event requests bank 7 entries 2 and 74 in screen mode.
Both records use the original 160-frame reveal with different animation
and image bindings. The field player now draws the scaled and tinted
animation through the shared affine sprite renderer. It also uses the
original centre and rim order and fixed angular step for the 32-point
flash fan. Existing opening and attached effects retain their previous
draw paths. Other effect bindings remain subject to the existing guard.

FFOracle `6352ff8` specifies effect playback in
`docs/formats/effects.md` and the graphics calls in
`ffd/images/graphics3d.py`. Sixteen retail draw profiles matched the
original Android ARM graphics calls and controller state against that
model. The original library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Sixteen sampled native frames matched the ARM-backed software reference
within two RGB levels per channel. The ARM and raster comparison
inputs and logs are under `build/logo-reveal-200`.

Five focused Release tests passed. The new render regression drives both
records through opcode `0x25`, checks the flash and distinct logo
images, consumes the original effect-ready trigger, and verifies
explicit removal and pool cleanup through opcode `0x26`.

## Campaign replay

The 0.1.199 stop at frame 104263 reproduced fingerprint
`7617915276111126702` before the retry resumed from successful-prefix
fingerprint `1611958615202789599`. The authored entry 74 started at
frame 104264 and reached its 160th frame at 104423. Four frames were
rendered through the actual campaign field draw.

At frame 104464 the same map reached event 1, block 7, offset 309.
The next unsupported command is member condition opcode `0x12`.
FFOracle documents the party-wide status-mask update and repair rules
in `docs/formats/events.md`. The new stop replayed with fingerprint
`6879907964666415227`. The completion checkpoint and next-stop files
are under `build/logo-reveal-200/live`.

All nine live save files, including the updated Debug Save, matched
their pre-build hashes. The battle census and ability sweep were
skipped for this field change.
