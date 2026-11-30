# Android 1.1.9 and 1.2.0 native saves

The portable package's Android OBB matches the local 1.2.0 archive
(SHA-256 `04646b37020e0764e8000543efb230b9bc53fa070ca4dc8d8bc360f9a3afb2b3`).
The native compatibility check applies to these extracted data identities.

| Extract | Replay data fingerprint | System message SHA-256 |
| --- | --- | --- |
| Android 1.1.9 | `6dc8a8b544445e17` | `2e3af15011ab482bfdee7c62d83ba28d0e578447bbab2de641ae40a462b5de52` |
| Android 1.2.0 | `14c8a8c6dd5661df` | `a8070fb26e19579368e2221e75bfa5ade3bc51b3e22f07d9d37cffc1a09b96da` |

Both extracts contain the same 2,533 paths. SHA-256 comparison found
1,798 changed PNGs, 84 changed Ogg files, and a single changed MSD file.
There were no added or removed paths. The MSD comparison found one Japanese
service-information entry with an updated responsible staff name and
the offsets moved by its three extra bytes. Gameplay tables, maps, scripts
and layout data are identical.

The game's historical fingerprint excludes artwork but includes audio
and system text. The changed Ogg files have equal durations at 30 Hz,
computed from the Vorbis sample rate and end-of-stream granule using the
same rounding as `fieldVorbisFrames`. The audio bytes still differ.

Native saves store IDs, state and a data fingerprint. The load path
still verifies compatible data, saved IDs, position and persistent state.
Exact sessions also replay the recorded inputs and verify their layout,
frame, map and state fingerprint. Standalone legacy `.ffs` replay
compatibility keeps its existing checks.

The portable launcher defaults to the imported data in its own folder.
Its **Check save** action invokes the game's native check, so the launcher
and save list use the same compatibility rule. FFOracle's raw fingerprint
and the native save format retain their original identities.

## Verification

- All 24 native saves present in the portable save folder restored and
  rendered with 1.2.0. The probe restored File 22's exact session at
  Mt. Gulg: Station 5, map 812, frame 1040666, runtime fingerprint
  `12629324128096478967`, and RNG draw count 244678.
- A new ordinary save written with 1.2.0 reloaded with both extracts.
  Both settled at frame 1040738, map 812 and persistent fingerprint
  `5408517919805318415`.
- The installed launcher passed its local imported path to Play. Its
  Load Game menu opened the original File 23 at Inside Mt. Gulg 4F.
  The native probe matched map 800 at frame 1053105 and rendered it.
- Twelve launcher unit tests and five focused CTests passed. The 79
  protected save files across the portable and Release directories kept
  their hashes during the update and load.

Local proof logs and save copies are under
`build/android-save-compatibility-285`.
