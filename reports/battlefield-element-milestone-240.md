# Enemy and internal battlefield elements in 0.1.240

Starting commit `1f0fd2b83a63104ac1495e7b7818f05c8199adf7`.
The copied DroidDeck Map 2603 entry has SHA-256
`9625eea3f1559510bf34502c34f57d6bee51fcc3e8e5a615d9d484fab88a0cee`.

FFOracle's `ffd/battle/magic.py` and `ffd/battle/action.py` identify
effect kind 5 as a battlefield-wide elemental factor and tint. The
census previously labeled it weapon enchantment. The existing Res.
Enhance lifecycle now accepts the three internal records 265–267 and
the three enemy records 394, 484 and 508. The internal records apply
125% for five time units. The enemy records apply 150% for ten time
units. All six use existing activation, expiry, hit, damage multiplier
and rendering owners. The eight learned casts retain their contracts.

The native retail test completes all six action stacks, checks
all-living target order, HP and MP, the shared effect, and RNG
consumption. It also checks that the legacy boundary still rejects
the new records before modifying state. Original Android ARM
calls exercised `SetMagicDamage`, `CalcActivateParam`, and expiry
through `CheckChrStatusInterval` for all six records. The original
library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Native tests also passed with Mobile data.

Both asset sets pass the old spell 394 stop, activate Fire at frame
378893 with timer 17920 at time unit 112, and render the live effect
at frame 378895. The cast consumes zero RNG and leaves the enemy at
1250 MP. Both runs reach the next Baugauven script instruction that
requires an owner, SHAKE at PC 7234 in Formation 155 at frame 378967.
They share fingerprint `14820502557776130770` and 68695 RNG draws.
Logs, ARM scripts and the copied entry are in `build/battlefield-element-240`.
Learned admissions are unaffected. The full census was outside this
milestone.
