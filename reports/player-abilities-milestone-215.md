# Player abilities in 0.1.215

Starting FFSeraph commit `eb7ff00` (0.1.214), branch `feature/player-abilities-tent`.

## Result

**94 of the 97** player abilities that stopped in the Debug-party sweep now
complete (92 in 0.1.214, 2 more here); 3 still stop.

| Owner | Original routine | Evidence | Confidence |
|---|---|---|---|
| An empty animation entry reads the record at its offset (the next non-empty entry's) | `MtxAnmCtrl::SetAnimeData(long, int)` (libjniproxy.so_new.c:36640): `base + offset`, no size; callers in `EffectPlay` pass the table word | decompile; `summon_effect_canvas` checks 4/9–4/12 against 4/13 | HIGH |
| A loop index is bounded by the record, not by the loop table | same: only the loop table base is kept (`+0xd0`) | decompile; 4/97 sequence 5 reads `{1, 1, 0}` from the key table | MEDIUM (whether an effect ever plays that sequence is not traced) |

Retail data: btlanm bank 4 has 53 empty entries and bank 6 one; 4/97 is the
only record whose loop index runs past its loop table. Every other record of
the archive parses as before.

## Newly completed (2)

| Spell | Name | Script | Sweep result |
|---|---|---|---|
| 112 | Chakra | — (technique, direct cast) | P0 +561 HP |
| 61 | Argy | 62 | P1 +757 HP (one of its random casts) |

## Still stopping (3)

| Boundary | Abilities |
|---|---|
| BSC write of actor parameter 50 (row `+0xa0`): the original sets the row and calls `SetPlayerBasePos` (base x `+0x63c`); what then walks the other party members to the new base is not traced | Battle Orders, Misty Charge |
| Bank-0 effects 57 / 58 leave the caster at x ≈ 36,700 | Moogle Dance |

## Limits

- Argy's sweep run took one random branch; the others cast payloads 8, 15,
  17 and 212, which the payload ARM images cover.
