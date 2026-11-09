# Watchbeast Blaze and group physical magic in 0.1.197

The shared formula-8 owner now handles category-17 casts with a side-wide
effect. The original slot order drives hit and damage processing. The
animation owner uses the first resolved target for the side-wide effect
and retains the authored individual effect when a cast resolves to one
target. Plain physical magic and the item-source admission boundary are
preserved. The retail records with this shape are Blaze (362) and
Magnitude 8 (370).

## Verification

FFOracle's `ffd/battle/magic.py` and `auto.py` specify the formula and
target ordering. Eight focused original Android ARM profiles compared full
battle images, RNG consumption and effect calls for one and two targets.
The profiles use synthetic actor states with the two retail effect shapes.
The original library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The [frozen fixture](../tests/fixtures/shared_physical_magic_arm_197.txt)
has SHA-256 `314bfceb47e723aa3f8502501836634c758f376b3eba17fa5ec78a0e6cd6ef9a`.
The isolated retail effect probe drew both spells on either side and
released their controllers and image references. Magnitude 8 was checked
in the ARM profiles and the effect probe. Blaze also has live campaign
evidence.

The 0.1.196 Crystal Chamber stop verified at frame 99070 before the retry.
Blaze finished at frame 99200. It played one shared effect, left
Watchbeast's MP at 12499 and consumed ten RNG words through return. Party HP
changed from `70,54,161,62,75` to `27,11,119,19,54`. The resulting
checkpoint has fingerprint `10901886165053497491`.

The copied campaign continued with ordinary battle inputs to the
formation 152 defeat phase at frame 100222, fingerprint
`10145950356471587117`. The original chamber event starts this battle
with defeat allowed. The stopped state has encounter flags `0x0e`,
defeat result `0x200`, and field return mode 3. FFOracle models the missing phase 4 in
`ffd/battle/victory.py`. The native stop remains before
`BattleScaduleLose`, so the chamber scene has yet to regain control.
The stopped journal replayed exactly.

The 4,580-context census changed two mode-1 spell admissions, Blaze and
Magnitude 8. Bank-1 and BSC contexts, item-source classifications and the
census story metrics matched the prior run. Learned admissions stay
at **107/211**. All five selected Release regressions passed. The archived
inputs, derived battle checkpoints, ARM exporter inputs, and logs are
under `build/watchbeast-197`. All live saves matched their intake copies.
