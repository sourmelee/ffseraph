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
