# Heliogabalus encounter, 0.1.294

## Verified route

The 0.1.293 automatic stop #788 was at Map 1125, Formation 120,
frame 1321586. The preserved native session was replayed on the portable
Android asset import. Its pre-input state fingerprint was
`10632736263075506613`. The original retry reproduced the Body Slam stop.
The fixed retry completed the action at frame 1321622. The target's HP
fell from 5411 to 5024 and the caster stayed at 12499 MP through the script.
The same session reached field return at frame 1324183.

A separate route used the player's ordinary **File 1** from Map 1124,
story bank 6, tile (3,5) at frame 1317599. The source file stayed byte-identical.
The test copy used the existing full heal and followed the north exit at
(3,2) into Map 1125. Both Android 1.2.0 and converted Mobile ran the scene,
executed Formation 120, and returned to the field at frame 1322926 with
persistent fingerprint `1294617555800441314`. The headless run used normal
battle inputs and sampled rendered battle frames. No story flags were injected.

## Corrections and evidence

- Bank-1 script 452 uses the shared BSC action runtime. Its 85% physical
  attack is followed by an eight-frame wait, hit history check, and a
  hit-only roll of 0–100 against 60 for the status payload. Native tests
  cover miss, roll 61, roll 60 with status rejected, and roll 60 with status
  accepted. Both retail ATTACK packets match 32 original ARM comparisons
  each through FFOracle. The exact Android 1.2.0 native binary is pinned at
  SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
- Bank-0 script 294 stops the BGM at PC `0x8bdd`. Both generic BGM commands
  now use the same reservation service as battle startup and result flow.
  ARM confirms `(track, false)` for the stop and tracks 31 and 255. Native
  tests check widths, unsigned IDs, no RNG or scheduler wait, the missing
  service boundary, and malformed input. Both File 1 routes log the stop
  request at frame 1322590.
- Script 294's message 269 at PC `0x8c58` contains an unrecognized `<ARGY>`
  tag. Original ARM and FFOracle agree that `StrParseRegular` expands it to
  empty text. The battle parser preserves surrounding text and still
  requires providers for recognized tags. The name text and cinematic
  dialogue suites passed alongside the battle spell, battle script and
  native save contracts. The latter runs legacy replay and 900-tick
  native round-trip checks. No learned-ability census was rerun.

## Next campaign boundary

Both File 1 routes stop in the following Map 1125 cutscene immediately
before frame 1323384, at a matching state fingerprint `14352980367261350919`.
Field event 13, block 54 requests attached effect **bank 4, entry 36**.
That effect mixes ordinary animations and category-0 kind-5 rectangles.
The attached renderer currently rejects those rectangle layers. The exact
pre-input native session is
`build/heliogabalus-294/release-file1-android/stopped-session.ffsave`, SHA-256
`9d8830628bd6e89200e70d58b301eafe178b70363e2ffdb24e479ccb10717829`.
The Mobile session is byte-identical. The cutscene had not reached an
ordinary save point, so no additional numbered save was created.
