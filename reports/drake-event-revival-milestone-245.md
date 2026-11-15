# Scripted party revival in 0.1.245

Starting commit `07d7a1bb5e56d067ac53e22ae51164b4bafbbb11`.
The regular scenario 2 route from Braska walks through Cave to Deist
Maps 400–405 and enters Drake, Formation 50, at frame 394580.
The Map 405 entry copy is `build/scenario2-244/cave-405.ffsave-entry-405.ffsave`
(SHA-256 `8536b872d86640c4abde26cdda352bef0fa476c784d78099e862221a86bb64c0`).

Android and Mobile previously stopped at PC 9738 (`0xfb`,
`EVENT_START_REVIVE`) at frame 396164, state `8718670441043934991`,
with 74674 RNG draws. The opcode now uses the event-start actor selector,
sets the event flag and handles KO and Stone on present player actors.
KO sets HP to one, updates the critical flag and refreshes the model.
The palette refresh follows status removal, then the wait animation
runs. FFOracle's census finds 42 sites across 24 bank-0 records. The
change retains the original stop when validating an affected older replay.

FFOracle `ffd/battle/bsc_exec.py` and the original ARM
`BSC_SetEventStartParam(BTLACT&, bool, bool)` agree on 128 actor profiles
covering actor presence, side, flags, status and maximum HP 7/8. The
local probe also checks owner-call order, MP and unchanged scheduling
data. Original library SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The Windows Release build and `story_ops_211_contracts` passed. Both
asset sets now reach Esuna's `ATK_CAST` (PC 9747, opcode `0x6e`) on the
same frame, state `8217782585994737726`, still at 74674 RNG draws.
Formation 50 remains in progress. Logs and the ARM probe are in
`build/drake-245`.
