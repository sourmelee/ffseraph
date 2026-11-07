# FFSeraph 0.1.168 — Castle Lux audience

Ordinary Mobile inputs continue from map 701 through the passage on
map 602 and into the throne room on map 603. The old capture stops at
frame 18914, event 2 block 62, payload offset 2159. Its original
`SetMapFlags` packet selects the overhead threshold and sets raw flag
`0x4`. The new runtime verifies the archived partial state and its
fingerprint, rejects tampering, and rebuilds the completed prefix.

On retry the live renderer's threshold becomes 1. The later packet at
block 67 clears the flag and sets the threshold to 0. Sixteen further
dialogue entries play, and story flag 1:154 is set. Field control
returns at frame 19912, generation 32, position (7, 7). The checked
checkpoint is `build/below-lux-168/audience-resume/route-next.ffs`.

The field script now updates the threshold used by the existing
layer sorter. The map header initializes it on every map load. The
checkpoint fingerprint includes the script-owned value when a
script changes it.

The retail data census, deduplicated by map ID, event ID, packet index
and packet bytes, found 289 sites selecting this threshold across
42 map IDs in each archive. The existing minimap and camera selectors
can share the same packet. Requests that include another unowned selector
still stop before changing any selected state.

The original Android `MoveScript` supplies 96 conformance cases for
setting, clearing and preserving the threshold and for mixed supported
selectors. Regenerate with `tools/export_map_overhead_arm.py`, using
FFOracle `940ded59d81f5d532f20811ff5513c4ede38f610`.
The Android library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The synthetic fixture SHA-256 is
`906dbbea59739928ba98621fcaa16bb0995e3c6f7dc96977eef0c81ccea6ac12`.
