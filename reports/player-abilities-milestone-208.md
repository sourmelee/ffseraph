# Player abilities in 0.1.208

Starting FFSeraph commit `c67385d` (0.1.207), branch `feature/player-abilities-tent`.
This batch is ARM-first: every new owner was written against vectors produced by
running the original `libjniproxy.so` routine (`tools/export_*_arm.py`).

## Result

**52 of the 97** player abilities that stopped in the Debug-party sweep now
complete (40 in 0.1.207, 12 more here); 45 still stop at a named boundary.

| Owner | Original routine | Vectors | Confidence |
|---|---|---|---|
| ATK_CAST payloads: all 34 magic records any player action script casts | `SetActionMagicAttack` (hit test + `SetMagicDamage`) | 1428 whole battle images + RNG counts, `script_payload_arm.txt` | HIGH |
| Lowered factors: timed statuses 7 (Atk−), 9 (Def−), 11 (MDef−) and interval passes with them active | `SetMagicStatus`, `CheckChrStatusInterval` | 288 setters + 768 interval passes, `factor_down_arm.txt` | HIGH |
| Status palette for lowered factors and for the state / act events (state bits 26 and 3, act bit 2) | `SetStatusPal` + palette controller frames | 90 profiles, 5220 frames, `factor_down_palette_arm.txt` | HIGH |
| Parent cast tail after ATK_CAST (steps 100 / 101 with the payload id left in `+0x46c`) | `ChrActionMagic` | decompile only; live sweep | MEDIUM |
| Back-attack effects: drawn inside the mirrored scene matrix (`Flip(1)`, `Translate(-490)`) | `BattleDraw` (c:65466–65478) | decompile; exact reflection test on a retail effect | HIGH for the transform |

The first row also settles the open point of 0.1.207: the 20 payloads admitted
there on family ownership alone match the original on every profile.

Two things the vectors caught: the colour for Def− is `0x008000ff`, not the
`0x808000ff` a first reading of the decompile gives (that one is MDef− only);
and the payload cast needs no family at all for plain HP / status / timed
records, only the generic `SetMagicDamage` shape.

## Newly completed (12)

| Spell | Name | Script | Cost | Paid | Observed |
|---|---|---|---|---|---|
| 85 | Enrage | 86 | 5 | 5 | — |
| 98 | Last Resort | 97 | 10 | 10 | — |
| 105 | Lancet | 101 | 8 | -6 | P0 +119 HP; E5 -20 HP, status 0x2000→0x80 |
| 133 | Wonder Step | 134 | 44 | 44 | — |
| 134 | Trance | 127 | 10 | 89 | — |
| 152 | Attack: Vitals | 148 | 16 | 16 | E5 -20 HP, status 0x2000→0x80 |
| 176 | Capoeira | 177 | 18 | 18 | E5 -20 HP, status 0x2000→0x80 |
| 183 | Grand Delta | 175 | 54 | 54 | E5 -20 HP, status 0x2000→0x80; E6 -20 HP, status 0x2000→0x80 |
| 184 | Meltdown | 184 | 45 | 45 | P0 -262 HP; P1 -262 HP; E5 -20 HP, status 0x2000→0x80; E6 -20 HP, status 0x2000→0x80 |
| 188 | Malediction | 188 | 18 | 18 | — |
| 193 | Shock | 193 | 49 | 49 | E5 -20 HP, status 0x2000→0x80; E6 -20 HP, status 0x2000→0x80 |
| 221 | Pommel | 89 | 15 | 15 | E5 -20 HP, status 0x2000→0x80 |

Notes: Last Resort and Trance only set the caster up (Doom plus raised
parameters; Trance also spends all MP, which its script does as MP damage).
Lancet returns MP (its script drains both). Meltdown damages everyone,
party included, as its record says. Wonder Step and Malediction choose among
payloads at run time; all their payloads are ARM-verified, but only one Wonder
Step branch and the no-ailment Malediction path were seen live. Capoeira's
last branch was exercised with a forced selector in a scratch build.

## Still stopping (45)

| Boundary | Count | Abilities |
|---|---|---|
| Follow-up of a scripted cast | 4 | Argy (`Animation record span exceeds subsection`, an effect asset), Moogle Dance (its dance effect leaves the caster's object at x ≈ 36,700, so the walk home needs about 3,000 frames; an effect-playback fault, not a script one), Aim: Legs (`PlayStanEfc`, the stun effect of Roar), Iai (`ChrActionExec action 27`, instant death) |
| ATTACK sub-operations 1 / 2 (ATK_MAGIC) and others | 6 | Lotus Strike, Steal Hearts, Vacuum Wave, Runic Requiem, Battle Orders, Misty Charge |
| Spell family without a script owner | 15 | Noxious Gas, Flash, War Cry, Roar, Chakra, Lovely Lullaby, Restful Refrain, Dire Dirge, Cure Waltz, Drain Samba, Osmose Dance, Heal Waltz, Mighty Guard, Stunner, Image |
| Opcode `0xfa` EVENT_START (summon sequences) | 12 | Ramuh, Titan, Shiva, Ifrit, Odin, Unicorn, Leviathan, Alexander, Diabolos, Bahamut, Dance of Veils, Gigaflare |
| Battle effect layer ownership | 4 | Sylph, Chocobo, Phoenix, Dark Judgment |
| Single stops | 4 | Final Thrust (`0x37` STATUS_BITS), Alabaster Veil (SetAction enemy command), Midareyuki (flag bank 5 key 2), Charge (SetValue type 1) |

## Limits

- The sweep enemies still die to almost any hit, so statuses landing on a
  survivor are covered by the ARM images, not by the live sweep.
- The parent-cast tail and the back-attack transform rest on the decompile,
  not on an ARM run.
- Running the exporters needs the user's own `libjniproxy.so`; fixtures hold
  synthetic actors plus the retail magic record fields each profile uses.

## Archived replays

Save states from 0.1.207 and earlier that stopped at a boundary owned here
(the per-spell family stop of the 12 abilities, the timed-status stop for
types 7 / 9 / 11) drop only their failed final tick on upgrade. A display stop
such as the mirrored canvas was never written into a save state.
