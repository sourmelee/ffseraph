# Player abilities in 0.1.214

Starting FFSeraph commit `e1861b0` (0.1.213), branch `feature/player-abilities-tent`.

## Result

**92 of the 97** player abilities that stopped in the Debug-party sweep now
complete (89 in 0.1.213, 3 more here); 5 still stop at a named boundary.

| Owner | Original routine | Evidence | Confidence |
|---|---|---|---|
| BSC `0x37` STATUS_BITS: u8 field, big-endian s32 mask, u8 mode; field word of the selected actor `\|=` mask (mode 0), `&= ~mask` (mode 1), unchanged otherwise; fields as IF STATUS | inline in `BattleScriptExec` (libjniproxy.so_new.c:74964), `GetBuffToLong` (c:62142) | decompile; FFOracle `battle_scripts.md` §6; contract test | HIGH |
| Bank-5 flags below 0x1000 in shared action scripts: `+0x7de8` bits (bit 2 = back attack) | `BSC_GetFlag` / `SetFlag` | decompile; FFOracle §5; the word is already owned by BattleInitiative | HIGH |
| ATK_CAST payloads with status mode 2 (removal) | `SetActionMagicAttack` → `SetMagicDamage` | ARM: payload 57 on 42 profiles; 2184 images in the fixture (was 2142) | HIGH |

The status-removal guard was kept in 0.1.208 because the plain payload owner of
that release did not match. `generalMagicDamage` (0.1.209) already covered
status mode 2; the guard had not been widened. A scratch `--all` run over the
113 bank-1 payloads now gives 109 matching records and 4 guarded ones (323,
328, 388, 502), with no differing image.

## Newly completed (3)

| Spell | Name | Script | Sweep result |
|---|---|---|---|
| 57 | Unicorn | 57 | P1 +757 HP (no status on the party to remove) |
| 99 | Final Thrust | 100 | returns; at full HP its `IF hp% >= rand(100)` takes the zero-power branch, so no damage (the max-HP formula branch is not reached in the sweep) |
| 198 | Midareyuki | 196 | E5 KO (three Attack children; front-attack effects 51–53) |

## Still stopping (5)

| Boundary | Abilities |
|---|---|
| Effect animation parse | Argy (`Animation record span exceeds subsection`), Chakra (`Truncated animation entry`) |
| Row change: actor parameter 50 (`+0xa0`, `SetPlayerBasePos`) | Battle Orders, Misty Charge |
| Effect leaves the caster at x ≈ 36,700 | Moogle Dance |

## Limits

- The back-attack variants of Midareyuki (effects 95–97) were not reached: the
  sweep battle is a front attack.
- Final Thrust's instant-kill branch (damage = target max HP through
  ATK_FORMULA, an owner verified in 0.1.192) needs a caster below full HP; the
  sweep only covers the miss branch.
