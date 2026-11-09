# Shared scripted battle escape in 0.1.193

Flee, battle Teleport, and Ninjutsu Smoke Bomb use the original BSC
start-flag word, screen fade and wait, and phase-5 transition. The
authored scripts check whether the formation permits escape and own
the effect and message timing. The scheduler owns the party run-off
and original scene exit. The field sees result 2, and the battle never
enters the victory reward phase. Battle Teleport follows this battle
return and is separate from the field Magic menu's dungeon warp.

FFOracle documents the script contract in `docs/formats/battle_scripts.md`
and models the scheduler in `ffd/battle/escape.py`. Twenty whole-action
ARM vectors were replayed through the model. The native phase-5 owner
matched the resulting 100 phase-5 call boundaries, including fields,
object positions, and ordered service counts. The frozen fixture SHA-256
is `f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228`.
The focused Release checks cover the BSC handoff, scheduler dispatch,
movement and screen waits, missing owners, and existing phase-6 behavior.

| Android Debug specimen | Archived stop frame | Field control restored | MP |
| --- | ---: | ---: | --- |
| Flee, command 29 | 9399 | 10103 | 89 → 89 |
| Teleport, spell 12 | 9354 | 9514 | 89 → 74 |
| Smoke Bomb, spell 228 | 9287 | 9422 | 89 → 79 |

The three archived terminal and pre-tick states verified before retry.
Each retry displayed the authored escape result, ran the effect and fade,
passed phase 5 once, and restored field control on Map 1 with the same
wallet and inventory. The complete input journals reproduced the final
field state. Opening Preview rendered the Flee effect and the field
after battle Teleport. A Teleport fixture with the native no-escape flag set
displayed the refusal and stayed in battle after its original 15 MP cost.

The 4,580-context retail census changed two cast preflights, Teleport and
Smoke Bomb. Learned admissions rose from 89 to 91 of 211. All other rows
and the census story metrics matched 0.1.192. Ordinary held escape and
the separate phase-7 path keep their existing boundaries.
