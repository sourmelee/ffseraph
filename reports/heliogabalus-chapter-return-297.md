# Heliogabalus campaign return, 0.1.297

Formation 123's Blaster (spell 421) now runs through the shared BSC action
engine. The retail action selects the first preset target, rolls 0–100
once, and dispatches status payload 229 for rolls through 70 or payload 44
otherwise. The impact effect depends on status acceptance. The native BSC
regression exercises both roll boundaries, accepted and rejected status,
and the two effect waits. FFOracle matched 32 original ARM attack cases
for each payload. The live retry applied the accepted status to actor 1
at frame 1328450 with the caster's MP unchanged at 2500.

The formation's ending also writes the low battle-start flag at bank-0
script 297 PC `0x9117`, followed by the existing one-byte latch clear.
Ordinary battle scripts now use the same start-flag owner as action
scripts. Twenty-four ARM cases matched FFOracle's flag writes. Native
tests cover the archived missing-owner boundary and unrelated state
preservation. Both ARM comparisons used binary SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The battle-script and 1280-case spell suites passed.

Android 1.2.0 and converted Mobile both restored the exact Blaster stop
from the healed File 1 route, fingerprint `11665923608150923231`. They
cleared Formation 123 at frame 1329236 with persistent fingerprint
`11040346561840037500`. The route continued through Maps 1200, 1300 and
1301, passed the chapter save prompt and continued to Chapter 3, *A Dance
with Death*, story bank 7. Both runs produced an ordinary field save on Map 1,
tile (86,43), frame 1336019, fingerprint `235631276036980793`. The shorter
independent run from a fresh File 1 copy reached the Formation 123 ending
before exhausting its input budget. The exact continuation covers the
remainder from the preserved File 1 journal.

**Portable File 29** is the ordinary Map 1 checkpoint. Its four active
members have full HP and MP. The local copy is
`build/heliogabalus-297/chapter-3-healed.ffsave`, SHA-256
`61d2d74fc3c4bb5e89b8e826372bce6bf862fd2aae8150bc29792a3d530e4425`.
Both asset sets loaded the same file, rendered at 640×384 and reached
persistent fingerprint `10163005856954833583` at frame 1336061. File 1
remains in its original slot. The verified continuation encountered no
new engine stop before this checkpoint. Play beyond the checkpoint
remains unverified.
