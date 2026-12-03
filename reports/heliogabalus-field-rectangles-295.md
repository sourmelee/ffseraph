# Heliogabalus attached rectangles, 0.1.295

Field event 13, block 54 on Map 1125 plays effect 4/36, which mixes
actor-attached filled rectangles with three sprite animation layers. The
field renderer now handles the filled layers on the actor's transform,
including negative scale, rotation, viewport clipping and the existing
blend and depth rules. The admitted data must use filled rectangles on
every content key. The archived pre-allocation stop remains reproducible.

The FFOracle comparison matches the original ARM keyframe state and draw
calls for all 60 frames of effect 4/36, including 418 `FillRect` calls.
A separate ARM comparison matches the transformed rectangle's GL vertex
and matrix calls. The binary SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The native suite passed 90 original attachment vectors, the full retail
effect renderer and resource lifecycle, a rotated and reflected pixel
coverage case, and the 98-frame screen animation regression on each asset
set.

Both asset sets restored the exact 0.1.294 pre-input state from the Save 1
route, `14352980367261350919`, and rendered the live cutscene without
changing gameplay state. Formation 122 initialized at frame 1323503.
A second Android run from a freshly healed copy of File 1 also reached it
through normal field and battle input. The original slot was preserved.

The matching Android and Mobile exact replays stopped in Formation 122
at frame 1325497, state `754196600322330886`. Bank-0 script 296 reaches
`CLEAR_COMMAND` (opcode `0x69`, PC `0x8f39`) before the final animation and
battle return. The captured neutral retry is
`build/heliogabalus-295/exact-android/stopped-session.ffsave`, SHA-256
`f73b535176bdc8850375f4e364010ca39abb519d1c26072e34ee66c151987730`.
The route did not reach an ordinary save point.
