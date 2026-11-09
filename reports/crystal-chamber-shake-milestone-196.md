# Crystal Chamber random shake in 0.1.196

The ordinary campaign resumed from the Map 1007 field-return journal at
frame 94614. It reached the Crystal Chamber through Crystal Temple
Maps 1002, 1017, 1003, 1004 and 1005. The route used normal walking,
interaction, battle commands and result confirmation. It reached Map 1009
with field control at frame 97072, fingerprint `10129564455098588007`.

The chamber's cutscene stopped in the field frame tail when a random shake
requested the shared game RNG. The existing shake evaluator now draws
through the same generator and draw counter as field scripts and battles.
It keeps the original signed remainder and zero-bound behavior. The
runtime reproduces an archived missing-provider failure before resuming
from its successful input prefix.

FFOracle specifies the two axis draws in `ffd/field/screen.py` and
`docs/formats/events.md`. The frozen field-screen vectors have SHA-256
`6d146b25b19f0c67a900ecb2ec3436b4f25692c03d7f85d0bc94fbf32e125db4`.
A focused Android ARM comparison checked 35 original `GameClass::Rand`
result and draw-count cases, including zero and signed bounds, against
library SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The native screen suite passed 366 checks. Its new integration case runs
a finite random shake and verifies that the following field-script and
battle rolls consume the subsequent words. The title/save regression
also passed.

The archived failed frame and successful prefix at frame 97675 verified
before the retry. The next frame consumed exactly two RNG words
(`18622 → 18624`) and stored offsets `(1, 0)`. The authored shake starts
steady with duration zero and clears at frame 98301 without a timed
completion trigger. The scene
continued into the original Watchbeast encounter, formation 152, and
reached the enemy's Blaze action at frame 99070. The next boundary is the
native family admission for spell 362, an enemy formula-8 HP cast. The
full journal replay reproduced the stopped battle at fingerprint
`6539031670304705257`.

The new route and failed action are captured under `build/campaign-196`.
No player or Debug save was written. Battle support was outside this
milestone, so the learned admission count remains last measured at
107/211.
