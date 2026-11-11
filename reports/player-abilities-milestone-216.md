# Player abilities in 0.1.216

Starting FFSeraph commit `cb074ce` (0.1.215), branch `feature/player-abilities-tent`.

## Result

**96 of the 97** player abilities that stopped in the Debug-party sweep now
complete (94 in 0.1.215, 2 more here); only Moogle Dance still stops.

| Owner | Original routine | Evidence | Confidence |
|---|---|---|---|
| BSC write of actor parameter 50: `+0xa0 = value & 1` (a negative value is 0), then `SetPlayerBasePos` | `BSC_SetParamValue` case 0x32 (libjniproxy.so_new.c:102938); `SetPlayerBasePos` (c:88705): players only, base x `+0x63c` = 400 / 412 (front / back) + 12 × slot | decompile; FFOracle `bsc_exec.set_param_value`; contract tests | HIGH |

`BSC_SetParamValue` does not call `MoveBasePos`, so the model stays where it
stands until its next return home (MEDIUM: what the original draws in between
was not traced against a frame).

## Newly completed (2)

| Spell | Name | Script | Sweep result |
|---|---|---|---|
| 168 | Battle Orders | 169 | P0 and P1 to the back row (base x 400 → 412, 412 → 424) |
| 175 | Misty Charge | 176 | E5 KO, then the caster to the back row (400 → 412) |

The sweep now writes `row_before` / `row_after` and `base_x_before` /
`base_x_after` for every actor, which is how these rows were checked.

## Still stopping (1)

| Boundary | Ability |
|---|---|
| Bank-0 effects 57 / 58 leave the caster at x ≈ 36,700 | Moogle Dance (spell 195, script 186) |
