# Paid rest at the Lux inn — 0.1.164

The baseline is FFSeraph `37cfb53c30ecfa445c418692eaffaf334ad47891`,
including the map explorer work. The saved Mobile paid branch stopped at
frame 12770 in the inn on map 506, generation 20. Common event 264 uses
both stationary jumps and jumps with cardinal displacement. After the
bed sequence, the party has full HP and MP and control returns at frame
12884. Walking out reaches Lux on map 500 at frame 13017, generation 21,
position (24, 29). The wallet stays at 302 gil after the 10 gil payment.

## Shared field behavior

The actor queue resolves the same-layer landing cell from the commands
between the jump start and its end marker. The motor uses the original
integer position steps and jump height. Collision checks the landing cell
and reserves it while the jump is in progress. Stationary jumps bypass
directional masks. Moving jumps test the origin and destination masks
against the net displacement. Both check terrain, appearing events and
other actors. A blocked jump waits or skips according to the queue flag.
The implementation covers non-wrapping flat geometry with cardinal queue
steps. Vertical motion, relative steps, turns and layer changes remain
outside this adoption.

FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88` supplies the field
event contract and map chip semantics in `contract_ffseraph_event_vm.md`
and `formats/maps.md`. Its actor and collision seam delegates to the
original routines. The named `CheckMovePass`, `SetCharaEventActionStart`
and `MoveCharaEvent` calls were run against the pinned Android ARM64
library, SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
This was a Seraph implementation gap. No new original-game uncertainty
was found for the scoped jump family.

## Reproduction and regressions

- Run the Release CTest `field_jump_collision_contracts` to compare 624
  native projections, including stationary, moving, blocked and landing
  reservation cases. The synthetic fixture can be regenerated locally
  with `tools/field_jump_collision_contract.py`. Its SHA-256 is
  `28a055deccd5095f4c24c014312f2ee80a80e1edb99204ac431086120b103111`.
- The Mobile stop and its paired before-state produced byte-identical
  upgraded checkpoints and route metadata. Replay verified the original
  failure before retrying its input, and a tampered state was rejected.
  The retained pair, replay outputs and Windows snapshots are local to
  `build/inn-rest-164`. The snapshots show the jump at frame 12775 and
  the restored town controls at frame 13017.
- Run the Release CTest `lux_inn_rest_live_story` for the clean Android
  route. It starts in Lux, confirms the inn prompt, checks 326 → 316 gil,
  checks full HP and MP, and returns to town at frame 15758. The existing
  `lux_inn_choice_live_story` covers No and Back.
- All 4,580 battle census outcomes match the 0.1.152 baseline across the
  magic, command and BSC results. The survey retains 67 admitted learned
  records and 111 menu entries.
- The full Release run passed 277 of 278 tests and exposed an out-of-map
  jump destination that still needed to be rejected. The final guard
  passed the motor test and all eight other focused Release checks,
  including both inn routes. The preservation audit matched all 3,174
  captured file hashes, including the four live save slots.

Continuing the same Mobile run visits Diana on map 501, reunites Sol,
Diana and Glaive in Lux, crosses the world map and talks to Wedge at
Castle Lux. The route reaches frame 14784, map 600, generation 25,
position (13, 42). The next stop is FillMapRect `0x2F` in event 7, block
46, payload offset 25187. The paired checkpoints and replay report are
local to `build/inn-rest-164/post-inn-castle`. The same story boundary
was previously reached on the Android route at 0.1.161.
