# Castle Lux passage — 0.1.165

Baseline FFSeraph is `d954b87a9536936f6b027d2aa3be79367cd9fcb8`.
The retained Mobile route stopped at frame 14784 on map 600, generation
25, in event 7 block 46. FillMapRect `0x2F` now moves the statue and opens
the stairs using the authored tile writes. The scene finishes with field
control at frame 14975. The archived Android route also finishes at
frame 17221, map 600, generation 26.

Walking left from (13, 42) on the Mobile route uses the opened stairs and
enters map 700. The entrance event stops at frame 14996, generation 26,
position (8, 22), event 0 block 3, payload offset 3340. Opcode `0x25`
requests a character-attached effect. The verified checkpoint pair and
route report are local to `build/castle-rect-165/passage`. FFOracle's
`docs/development/contract_opcode_0x25.md` is the starting point for that
implementation gap.

## Shared map behavior

The field VM decodes the byte rectangle size and four signed-short
operands, including the temporary-variable mask. The live map owner
writes tile words for selectors below three and terrain-effect bytes to
the selected layer modulo three for higher selectors. Disabled planes
and empty rectangles leave the map as it was. The bounds guard rejects
out-of-plane writes before changing a cell. Rendering, map queries and
collision all read the same plane data. Modified planes participate in
the replay fingerprint, while old saves made before any map mutation
retain their original fingerprint.

FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88` supplies the
event VM and map contracts and delegates FillMapRect to the decoded
original. The new fixture runs `FieldClass::MoveScript` in the pinned
ARM64 library, SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Its 72 synthetic projections compare all selected and neighboring plane
cells and scratch operands. Regenerate with
`tools/field_fill_rect_contract.py`. The fixture SHA-256 is
`2b0ac0242e6c7b49adb674670f17b31cbc45ab46539d66922638225f1947c1a5`.

## Coverage and replay

- The FFOracle decoders find 2,617 FillMapRect sites across 151 of 1,679
  indexed map records on each platform. With literal geometry, 2,285
  target tile planes, 276 target terrain-effect planes, and five select
  disabled planes. Another 51 take geometry from script variables.
  These are static sites, with the live Castle route verified separately.
- The Release test `castle_lux_map_rect_recovery` verifies the archived
  Android failure and all seven authored writes. The exact Mobile stop
  and its before-state produce byte-identical upgraded checkpoints.
  Local Windows captures show the statue move and stairs appear in
  `build/castle-rect-165`.
- All 4,580 battle census outcomes match the previous baseline. The
  battle survey retains 67 admitted learned records and 111 menu entries.
- All 16 selected Release checks passed. The preservation check matched
  3,191 existing files, including the four live saves.
