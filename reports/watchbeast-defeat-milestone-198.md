# Battle defeat and the Crystal Chamber aftermath in 0.1.198

The shared battle scheduler now runs phase 4. It displays raw system
message `0xfd`, waits for confirmation, and uses the original 30-frame
fade unless the battle flags bypass it. The existing battle-end owner
writes back the party and releases the scene. Ordinary defeat opens the
title screen. Defeat-allowed encounters can resume their authored field
event. Neither route awards gil, items, experience or AP.

## Original behavior and native checks

FFOracle's `ffd/battle/victory.py` and
`docs/formats/battle_resolution.md` specify `BattleScaduleLose`.
Sixteen Android ARM comparisons matched the complete battle image and
ordered calls against FFOracle over all four step values, both fade
flags and both defeat permissions. The original library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The native battle end and scheduler contracts, battle end story test,
and Windows title frontend test passed. The frontend check confirmed
that Game Over clears Resume and preserves the numbered save.

## Ordinary campaign replay

The archived 0.1.197 Watchbeast stop reproduced at frame 100222 with
fingerprint `10145950356471587117`. The retry used the same successful
input prefix and original campaign party. The defeat message opened at
100223, the fade began at 100235, and field mode 3 resumed on Map 1009 at
100267. The field-return checkpoint has fingerprint
`15210081205328487915`. The phase used no RNG, and the wallet, inventory,
and member progression were unchanged.

Continuing with ordinary inputs reached Maps 1100, 1200, 2800, 1300 and
1400. At frame 102461 the story stopped at actor queue command 7 for
actor 2, slot 1, owner 1, index 1. The stopped checkpoint has fingerprint
`17465405506814624150`, reproduced on replay. This is the next field
implementation boundary.

An isolated retry of the same successful prefix cleared only the
defeat-allowed bit in memory. It reached mode 1 at the same frame,
released the field, and prevented further campaign ticks. Its terminal
fingerprint was `5456979752184868956`.

The logs, comparison scripts and derived checkpoints are under
`build/watchbeast-defeat-198`. Live numbered and Debug saves matched
their intake copies. No ability admissions changed. The last measured
learned count is 107/211. The full battle census was skipped for this
result-flow change.
