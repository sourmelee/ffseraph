# Below Castle Lux — 0.1.166

Baseline FFSeraph is `495e8f8931df9132fbe1ad9a5b67dd03729cd035`.
The Mobile route stopped on map 700 at frame 14996, generation 26,
at the first of six torch effects. The entrance now finishes with
control at frame 15024. Ordinary walking takes the stairs at (5, 6)
to map 702 at frame 15277, generation 27, position (8, 37). The paired
map 700 stop and before-state replay to byte-identical map 702
checkpoints.

An independent walk on map 700 reaches a random encounter. The field
releases its attached effects and reaches battle mode by frame 15432.
The other route toward the north exit on map 702 reaches a separate
encounter, formation 28, and stops at frame 15966 when the enemy uses
spell 372. The existing census classifies the missing capability as
the shared status-application family. The `deeper` directory under
`build/field-attachment-166` holds the replayable stop and before-state.

## Shared effect behavior

Opcode `0x25` resolves each character side through its event ID. The
effect record retains the actor slot and the controller captures the
initial anchor. Following sides read the live actor pixel position,
offsets, elevation, shake and layer scroll on every tick. Mixed actor
and coordinate sides share the existing record, pool and wait owners.
Map initialization clears the effects. Battle handoff releases the
primitive controllers and their borrowed objects before taking over
the shared pools. Active attachments participate in the checkpoint
fingerprint.

The field renderer inserts effect controllers into the original 2D
draw order. The torch uses a filled triangle fan with rim vertices
22.5° apart, alpha interpolated from centre to rim, and additive
blending. The desktop preview rasterizes that draw stream in software.
The reached scope is 2D filled-circle effects. Actor-bound sprite effects,
nested draw resources and variant environments have separate owners.

FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88` supplies the
existing lifecycle, keyframe and draw-order contracts. The attachment
seam is projected by its `EffectOracle` against the named original
`MoveScript` and `MoveEffect` routines in the Android ARM64 library.
Library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The 90 synthetic projections include both actor sides, mixed tile and
screen sides, offsets, height, shake, wrap, zoom and completion
triggers. Regenerate with `tools/field_effect_attachment_contract.py`.
Fixture SHA-256 is
`c3cbd9e200e30a7a461c427cd769546af1e7ee25d32a56c51846c0fb1f9c3f2b`.

## Coverage and verification

- Both retail archives have 551 attached `0x25` sites across 192
  indexed map records. The primitive-only class covers 138 sites using
  6/51, 6/52 and 6/58. All three definitions execute and render across
  their keyframe ranges in the regression. Another 409 sites use other
  drawable layers and four select an environment variant. These are
  static site counts. The Castle Lux route supplies the live scene proof.
- `below_castle_lux_live_story` resumes the archived Android Castle
  route, checks all six attachments, and walks back out to check map
  cleanup. The local Mobile snapshot `torches.png` shows the lights in
  the corridor.
- All 4,580 battle census outcomes match the previous baseline, with
  67 admitted learned records and 111 menu entries.
- All 13 targeted Release checks passed. The preservation audit matched
  2,977 files, including the four live save slots.
