# FFSeraph 0.1.173 — field screen filters

`SetScreenFilter` (`0x96`) reads the 22-byte packet and continues the
field event in the same tick. The scene keeps the kind, RGBA color,
strength bits and remaining original fields. Field initialization and
release clear the kind as the original does. The filter is composed over
the map after world zoom, beneath field text, menus and the separate
fade overlay. The desktop renderer shares the existing gradient fan
rasterizer for the circular vignette.

The two local preview asset sets each have 580 distinct filter sites
after deduplicating by map, event, block and identical packet. They
include 539 vignette, 23 side-curtain and 18 clear sites. Both sets use
the same Android event packet format here.

FFOracle authority at `203cc933a7701fd9a35d67701573739b24514474`
is `ffd/field/flow_ops.py` for packet writes and `ffd/field/screen_draw.py`
for drawing. The projected fixture compares 18 original packet writes,
100 original draw cases and all 16 exact vignette rim vertices. Additional
pixel checks cover the transparent center, both curtain edges, the
second pass and clipping to the original 640 × 384 viewport.

`tools/project_screen_filter_vectors.py` reproduces
`tests/fixtures/field_screen_filter_arm_173.txt` from the hash-pinned
FFOracle `field_flow_vectors.json` and `field_view_vectors.json`. The
fixture SHA-256 is
`50f96d813b65256cf7e663e88ed8ebd5d7cbaa9ae21df9f538286371c9e277e3`.
All seven focused Release checks passed. The full battle census matches
0.1.172 across 4,580 contexts, with 67 learned IDs admitted, 144 unsupported
and 111 menu entries. All 3,901 preserved artifacts matched their hashes.

| Mobile story replay | Result |
| --- | --- |
| Archived `0x96` failure on map 900 | Reproduced the old fingerprint at frame 23915 and retried the failed input. Field control returns at (15, 30), generation 44, frame 23943. The retail black vignette at strength 0.8 renders in the desktop preview. |
| Ordinary northbound walk toward the stairs | Reaches (17, 28) on layer 1 at frame 23967. The next tile at (17, 27) has terrain effect 4, which selects layer 0. The runtime retains `Actor motor layer transition not implemented`. |

The replay pairs are in `build/screen-filter-173/recover` and
`build/screen-filter-173/cave-route`. They reproduce their fingerprints
and reject tampering. The exact recovered preview is
`build/screen-filter-173/vignette.png`. These runs use separate
checkpoints from the player slots.

The next implementation batch is terrain-driven layer changes in actor
destination and movement. FFOracle's `GetLayerOfPosition` model in
`ffd/field/chips.py` supplies the terrain selection rule. The stair
checkpoint gives a live regression case for the saved destination and
the movement frame that first enters the new layer.
