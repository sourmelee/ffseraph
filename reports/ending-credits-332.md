# Ending and credits from File 24

The copied File 24 route defeated Elgo and Chaos Elgo, escaped the
World of Nil via the original bridge events, and played the epilogue.
On 0.1.331 the next neutral input at frame 2791786 in Map 1405 refused
the first attached credit sheet, bank 7 entry 136. The failed attempt
and replay input prefix are under `build/final-24/epilogue-331`.

Original `MtxEfcData::Draw` places a type-1 texture crop at the centre
of its effect layer and draws it through the current matrix. Attached
type-1 images now use the affine rasterizer already used for animation
parts, including the layer tint, blend and owned texture. The old
attached-effect boundary remains available to archived replays.
Four focused Release field-effect tests passed. The new test uses the
first credit sheet, isolates its image pixels from the circle layer,
and checks texture references and controller release.

Replay from the failed frame played all eight sheets and the closing
cards. The field raster at frame 2807386 shows **THE END**. The sentence
owner emitted credit text during the sequence. The final card's timed
hold completed before the test sent Confirm. The runtime reached the
post-credits prompt at Map 1401, then returned to title at frame 2807905
with story fingerprint `200038179538874734`. Local frames and logs
are under `build/final-24/credits-332` and `build/final-24/title-332`.
This uses automated normal inputs and the game's renderer. Audio and
full desktop overlay playback were outside this verification.

The retail completion-data prompt is present. The numbered save page
hits the existing scripted-save restriction for bank 14, Map 1401,
event 1. The replay closed the page without writing a completion file.
Preserve the captured host request when verifying the original load
destination. Portable File 25 is the verified pre-Chaos Elgo save.
