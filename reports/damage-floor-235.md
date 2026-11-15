# Damage floors in 0.1.235

A completed player step on a damage floor now applies damage before walking
Poison. It reads the effective collision flags and the player flag, then
visits the current party in slot order. It skips Stone, KO, and status bit 13.
Each remaining member loses a tenth of current HP with the retail divisor,
with a minimum damage of 1 and a minimum surviving HP of 1. It requests
the original secondary sound. Walking Poison still uses max HP and the
primary sound channel.

FFOracle `94b763edcf02af689f900c1cd165d3afc747d149` specifies these routines in
`ffd/field/hazards.py`. The 60 floor cases in the native regression fixture
are projected from `tests/fixtures/field_hazard_vectors.json`, SHA-256
`b9671600916409051aa35c8045d73995a7ec9656da8bbba5fc8a971fcf19f641`.
The original ARM library is identified by SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The live walking regression adds an effective damage flag to one cell in
an isolated World Map 1 test. It checks the completed step, current-HP
damage, secondary sound and that an idle tick does not apply damage again.
The retail floors are on layer 0 of Maps 1504 and 1514 in scenario pack 6
(32 cells each in both asset sets). The live runtime currently opens
scenario pack 0, so this exercise does not claim a campaign visit to
those floors. The archived failed-tick format retains its legacy predicate.
