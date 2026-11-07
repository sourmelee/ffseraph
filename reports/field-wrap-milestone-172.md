# FFSeraph 0.1.172 — wrapped field movement

Walking and supported same-layer jumps now use each layer's wrap flags
for actor pixels and saved destinations. Collision checks the wrapped
cell for terrain, events, and actor occupancy, including reservations.
The original pass bits come from the wrapped destination's displacement.
The action motor wraps each pixel increment before the final snap to
the destination's tile center. On a nonwrapping axis, the previous
edge handling still applies.

The interaction routines retain their distinct original rules. A bump
queries the unwrapped neighboring cell after the collision pass, and
talk selection wraps the extra step past an adjacent counter. The
route probe uses the same adjacency as collision when planning ordinary
direction inputs. Attribute-plane and layer-transition support are
outside this batch.

| Replay | Result |
| --- | --- |
| Mobile story | The old frame 23795 stop recovers at Northern Cave Entrance, map 905. Field control returns at (16, 17), frame 23823. |
| Manual Android capture, sequence 211 | The old frame 71058 stop recovers on map 905, generation 75. Field control returns at frame 71086. |
| Mobile story after talking to the guard | Ordinary interaction and walking enter Northern Cave 1F, map 900. The first unsupported call is `0x96 SetScreenFilter` at event 0, block 0, frame 23915, generation 44. |

The two older stop bundles are replayed to their original fingerprints
before the failed input is retried. The compatibility hook is scoped to
the old map 905 stop. The resulting pairs are in `build/field-wrap-172`
under `mobile`, `manual` and `guard`. `cave.png` shows the recovered
Mobile entrance in the Release preview. Replay output uses separate
checkpoints from the player slots.

FFOracle's `event_refs.to_move_cell`, `select` and `hits` at
`203cc933a7701fd9a35d67701573739b24514474` describe the cell and
interaction seams. The existing Seraph ARM exporters now
also cover wrapped input, using the original Android binary with
SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The verification covers 48 complete motor ticks, including both directions
on each axis and one-cell periods, and 128 collision and interaction
cases, including directional masks, actor reservations and counters.

| Fixture | Regenerate with `--wrap-output` | SHA-256 |
| --- | --- | --- |
| `field_motor_wrap_arm_172.txt` | `tools/export_motor_arm_vectors.py` | `411927e5d8944052a898c2a9ade0f241298acc81c132d308abb0128636450431` |
| `field_collision_wrap_arm_172.txt` | `tools/export_collision_arm_vectors.py` | `73bed704c88da1b49ba2ee1ab77f1859bd571cfe1bc682c497c0f00e032167e4` |

All 12 focused Release checks passed. The full battle census matches
0.1.171 across 4,580 contexts. The
learned survey remains at 67 admitted IDs, 144 unsupported IDs, and
111 menu entries. All 3,901 preserved artifacts match their hashes.

The cave's next opcode is a presentation implementation gap. The retail
packet requests a circular vignette at strength 0.8. FFOracle models
packet decoding (`ffd/field/flow_ops.py`) and drawing
(`ffd/field/screen_draw.py`). The map 900 checkpoint gives a story
specimen for that separate batch.
