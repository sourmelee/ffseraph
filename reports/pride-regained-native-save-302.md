# Saving before Pride Regained, 0.1.302

After defeating Asmodai, the live Map 805 prompt reached the normal save
menu at frame 1490681 with state `6334071999582427336`. Version 0.1.301
refused ordinary saving there. The exact session is
`build/campaign-file2/v301/asmodai-android/chapter-prompt-805.session.ffsave`,
SHA-256 `381e58f1dd75de678431d374078231682e5b9923a4943801ede52c7aee582696`.

The retail story-bank 7 entry script for Map 805 sets flag 2:1 before
`StartSaveScene`. On load, the same event checks that flag and skips to
the continuation that selects bank 8. This uses the same resume contract
as the verified Map 1201 scene. The native save gate now accepts Map 805
only in that story bank, with the save-scene modes and flag present.

The exact prompt replay wrote an ordinary `.ffsave` at frame 1490681 on
both asset sets. Both continued into the ship at Map 101, tile (8,8),
frame 1492187, with state `14749853167184926898` and RNG cursor 314050.
Each new file then cold-loaded on the other asset set, skipped the prompt,
and reached the same field checkpoint and party state with fingerprint
`6155398019996234464`. Save decoding agreed on bank, party, members,
inventory, names, gil, persistent values and world state. The cold boot
advanced the RNG cursor one additional draw to 314051. Both cold runs
matched each other. Logs and saves are under `build/campaign-file2/v302`,
in the `chapter-save-*` and `chapter-reload-*` directories.

The native save suite passed the Map 805 retail boot event, ordinary
write/reload, negative cases for missing flag and wrong modes, prior
chapter prompt cases, and historical replay-to-native conversions.
