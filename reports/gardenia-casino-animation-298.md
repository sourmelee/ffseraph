# Gardenia casino screen animation, 0.1.298

The campaign run started from the player's File 2, the latest save at
frame 1342122, story bank 7, Map 1, tile (107,51). The original save
remained byte-identical. An ordinary healed copy crossed Kaklim via its
layer-changing quicksand passage and the oasis, reached Gardenia, won
Formation 157 and delivered the Sand Pearl in the slums. The route gained
an X-Potion and traded for the Gear through in-game interactions.

Map 320 event 0, block 0 stopped at frame 1379854 before starting screen
effect 7/45. The effect contains four animation layers, plus anchor and
event layers. The existing screen-coordinate validator also required a
rectangle. Animation-only effects now use the same affine renderer and
scene teardown as other coordinate animations. The archived unsupported
boundary remains reproducible before allocation.

Original ARM and FFOracle agree on the exact packet for eight active
frames, including layer state, 32 draw calls, two endpoint objects and
four animation owners. The binary SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The native regression checks the original eight-frame key hash, visible
pixels, retained lifetime and manager cleanup. The 90 attachment vectors
and the 98-frame screen animation regression passed, including the latter
on converted Mobile.

The Android and Mobile exact replays both restored fingerprint
`17332170413804154200`, rendered nine sampled casino frames without
changing gameplay state, and reached an ordinary Map 320 checkpoint at
frame 1380017, fingerprint `7781479946980159563`. The original retry is
`build/campaign-file2/gear-to-casino/stopped-session.ffsave`, SHA-256
`9f574bd5743154a3f2a41ddfa4835d392a82f19272704ad9364a3fbcd1b27da7`.
The live Android route then exchanged the Gear for the Pickaxe, with a
safe checkpoint at frame 1380411. The campaign was still in Chapter 3.
