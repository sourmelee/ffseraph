# Automatic stops and Fusion in 0.1.202

Starting FFSeraph commit `424771648a18860691b5f53d5908a1b04c1cb5d6`.
FFOracle `6352ff8` specifies the action in
`docs/formats/battle_resolution.md` §8.12 and
`ffd/battle/action.py`. The native action runner now learns a Fusion,
refreshes the persistent member and live command list, and rewrites
the active pass to the learned spell with the original target mode.
It retains the source mode, displays the learning message, and runs
the white flash and effect 1/6 before resuming the cast without an
MP payment. The learned spell still uses its normal execution family.

## Verification

All four selected Release tests passed (`battle_action_exec_contracts`,
`battle_spell_contracts`, `battle_effects_contracts`, and
`title_frontend_windows`). Fifteen scoped comparisons against the
original Android ARM action routine matched the learning update,
service call order, effect arguments, and flash steps. The original
library SHA-256 was
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

Manual stop 284 came from a regular Mobile campaign battle on Map
1004, formation 70. The archived terminal fingerprint
`3882997359259144653` and its preceding fingerprint
`11097659699710186028` matched. The retry learned Magic Bomb (156)
for member owner 1 at frame 97660. The white flash and battle effect
drew, the cast completed, and the effect released by frame 97796.
Caster MP stayed at 30. The retry used 53 RNG draws through the
learning frame and 56 through cast completion. The completed
checkpoint reproduced fingerprint `10851120261953519346`.

## Stop history

The active log went from 17 entries to 7. Earlier milestones cover
entries 201, 211, 233, 234, 241, 248, 250, 258, and 267. Entry 284
was removed after the Fusion replay. The original log, capture
bundles, and starting save hashes are under
`build/automatic-stop-triage-202/intake-20261109-133251`.
The Fusion replay proof is under `build/automatic-stop-triage-202`.

| Entries | Remaining implementation boundary |
| --- | --- |
| 216 | Ivory Slash (225), script 92 with a child action |
| 218 | Raging Fist (115), script 111 with ATTACK sub-operation 0 |
| 249, 270 | Darkness (95), script 95 with a child action and ATTACK sub-operation 4 |
| 260 | Precise Shot (147), script 145 with a child action |
| 287 | Black magic record 48, script 48 with target save, palette work, and ATTACK sub-operation 3 |
| 288 | Summon record 232, direct KO status application |

Entries 270, 287, and 288 reproduced against the matching Mobile
assets and text layout. The other four rows retain their historical
stop evidence. All nine player saves matched their starting hashes.
The full battle census and Debug sweep were skipped. The separate
campaign checkpoint on Map 9 remains at `SetConnect`.
