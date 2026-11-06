# Lux inn yes/no prompt

The saved Mobile stop reproduces in FFSeraph 0.1.162 at frame 12579,
map 506, generation 20. Common event 264, block 9, payload offset 5878
asks whether to stay at the inn. The command is YesNoDialog `0x3B`, with
system message 360 and the current script price as its temporary argument.

FFSeraph uses the original message flags, localized choices 1 and 2,
choice window geometry, and branch table. The choice queues the result
for the next field pass. Yes takes the following block. No and Cancel
take the authored decline block. The Windows keyboard adapter uses the
script's default selection, Up and Down to change it, Enter to accept,
and Escape or Backspace to cancel when the script allows it.

The same inn event requests PlayJingle `0x75` after payment. It now routes
to the existing music reservation using sound bank 1 and resumes the
script through the existing field scheduler.

## Authority

- FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88` documents the
  command in `docs/formats/events.md` and models the setup and result
  producer in `ffd/field/dialog_ops.py` and `ffd/field/screen.py`.
  The frozen event transport at `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`
  supplies 22 native setup projections and 17 jingle reservations.
- The Android library's `SetMessageYesNo`, `StartMessageSelect`,
  `ModeMain` and `ReserveJINGLE` give the window bounds, scheduling
  position and audio reservation. The pinned original library SHA-256 is
  `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
- Scanning all indexed Mobile chapter/map records with FFOracle's event
  decoder found 414 YesNoDialog sites across 158 records. Thirty use the
  system-message bank, split evenly between IDs 358 and 360. All
  414 decline targets fit their event's command table.

## Replay and next boundary

- The original stop replays and verifies before the failed input is
  retried. Both No and Back finish on map 506 at frame 12606, with the
  wallet still at 312 gil. Retrying No from the failed input and the
  separate before-state produced byte-identical checkpoints. An open
  prompt checkpoint verified the saved No cursor and the original wallet.
  The prompt was rendered in the Windows preview from the recovered
  checkpoint.
- The clean Android route enters the inn from Lux, exercises No and Back,
  checks the wallet throughout, and returns to Lux at frame 15459.
  Run the Release test `lux_inn_choice_live_story` to reproduce it.
- Yes deducts exactly 10 gil and reaches the next retained implementation
  boundary at frame 12770, map 506, generation 20, position (12, 4).
  The actor queue needs the stationary-jump destination collision check.
  The paid branch's before/stop pair and the exact replay of its wallet
  are stored locally under `build/field-choice-163/accept`.

All 4,580 battle census outcomes matched the baseline across the complete
magic, command, and BSC arrays. The battle survey retains 67 admitted
learned records and 111 menu entries.

All 276 Release CTests passed in an isolated build of the milestone
source. The existing player slots, captured stop pair and historical
evidence passed the final preservation checks.
