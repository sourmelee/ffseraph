# Scripted battle positions in 0.1.243

Starting commit `45c066aeddc153fdf90ea2cfeaaabdb801a4101e`.
The copied DroidDeck Map 2603 entry has SHA-256
`9625eea3f1559510bf34502c34f57d6bee51fcc3e8e5a615d9d484fab88a0cee`.
The prior runtime stops in Formation 155 at frame 379141 on PC 7276
(SET_POS), with fingerprint `188220739663706811`.

BSC opcode 0x53 now sets the actor's battle base and the object's
reference position. Its modes use offsets from the current object
position, offsets from the original formation base, or absolute
coordinates. All modes preserve the current draw coordinates, queued
movement and animation. Unrecognized modes copy the existing base to
the reference position. The historical missing-opcode stop retains
its own compatibility gate.

FFOracle's `ffd/battle/bsc_exec.py` models the instruction. Its census
finds thirteen SET_POS sites across eight bank-0 records. The original
Android ARM comparison covers 144 profiles for mode, edition, signed
coordinates, side and selection. It checks the base words, the entire
object image, the next PC and the movement fields. The ARM library
SHA-256 is `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

## Live campaign recovery

Both asset sets execute Elgo's position instruction at frame 379142.
The base and reference become (360, 150), while the live sprite is
still moving at (435.429, 234). He reaches (360, 150) by the damage
phase. Final Backdraft changes his HP from 10 to 0 and sets KO at
379335. The scripted battle ends at 379367 and the field returns at
379386. No RNG is consumed between SET_POS and the battle-end request.

The same route continues through Map 2601 and back to Map 2603,
wins Formation 145, and passes Maps 3100, 3101, 2900 and 2901.
It runs scenario 2's opening Maps 0, 100 and 200. On Map 1 at
(78, 27), field controls return at 387385. Both runs end with
fingerprint `3742208182345026860` and 70882 RNG draws. They render
the field and cold-load the resulting native save with matching
persistent fingerprint `17087414170039961653`. The two
`scenario2-map1-*.ffsave` files in `build/baugauven-position-243`
have SHA-256
`2805d5e31a1057e86b14e55282267e57d618ae8b8559597698e651c8e1e6ea86`.

The verified route starts from the user's copied DroidDeck recovery
and ends at its first controllable scenario 2 field. The existing
ordinary Save 8 proof covers Map 2517.

The Android and Mobile run logs are byte-identical. The native
`battle_startup_contracts`, `battle_script_runtime_contracts`, and
`title_checkpoint_contracts` tests passed. This milestone adds zero
learned-spell admissions. All 24 existing save and replay files
matched their starting hashes.
