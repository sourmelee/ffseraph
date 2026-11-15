# DroidDeck campaign recoveries in 0.1.239

Starting point `cd41df4b28eeae9bf6180b01c18df12b56173893`.
The supplied ZIP has SHA-256
`4aff8a0dbe627e4ed8e07e60aef16ff1e5de0a1c730e8c1e7a3635fb34b215ae`.
It contains one historical stop and two native map-entry recoveries.
Work used copies in `build/droiddeck-intake-238`. All 25 active native
save and replay files, including the Debug save, matched their intake hashes.

The 0.1.204 Watchbeast log names opcode 0x50 (MOVE) at PC 6022 in
Formation 152 on Map 1009. The [0.1.207 milestone](player-abilities-milestone-207.md)
implemented MOVE, and the [0.1.209 replay](player-abilities-milestone-209.md)
completed the fight through field return. The current MOVE and archived
boundary tests passed. This ZIP supplies a log line for that stop and
no corresponding in-battle replay.

Recovery 104 transitions from Map 2612 to Map 2606 at (8, 23).
Both asset sets render the field, return control, and match state
fingerprint `14906812971714236430` at frame 372419 after 1600 ticks.

Recovery 105 transitions from Map 2606 to Map 2603 at (16, 20).
Both asset sets pass Formations 143 and 141 and reproduce the missing
Body Slam owner in Formation 154 at frame 375063.

## Body Slam

The retail magic record starts bank-1 script 363. FFOracle's
`docs/formats/battle_scripts.md` and `tools/bsc_disasm.py` identify
the existing target, effect, ATK_CAST, modifier, and scheduler
instructions used by the script. The shared executor now admits that
script. It calls the existing 85% formula-8 payload, checks whether
the first target was hit, and on a roll of 30 or less dispatches a
100% Confuse payload under the authored modifier. The historical
spell-admission failure still has a replay compatibility entry.

The retail script test covers miss without a roll, hit at roll 30, and
hit at roll 31. It checks the two effect waits, modifier scope,
damage/apply order, and natural script end. The local focused ARM
probe compared full normalized battle images and RNG counts in 42
profiles per payload, using the authored powers and the original
BSC post-call power reset. All 84 profiles matched. The original ARM
SHA-256 is `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The probe and outputs are in `build/droiddeck-intake-238`.

On both asset sets, Body Slam draws in the live scene, applies 101 HP
damage, and ends at frame 375097. The caster's MP stays at 262 during
the script. This live roll skips Confuse. Formation 154 returns to the
field at 375462. The route advances through Maps 2610 and 2700, then
re-enters Map 2603. Both asset sets next stop in Formation 155 at
frame 378882 on magic 394. They match fingerprint
`13383428584115860899` and 68695 RNG draws at that boundary.
The `final-02-*.ffsave-entry-2603.ffsave` copies for the re-entry
share SHA-256
`9625eea3f1559510bf34502c34f57d6bee51fcc3e8e5a615d9d484fab88a0cee`.
The Android copy cold-loads into the same stop at frame 378883
with the same RNG draw count.

`battle_script_runtime_contracts`, `shared_action_admission_contracts`,
`script_payload_contracts`, and `title_checkpoint_contracts` passed.
One new enemy action completed in the live campaign. Learned
admissions are unaffected. Full census and regression runs were
outside this milestone. Magic 394 has no action script and remains a
weapon-element enchantment implementation gap.
