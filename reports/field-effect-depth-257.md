# Flat field effect depth and stop #748

On 2026-11-23, FFSeraph 0.1.256 reported a presentation stop at frame 867596
on Map 300. `stop-04.meta` and `stop-04.txt` contain the error and fingerprint.
The bundle has `replay 0` and `before 0`. Verification uses a private copy of
recovery #747 from frame 866471, Map 303, with SHA-256
`ce3464aef39cda41f3a387782dc9b55d246d30df60020b3e3c2f5b79ae932252b3`.
Walking and confirming the existing Map 300 interaction reproduces the same
error in 0.1.256 at frame 867528. The earlier frame reflects the recorded
probe inputs and headless text layout.

Map 300, story bank 4, event 28 starts field effect 4/23 at block 7. Its draw
stream includes local Z = −1. The field effect player previously refused any
nonzero Z. The flat projection has an identity view basis and orthographic
near/far distances of 0 and 1024. Eye-space Z in [−1024, 0] is visible, and Z
does not change screen X/Y. The field sorts draw entries separately and
disables depth testing before dispatch. FFOracle documents this in
`ffd.field.field_view.set_2d_view` and `ffd.field.field_frame.draw_map_all`.

The renderer now composes Z translation and scale alongside the existing XY
transform and clips the resulting drawable. A parent outside the clip planes
can still have a child inside them. This is a flat-view correction. The
experimental perspective view still falls back to flat mode for active field
effects. Original ARM projection matrices match FFOracle at Z = +1, 0, −1,
−1024 and −1025 with the hash-pinned Android library
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The fixed Android and Mobile probes each render 59 active effect frames, 58
with visible effect pixels, and five expanded views. Both reach controllable
Map 900 at (29,16), frame **867613**, runtime fingerprint
**18315299318958023028**, RNG draws **201346**. Render passes preserve the
runtime fingerprint. The old effect-start session also verifies its original
fingerprint **17658612130026301011** and renders with the fixed executable.
The new Map 900 session cold-restores its matching endpoint and renders.

The Release build and eight focused CTests passed, covering depth composition
and clipping, field effect attachments, campfire routes, field rendering,
screen filters, and historical title checkpoints. Seven FFOracle matrix and
field-view tests also passed. The full 326-case suite was last verified on
0.1.256. Results for this change are in `focused.log` and `oracle.log`.

Local evidence is under `build/depth-257`. `after-mobile/continued.ffsave`
is an ordinary continuation from the probe. `before/effect-start.ffsave`
and `after-mobile/continued-session.ffsave` use headless layout 10.
The original stop bundle, recovery save and 36 protected save files were
hash-checked. The main Bubbly Water checkpoint remains the campaign reference.
