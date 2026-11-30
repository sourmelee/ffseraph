# Retail music intervals in portable imports

The 0.1.179 playback path supports sample intervals from existing Vorbis
comments. The portable importer writes the original Ogg payload without
its 16-byte Android `mtxs` wrapper. All 84 bank-0 and bank-1 music files
in the reported 1.2.0 import were byte-identical to their raw Ogg payloads
and had no loop comments. The discarded wrapper holds the start and
exclusive end samples used by the retail sound reader.

The converter preserves those two words beside the imported asset folder.
To repair an older import, it verifies the source OBB SHA-256 and matches
each Ogg payload against its extracted file before writing metadata.
The decoder checks the compressed stream size, serial and first-page checksum
before using the interval. Existing tagged Ogg files keep their supplied
interval. Playback uses the retail repeat flags and the same Windows buffer
path. Battle and field script timing do not change.

| Music ID | Soundtrack | Start sample | Exclusive end sample |
| ---: | --- | ---: | ---: |
| 1 | Original | 283196 | 5687782 |
| 1 | Chiptune | 1627932 | 6582178 |
| 31 | Original | 315619 | 1704762 |
| 31 | Chiptune | 536828 | 1926004 |

The metadata remains outside `obb_data`, preserving the existing native-save
and asset fingerprints. The active 1.2.0 profile recovered all 84 metadata
entries without replacing any Ogg, save or artwork file.

All 13 launcher tests and five focused native audio and field music tests
passed. The packaged launcher restored the four sample tracks in a separate
copy of an older profile without changing any extracted test input. The
native playback test received the exact intervals above from both that copy
and the installed 1.2.0 profile. Slot 23 retained its exact native data
match. The Map 808 retry also reached frame 1109275 with the same persistent
fingerprint under the converted Mobile assets.
