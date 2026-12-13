# World of Nil field rotation

Stop #1468 at frame 2709798 was a presentation failure on Map 1699.
The original stop had no exact journal. From recovery #1467, walking
to Elgo and confirming his dialogue reproduces the same boundary at
frame 2708488 with automated input timing. The old replay is under
`build/campaign-file1-327/nil-final-baseline`.

FFOracle's `ffd/effects/anime.py` models the original Draw order:
translate by the part offset, rotate about its origin, then apply the
sprite orientation. The field renderer keeps its ordinary unrotated
blit and uses inverse sampling for rotated parts. It retains palette,
texture clamping, water opacity, and billboard scaling. The render
contract checks a translated 90-degree part with a horizontal flip,
including clipping and the equivalent perspective raster.

The 0.1.329 desktop build renders the reproduced frame. Replaying the
same route reaches formation 11 and damages both successive enemies.
That playtest ended in regular defeat during the second enemy.
Portable File 24 preserves the normal pre-encounter checkpoint.
