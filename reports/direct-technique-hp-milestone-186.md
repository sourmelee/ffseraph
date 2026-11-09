# Shared direct HP techniques in 0.1.186

Unscripted Ninjutsu and Dragon Arts now use the native HP spell path when
their decoded hit mode, target mode, formula and effects fit that path.
The shared path owns payment, model-based target ordering, single and group
effects, HP resolution, and cleanup. Tremor uses the same screen shake and
effect priority owners as other spells with those presentation flags.

The contract comes from FFOracle's `ffd/battle/magic.py` for hit and HP
resolution and `ffd/battle/action.py` for group effects, shake, and cleanup.
The numeric regression checks formula 3 against target maximum HP, healing
inversion against undead, and Tremor's shared animation and shake in a hit
context. Old archived family stops still verify at the original boundary
before replay retries them with the new owner.

## Retail records

| Command | Newly owned IDs |
| --- | --- |
| Ninjutsu | 67, 68, 69, 70, 226, 227, 230 |
| Dragon Arts | 101, 102, 103, 104, 107 |

The focused battle trials use the unchanged Debug battle-menu checkpoints.
The old runtime stopped before payment for each of the 12. The new trial
records include exact MP paid, affected actor slots, battle effects, and
the return through the submitted command's own action. Tremor's retail
target context in formation 3 has two Floating enemies, so its live miss
is expected. The hit fixture exercises the shake and palette cleanup.

All 12 live Release trials returned through action 10 and charged exactly
the authored MP cost once. Opening Preview verified the archived Healing
Pill stop and retried the failed tick. The spell tests passed the 1,280
original ARM profiles and the new technique regressions. The 4,580-case
census changed exactly these 12 preflights. The admitted set rose from 68
to 80 of 211, and the census story metrics matched the prior run.

The preview title and stop report now derive their displayed version from
the checkpoint runtime, so subsequent builds identify the code in use.

The updated driver also revisited all 11 earlier movement-only outcomes.
Hastega 179 and Mighty Wall 182 spent MP and completed once the driver
waited for the submitted action. The other nine reached a native family
boundary before payment. The 0.1.183 report remains the record of the
original observation.
