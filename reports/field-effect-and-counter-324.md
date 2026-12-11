# Field effect variants and currency counter in 0.1.324

## Automatic stop #1050

File 14's route produced the Map 441 stop in 0.1.323. The exact journal
had expired, so the reproduction used the launcher's untouched Map 440
`recovery-02.ffsave`. The copied route reproduced the error at frame 1907575.
The player's capture recorded it at frame 1907586.

The script asks for variant 1 of effect 4/98, which contains no variant
entries. Original `EffectPlay` uses the base effect when the one-based
selector is outside the table. The field binding now uses the same range
check as the controller and still rejects real environment-colour variants
until the field renderer owns them.

The map-event scan read 1,679 maps and 999 AddEffect commands from each
of Android 1.1.9 and 1.2.0. All four nonzero field-effect selectors
request 4/98 variant 1.

| Story bank | Map | Event | Block |
|---|---:|---:|---:|
| 10 | 441 | 8 | 45 |
| 10 | 441 | 9 | 68 |
| 10 | 1150 | 9 | 196 |
| 11 | 100 | 9 | 170 |

Original ARM ran the effect with equivalent fixed screen endpoints and
selectors 0 and 1. Controller keys, triggers and ownership agreed across
63 frames. The original binary SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The fixed-position packet for selector 1 was
`2504620104010200a000780200a000780f`. Native attached rendering uses the
Map 441 packet and checks its six animation owners, visible pixel equality
and teardown.

The copied prefix restores at frame 1907575 with state fingerprint
`17463427636508000142`. It renders the effect at frame 1907597 and
continues into the following dialogue. Two identical 220-frame runs end
at frame 1907795 with fingerprint `8095988040025152554`. Restoring the
original recovery slot separately also reaches the dialogue.

## Mysidia Fang Point window

In story bank 10, Map 302 event 4, the Gnome starts held effect 7/45 at
the screen origin. The retail art supplies the background and the bottom
and right edges against the screen boundary. The event displays the
balance through a separate field sentence at `(4,4,128,52)`. In adaptive
mode, the scene and UI can use different origins and pixel scales, so
the edge art and amount can separate.

The adaptive renderer draws a complete counter frame and anchors its
scripted text on the same UI layer. The asset scan found 12 uses of the
same origin packet, including the other Fang Point counters and casino
counters. Two other 7/45 calls use a distinct position and draw order.
The Original display mode retains the retail edge art.

The reproduced exchange menu shows the complete counter at 1920×1080
(16:9), 1280×960 (4:3) and 1280×1024 (5:4) with field zoom at 2× and UI
scale at 1× or 2×. For Original presentation, the 640×384 game image is
pixel-identical to the same 0.1.323 capture. The native effect contracts,
Android and Mobile screen animation tests, desktop layout geometry and
native save contracts pass.
