# FFSeraph 0.2.0 campaign milestone

The File 24 route won the final battles, escaped the World of Nil, and
played the epilogue, credits and final card. It returned to title,
wrote the completion file and cold-reloaded that file into the cleared
campaign. Portable File 25 begins before Chaos Elgo. File 26 is the
completion save. This evidence is a continuation of the saved campaign.
[Credits and title](ending-credits-332.md) · [Completion save](completion-save-333.md)

## Stop #1492

The original desktop stop is on Map 1699 at frame 2747070 during
Chaos Elgo. A copied 0.1.333 session reproduced the rendering stop
`Battle effect raster blend 5`. The original Android
`MtxGraphics3D::SetBlendMode` uses `GL_ONE_MINUS_DST_COLOR, GL_ZERO` for
that mode. The affine rasterizer now handles all eight defined modes.
Modes 3–7 use the verified source and destination RGB factors and reject
fragments at the original alpha threshold. The desktop canvas keeps
its coverage alpha when compositing into the window.

The Windows desktop replay rendered 10000 Gs at frame 2747070 and
advanced to frame 2747370. Both captures and the baseline diagnostic
are under `build/release-020`. The native raster test checks RGB,
transparent texels and canvas coverage for each new mode.

The checkpoint compatibility range includes 0.1.333. New 0.2.0
checkpoints use current gameplay even though their patch number is zero.
The archived 0.1.x feature cutoffs still apply to older checkpoints.
No serialized format changes were needed. The original stop and player
saves stay outside version control.

All eight focused Release tests passed, covering battle rendering and
effects, field effects on Android and Mobile, native saves and title
checkpoints.
