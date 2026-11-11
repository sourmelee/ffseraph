# Player abilities in 0.1.213

Starting FFSeraph commit `d4ef4a7` (0.1.212), branch `feature/player-abilities-tent`.

## Result

**89 of the 97** player abilities that stopped in the Debug-party sweep now
complete (86 in 0.1.212, 3 more here); 8 still stop at a named boundary.

| Owner | Original routine | Evidence | Confidence |
|---|---|---|---|
| `ACTION magic` / `ACTION item` from a party actor: target mode / handle per pass (`+0x434`, `+0x448`, `+0x618`), the attack-modifier bits, `+0x46c` / `+0x468` / `+0x424 + 4·pass`, play action 2 | `BSC_SetAction` side-0 branch (libjniproxy.so_new.c:101313) | decompile; `party_action_contracts` | MEDIUM (no ARM run of the party branch) |
| Last bank-1 record ends at the section end | BSC container layout | FFOracle `ffd/bsc/container.py`; script 848 parses | HIGH |
| Technique records, categories 16 and 19 | `ChrActionMagic` / `SetMagicDamage` | ARM: 2304 whole-image runs (was 2048), records 213 and 233 added | HIGH |
| `ChrActionExec` action 27, `EneActionZanntetuDead` | libjniproxy.so_new.c:100672 | decompile; `party_action_contracts` (steps, strips) | MEDIUM (no ARM raster of the strips) |

## Newly completed (3)

| Spell | Name | Script | Sweep result |
|---|---|---|---|
| 56 | Odin | 56 | both Hornets KO (Zantetsuken) |
| 185 | Iai | 185 | E5 KO (Zantetsuken) |
| 192 | Alabaster Veil | 192 (`ACTION magic 213`) | returns; MP −55; no HP / status-word change on the party |

The Alabaster Veil row only shows that the script runs to its end: its effect
does not land in the status word the sweep reads, so the result itself is
covered by the technique ARM images of record 213, not by the sweep.

## Still stopping (8)

| Boundary | Abilities |
|---|---|
| ATK_CAST payload 57 (status removal) keeps its guard | Unicorn |
| Effect animation parse | Argy (`Animation record span exceeds subsection`), Chakra (`Truncated animation entry`) |
| Row change: actor parameter 50 (`+0xa0`, `SetPlayerBasePos`) | Battle Orders, Misty Charge |
| Singles | Final Thrust (`0x37` STATUS_BITS), Moogle Dance (effect leaves the caster at x ≈ 36,700), Midareyuki (flag bank 5 key 2) |

## Story stop

The user's formation-6 battle on Map 1 (bank-1 script 848, Crystal Eye) stopped
on the party `ACTION magic`. It now replays 3000 ticks with no stop. Script
848's other branch, `ACTION ability 1`, is the Attack child the party attack
owner of 0.1.189 already runs (correction: the first version of this report
said it stops).

## Limits

- The Zantetsuken strips were checked against the decompile, not against an
  original frame.
- Default target selection for a party `ACTION` (target mode −1) is not
  integrated and stops.
