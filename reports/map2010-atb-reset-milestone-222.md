# Map 2010 and timed ATB reset in 0.1.222

## Campaign

Starting revision `4192d44c30bdd7c74588983089b01c0c253e622a`.
The run used the Mobile retail asset tree and a checkpoint derived from
native Save 4. It walked from Map 1803 through 1804, 1, 2000, 2001,
2015, 2013, 2000, 2001, 2002, 2007 and 2009. The party won formations
178, 173, 106 and 116 along the route. Field menu use of two Phoenix
Downs and four Potions revived Nacht and Sarah and healed the party.

The continuation checkpoint is `build/chapter-route-221/gate-b-step-1.ffsave`
on Map 2009 at layer 0, tile (7, 17), with persistent fingerprint
`10662429245908733247` and SHA-256
`4ad0da10440737c5ca167e537bfb566613a2f20b163a14322436f29c9556cc2c`.
Walking north onto (7, 16) starts the scripted sequence.

## Original contract and observed result

FFOracle `40054778383c45c64c444536c5444e986958e3e8` specifies timed reset
as `SetMagicStatus` case 16 in `ffd/battle/status.py` and documents it
in `docs/formats/battle_resolution.md`. The native handler respects
immunity, clears command and guard, clears active temporary boost
timers, releases the first boost's effect when active and runs the
existing `InitATBWait` owner. The original library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Sixteen original ARM profiles crossed the eight boost flag combinations
with timed immunity. They matched the documented call order, flags and
timers. Command, guard, effect and wait services were observed as calls.

The old run reached formation 153 on Map 2010 at frame 181571 and stopped
at frame 182375 with spell 390 queued to apply status `0x10000` to Dusk.
Its stop fingerprint was `1800702964556586780`.
Two independent runs from Map 2009 applied the status by frame 182376.
Dusk stayed at 124 HP, the queued status cleared, and his gauge restarted
at 0 with a threshold of 1952. Both runs had state fingerprint
`3932367921283677037` at that frame and identical input traces.

At frame 184235 both reached state fingerprint `8792680852961576617`
and stopped in the same fight at BSC PC 6701, IF opcode 9, owner slot 5,
selected slot -1. FFOracle `ffd/battle/bsc_exec.py` models the status
read for an absent selection as zero and discards the clear write.
Formation 153 remains unfinished. Learned admissions and the complete
battle census were outside this milestone.

## Local evidence

Six focused Windows CTest entries passed: control interval, control magic,
battle action request, battle timing, battle death and native saves. The
full Windows suite was outside this focused validation.
`build/chapter-route-221/atb-reset-arm.py` and `arm.log` record the ARM
procedure and result. The probe used `tools/arm_harness.py` from the
FFOracle revision above (SHA-256
`89395405591dfd001fe858cf9e58e0f7cbc63f66290ff40de86bc88d5daab251`).

`build/chapter-route-221/scene-b.log` records the original stop.
`scene-c.log`, `scene-d.log` and their corresponding `.inputs` files
record the repeat runs. The 20 original launcher saves matched their
pre-session SHA-256 values. The existing automatic stop entry 331 remains
open for independent verification.
