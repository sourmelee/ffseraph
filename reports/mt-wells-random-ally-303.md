# Mt. Wells random ally targeting, 0.1.303

The File 5 continuation cleared the ship escape, arrived in Berth and
spoke to the drunkard at the pub before entering Mt. Wells. At Map 704,
Formation 16 started at frame 1515917. Juggernaut's counter ran bank 0
`TARGET` at PC `0xbce3` and queued Rage (spell 384) with target mode 12.
The native spell owner stopped at frame 1516136 before that action.
The frozen pre-input state was `3302305648309863796`, with 2,306 inputs
from an ordinary save and a neutral retry. The preserved fixture is
`build/campaign-file2/v302/mt-wells-705/stopped-session.ffsave`, SHA-256
`586b7db0672172ea5411b430adfc91020357f96ef1b33d9bbf0c09a3225f527e`.

`SetAtkTargetBuf` mode 12 uses `SetRandomTarget` on the caster's side with
the caster's slot identity excluded. It caches the target, keeps the base
eligibility mask, and clears the transient target and Cover buffers.
The spell target owner now uses the shared weighted draw, including the
zero-candidate and taunt cases. Rage uses the existing damage and effect
paths. Older journals retain their verified pre-failure prefix.

FFOracle's frozen `tgtbuf` vector 605 and 64 fresh original ARM/FFOracle
comparisons passed. Two extra original calls use the live roster shape.
With slot 5 KO, caster 7 and ally 6 eligible, the original chose slot 6
with one draw. With ally 6 off-field, it chose nobody and used zero draws.
The hash-pinned original binary was
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The reproduction script and result are in `build/campaign-file2/v303`,
under `target_mode12_arm.py` and `target_mode12_arm.log`.

Android 1.2.0 and converted Mobile both restored the exact live prefix.
Rage selected the surviving Floating Death in slot 6. It dealt 251 HP,
leaving 1,909 HP, and Juggernaut's MP remained 393. Both asset sets
rendered 19 sampled battle frames each, won Formation 16 and returned at
frame 1516695 with persistent fingerprint `884991571825295372`. The two
ordinary field checkpoints agreed on state `3186735016224058590` at
frame 1516785. Logs and saves are in `v303/rage-android` and
`v303/rage-mobile` under `build/campaign-file2`.

The native spell suite passed all 1,280 original profiles, the existing
spell regressions and four new cases for random ally targeting on both
sides, no eligible targets and retention of the old failure boundary.
The legacy spell recovery test also rebuilt the 0.1.113 prefix, rejected
the altered checkpoint, and reproduced the cancelled spell menu replay.

After returning to Map 704, a healed working copy won Formation 17,
entered Map 705 and stepped on the save point at (7,25). The ordinary
checkpoint at frame 1518703 became portable **File 6** after healing the
four active members. It loads and renders on both asset sets and reaches
persistent fingerprint `3566220806096206041` at frame 1518745. Its SHA-256
is `cbdc241a1a7a35a87bd6f088a834da36bd1e55e6a38bf46333d6b020192d1c6d`.
The lower path from the save point continues through Map 708. The party
spoke to Vata in the east passage and won Formation 150 at frame
1521428. The route returned to the upper side of Map 705, crossed Map 706
and completed the camp scene on Map 707.

## Flashback boundary

Portable **File 7** is the healed ordinary camp save, Map 707 at (4,6),
frame 1526460. Both asset sets loaded and rendered it, with persistent
fingerprint `6810076654129335723` after 42 ticks. SHA-256
`e9e8055a4da3f7312101927f2d2270ee4489d88a5da56ce321566fb7a9cdd980`.
The installed launcher is 0.1.303. Existing saves were verified by hash
after publishing both new slots.

Walking to (6,11) returns to Map 706 and starts the flashback through the
automatic entry event. At Map 1130, frame 1527005, both asset sets reproduce
`Item bag outside the owned wallets and shared tables`, with pre-input
state `8799037819047840498` and a neutral retry. The original Android
session in `v303/mt-wells-gawain-memory/stopped-session.ffsave` has SHA-256
`89b0157aaa3b5e252590c7243e6c15a5908314c10dac5927c2211c7fb34d4ee6`.

Map 1130 event 12 block 3 executes `71 02 00 02`, the ARM-verified
`SetUseItemBagNo(2)` contract. The original banks item counts and order,
gil, shared magic and shared abilities by this selector, with ownership
independent of the party side. The script clears ordinary inventory in
the selected bag and later explicitly returns to bag 0. Map 1140 repeats
the switch. FFSeraph already stores all three item bags. Its two-wallet
and two-knowledge-bank limits cause the stop. This is a known contract
implementation gap. Extending those owners also requires native save
round-trip and historical fingerprint coverage for the third bank.
