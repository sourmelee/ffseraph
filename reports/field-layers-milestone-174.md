# FFSeraph 0.1.174 — terrain-driven actor layer changes

The field motor now applies the original layer selector after updating
the actor's pixel position and before advancing its animation. Saved
walking destinations apply the same selector, so event and collision
queries can see the destination layer while the actor is still on the
previous one. The route probe carries layer with position when planning
ordinary walking inputs. Cross-layer scripted jumps remain outside this
batch.

The original `GetLayerOfPosition` rule is in FFOracle's
`ffd/field/chips.py` at `ec80d0f7f84cd532279928f28603cbd9cc8b14a7`.
The existing 120 ARM cell comparisons now also exercise the live layer
selection in the motor. The added fixture verifies 24 original motor
ticks and four layer changes, including both stair directions, layer 2,
a wrap seam, the saved destination and the animation clock. Regenerate
it with `tools/export_disabled_layer_arm_vectors.py --transition-output`.
The fixture SHA-256 is
`553f09e1aeb496896e31c4f0397090b4f6b1f4807bf443117487c6b195a4269e`.

| Android replay | Result |
| --- | --- |
| Non-Mobile automatic stop 234 | The map 900 stop at frame 71660 matches the user's screenshot. Opening Preview verifies the old checkpoint, retries its north input and renders the party beyond the stair at frame 71685. |
| Save 1 | The copied slot at frame 71009 is an exact prefix of the stop's input history. Its 652 captured inputs replay through the stair and restore field control at (17, 27), layer 0, frame 71681. |
| Continuing from Save 1 | The party proceeds farther into Northern Cave 1F and reaches `0x7a SetCharaFlags` at event 8, block 0, frame 72539, generation 77. |

The archived capture, copied Save 1, route scripts, replay pairs and
preview images are in `build/field-layers-174`. Replay uses separate
checkpoints from the player slots. The standard non-Mobile launcher was
updated to 0.1.174 and reproduced the Save 1 route's final checkpoint.
The earlier world-map automatic stop
at common event 268 is a second specimen for the next actor-flags batch.

All 11 focused Release checks passed, and 3,901 preserved artifacts
matched their hashes. The 4,580-context battle census matches 0.1.173.
The learned survey has
67 admitted IDs, 144 unsupported IDs and 111 menu entries.
