# Manual stop history and artwork compatibility

The intake copied 13 entries from Opening Preview's `stop-history.log`,
the five still-retained stop bundles, and the eight numbered or Debug slot
files. Older bundles were checked in the existing local milestone archives.
The sequence numbers below identify incidents even when a rolling bundle slot
has since been reused.

| Stop | Observation | Disposition |
| --- | --- | --- |
| 201 | World map, common event 268, actor flags `0x7a` | Fixed by the shared packed actor-parameter owner in [0.1.175](actor-parameters-milestone-175.md). |
| 211 | Northern Cave entrance, horizontal wrap | Fixed by the field motor and collision work in [0.1.172](field-wrap-milestone-172.md). |
| 216 | Formation 3, Ivory Slash 225 | Implementation gap. Script 92 needs target handling, child actions and scripted presentation. |
| 218 | Formation 3, Raging Fist 115 | Implementation gap. Script 111 needs the generic BSC attack and target path. |
| 233 | Formation 3, BSC PC 144186, `SetValue` bank 6 | Implementation gap. The packet writes the shared stolen-item register, FFOracle `bsc_exec.set_other_value`, key 4. |
| 234 | Northern Cave 1F, terrain layer change | Fixed by terrain-driven movement layers in [0.1.174](field-layers-milestone-174.md). |
| 241 | Manatoise, effect sprite rejected while drawing | The source rectangle fits. The part uses original DrawImageEx orientation 6. The renderer now handles all four transposed orientations. |
| 248 | Manatoise, boss death action 25 | Fixed by the shared boss-death owner in [0.1.177](manatoise-milestone-177.md). |
| 249 | Formation 3, Darkness 95 | Implementation gap. Script 95 combines BSC attack, target, child action and presentation services. |
| 250 | Northern Cave 1F, event 3 block 4, opcode `0x3c` | Implementation gap. FFOracle specifies the MultiChoiceDialog setup and result dispatch. |
| 258 | Map 1007, formation 72, enemy magic 350 | Implementation gap. A native Curse application owner is needed for status mask `0x4000`. |
| 260 | Formation 3, Precise Shot 147 | Implementation gap. Script 145 needs generic target and nested-command handling. |
| 267 | Opening battle setup with edited Mobile sprites | Fixed by deriving logical dimensions independently of the PNG's content checksum. |

## Art replacements and checkpoints

Relative to stock Android, the captured Mobile assets have 115 changed monster
PNGs, 51 changed map-chip PNGs and 20 changed battle-background PNGs, alongside
the earlier character, UI and effect assets. Of the 115 monster replacements,
113 keep the original storage dimensions. The stock Android, stock Mobile and
captured Mobile roots all have replay data fingerprint
`7910758241964154391`. Their full asset fingerprints differ.

The desktop writes both fingerprints for new numbered saves, Quick Save and
automatic capture. The replay-data fingerprint skips PNG artwork, the known
binary image families and UI drawing animation. Scripts, tables, map data,
animation and effect programs, text and sound stay fingerprinted. A legacy
stock checkpoint can use the shared replay-data fingerprint. Replay must still
produce the recorded text layout, frame, location, boundary and complete
state on the selected launcher. Evidence tools retain the exact full-asset
check by default.

For a loose monster PNG on the original padded canvas, the original ICP key
and canvas identify the logical rectangle. On another canvas the PNG supplies
its own logical size, like a native INP image. Wrapped INP and ICP resources
retain their own dimensions. The renderer still validates source rectangles.

## Replay verification

- The retained #267 checkpoint exactly reproduced the stop in 0.1.179 on
  the captured Mobile asset identity `1524349610036569900`. Starting from
  its separately saved prefix on the same assets, 0.1.180 reached live battle
  at frame 5972 with the replacement sprites and background.
- The archived #241 prefix rendered Fira at frame 81573 in the Manatoise
  battle. The next tick also rendered at frame 81574.
- The captured Android Save 7 and the Mobile numbered Save 4 both reproduced
  their world-map state against the edited Mobile assets. The title smoke
  test moved a legacy stock save to modified Mobile, saved on Mobile, and
  continued that save on Android using Quick Save. A damaged replay state and
  changed battle-script data were both rejected.
- Raw replay logs, captures and rendered evidence are under
  `build/stop-intake-180`. FFOracle authority used for the triage includes
  `ffd/field/dialog_ops.py`, `ffd/battle/bsc_exec.py` and the
  `DrawImageEx` model in `ffd/images/graphics3d.py`.
