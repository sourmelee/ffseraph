# Native save game-data identity

Status: **implemented** (2026-12-14, portability work, audit finding C2).
Decisions approved by the owner: text stays in the identity; artwork never
affects it; it is stored in an optional `GDID` chunk with no format bump.

## Problem

A native save records `gameData`, the replay-data fingerprint of the
game-data folder it was made with (`storyReplayDataFingerprint`). That value
covers the path, size and every byte of every file except preview artwork,
including all audio. Before this change, loading required an exact match,
apart from one hard-coded Android 1.1.9 / 1.2.0 pair.

Re-encoded audio, a packed archive for a console, a stray file or a
different file-name case therefore made every existing save refuse to load.

## Design

### Content identity

`storyGameDataContent(root)` (`src/story_save.cpp`) is FNV-1a 64 over the tag
`ffseraph.gamedata/2`, then for each entry of `src/gameplay_files.h`, in order:
the lower-case name, a presence byte, and then either the file's size and bytes,
or, for original music, its duration in 30 Hz frames.

| Included | Treatment | Why |
| --- | --- | --- |
| Tables, maps, scripts, layouts, animation data, `.msd` text, `bgm_loop.dat`, `se_setting.dat` | Size and bytes | Read by the simulation, or small and unchanged by packaging |
| `snd*_*.ogg` (original soundtrack) | `fieldVorbisFrames` duration only | Field music waits depend on the duration (`FieldMusicClock::playing`), not on the encoding |

| Excluded | Why |
| --- | --- |
| Preview artwork (`.png`, numbered art `.dat`, `sysanm.dat`) | Owner decision: artwork never changes compatibility |
| `sndc*_*.ogg` (chiptune soundtrack) | Never read by gameplay timing |
| `.txt` notes, unknown files | Not game data |

Custom games from the launcher's library go by the id and save number of their
card instead, except for suspended sessions, which need the same data.
[Games of one's own](GAME_LIBRARY.md#saves)

Files are looked up by lower-case name in the folder root, so layout and case
do not matter. A missing listed file changes the identity.

**How the list was made.** Every `Bytes::load` path was logged
(`SERAPH_ASSET_READ_LOG`) during the full retail suite: 336 non-artwork files
were read, including all three classes above. The suite does not visit every
map, so the list is by family over the whole 1.1.9 extract (347 entries), not
only the files a test happened to read.

### Save format

New saves add the optional chunk `GDID`: u32 version (2) and u64 identity.
`META` keeps the original fingerprint, so older builds still load new saves.

A save loads when:

- both it and the selected data have a content identity and they are equal; or
- its `META` fingerprint is compatible as before (exact, or the 1.1.9 / 1.2.0
  pair).

Since `META` alone still decides older saves, nothing that loaded before is
refused now. The 1.2.0 extract differs from 1.1.9 in one `.msd` entry, so their
content identities differ and the pair still relies on `META`.

### Packaged data (0.3.1)

The launcher's device export (milestone G4) writes both identities into the
package manifest, `ffseraph-data.txt`. On every start the player compares
each file's size with the manifest. The first start also measures the content
identity and compares it with the manifest. It keeps the result in
`game-data-check.txt` in the data folder, keyed by a hash of the manifest
text and the manifest's modification time. Later starts with the same
manifest skip the measurement. A new export rewrites the manifest, so the
next start measures again. A file changed in place with the same size is not
noticed until then. Confidence: HIGH (`src/game_data_package.cpp`,
`game_data_package_contracts`).

After a passing check, saves and recovery copies take the content and replay
identities from the manifest instead of reading the files. The artwork
fingerprint is informational and is recorded as 0 there. The manifest does
not list per-file hashes; sizes and the first content measurement are the
whole check.

## Evidence (2026-12-14)

| Check | Result |
| --- | --- |
| Synthetic contracts (`game_data_identity_contracts`) | Stray files, case, artwork, chiptune changes and equal-duration re-encoding keep the identity; table, text, map removal, loop-table and duration changes alter it; `GDID` round-trips; compatibility rule |
| 1.1.9 extract | Original fingerprint `6dc8a8b544445e17`, content `f554322a83a2c42e` |
| Same data with art and chiptune removed, two files upper-cased, two stray files | Original fingerprint changed to `fd273ec864fc7274`; content unchanged |
| 25 existing player and debug saves (copies) | All load under old and new rules; the exact suspend in File 22 replayed and verified; 24 ordinary saves reload to the same state when only `GDID` can match |
| Cost on the test VM | Content 0.34 s, original 0.18 s |
| Full retail suite | 339 pass; 1 disabled (provenance); `blue_live_story` exceeds the VM's 3-minute call limit |

## Not covered

- No physical console has run the package check yet; emulators have.
- A translation or text fix changes the content identity; it would need its
  own compatibility rule.
