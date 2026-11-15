# Scenario 2 map handoff in 0.1.238

Starting point `f4b95e4705de1c0d7a3a99bb46211cd9e3e24c41`.
Map 2901 previously stopped at frame 322793 with a request to load
scenario 2 Map 0, layer 0, at (1, 1), facing 0. The copied direct
recovery has SHA-256
`df30b2ecf1a994ca493b506e87b5eeaa8c0130ee98565f3aee36461a0f6ebe4d`.

The runtime now selects the requested map-pack index, pack files, and
localized story messages before reading the destination. It resets
map scratch and bit 0 of flag bank 1 on all six pages, then selects the
new base and current page. It preserves the other durable flags and
variables, inventory, party, and members. The bank selector belongs to
the field runtime and is restored before native save validation. Save
list fallback names use the map headers from the save's story bank.

Compared the load sequence and reset owners with the original ARM
`LoadMap` and `LoadStoryGameData` decompile and the FFOracle model
`ffd/field/map_load.py` at `94b763edcf02af689f900c1cd165d3afc747d149`.
Scenario 2 Map 0 uses a different map record from scenario 0, with two
local events and SHA-256
`a334dba607795970a33217106a07b016632707335e1795d5388d0041048241bd`
on both launchers. No new original-binary execution vector was taken.

## Live verification

From the copied recovery, both Android and Mobile runs render all 30
logo frames and release the logo's animations and objects. They enter
Map 0 at 322794 with map bank 2, message bank 2 and page 1, Map 100 at
322796, Map 200 at 323138, and Map 1 at 324729. Field controls return at
324742. Both runs end with state fingerprint `11652212830159866238`
and 55987 RNG draws. They write byte-identical native checkpoints with
SHA-256 `7c6e6df61357225c01763b089e739d5c5969ff0ddde25e6db6f570340410409c`
and cold-load those checkpoints into scenario 2 Map 1. Copies and the
standalone driver are in `build/story-bank-238`.

Four focused Release tests passed: `native_save_contracts`,
`title_checkpoint_contracts`, `title_frontend_windows`, and
`system_menu_frontend`. The native test exercises the real bank 2
map archive, preserves persistent state across the switch, and
round-trips a bank 2 save. The legacy replay profile can still validate
the historical story-load stop. Full regression and ability census
were outside this field milestone.

The ordinary Save 8 route remains at Map 2517. The live proof above
uses a controlled Map 2901 recovery. Native recovery still requires a
stable loaded story bank or a same-bank map entry. A pending cross-bank
map entry would require storing both the source and destination
scenario identities.
