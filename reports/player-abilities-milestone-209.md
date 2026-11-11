# Player abilities in 0.1.209

Starting FFSeraph commit `0c96dc3` (0.1.208), branch `feature/player-abilities-tent`.
Same method as 0.1.208: each new owner was written against vectors produced by
running the original `libjniproxy.so` routine (`tools/export_*_arm.py`), or,
where noted, against the decompile only.

## Result

**72 of the 97** player abilities that stopped in the Debug-party sweep now
complete (57 in 0.1.208, 15 more here); 25 still stop at a named boundary.

| Owner | Original routine | Vectors | Confidence |
|---|---|---|---|
| Technique spell records: a direct cast (no action script) of a record in categories 4, 5, 6, 8, 9, 10, 11 or 17 that has no effect, HP modes 1–3 or MP mode 1, status mode 0–2 and any timed statuses | `ChrActionMagic` → `SetActionMagicAttack` → `SetMagicDamage` (`CalcMagicHpDamage`, `CalcMagicMpDamage`, `SetMagicStatus`) | 2048 whole battle images, RNG counts and ordered service calls over 16 retail records, `technique_magic_arm.txt` | HIGH |
| Generic `SetMagicDamage`: HP modes 1–4 with drain and undead reversal, MP damage / drain with the ±999 clamp, status modes 1 / 2, all 18 timed kinds | same | the 2048 above plus the 1554 ATK_CAST images of 0.1.208, which now run through the same code | HIGH |
| Stun word effect ("Stun" over the victim when the ATB-reset roll of a timed kind 16 lands) | `PlayStanEfc` (c:95069), called from `DamageActionExec` (c:77498) | decompile: identical to `PlayMissEfc` except effect 0/2 and cell x = 80, width = 72; test on the retail effect asset | HIGH for the constants, MEDIUM for the live path (see Limits) |
| BSC opcode `0x11` BOTTOM_MSG_WAIT (wait bit 0x200) | `BattleScriptExec` | FFOracle opcode table; archived Watchbeast stop replayed | HIGH |

The technique fixture covers attacker, update and effect steps for both sides
and four variants per record (plain; target words `+0x94` / `+0x98` set from
the record's own fields; caster at 0 MP in a back attack; group targeting).
Spell 385 (the Watchbeast's Soul Despair) is
in it too: it is the same record shape cast by an enemy.

## Newly completed (15)

| Spell | Name | Cost | Paid | Observed in the sweep |
|---|---|---|---|---|
| 71 | Noxious Gas | 12 | 12 | — |
| 72 | Flash | 23 | 23 | — |
| 86 | War Cry | 24 | 24 | — |
| 106 | Roar | 19 | 19 | — |
| 117 | Lovely Lullaby | 16 | 16 | E5, E6 status 0x2000→0x2800 (Sleep) |
| 121 | Restful Refrain | 28 | 28 | — |
| 125 | Dire Dirge | 44 | 44 | E5, E6 −20 HP, status 0x2000→0x80 |
| 127 | Cure Waltz | 34 | 34 | P0 +542 HP; P1 +34 HP |
| 128 | Drain Samba | 20 | 20 | P1 +20 HP; E5 −20 HP, status 0x2000→0x80 |
| 129 | Osmose Dance | 5 | 3 | MP drained back |
| 131 | Heal Waltz | 19 | 19 | — |
| 149 | Aim: Legs | 4 | 4 | E5 −20 HP, status 0x2000→0x80 (script 147: Attack, then payload 390 Roar) |
| 222 | Mighty Guard | 48 | 48 | — |
| 229 | Stunner | 19 | 19 | — |
| 231 | Image | 6 | 6 | — |

"—" means the sweep's HP / status-word columns did not move: these records
set timed statuses (factors, Blink, Stop-like timers) or missed, which the
sweep row does not show. Their results are pinned by the ARM images.

## Watchbeast (Map 1009, formation 152)

The archived 0.1.204 stop of this fight (`stop-05.ffs`) now replays through
turn 5 (six MOVEs, "The Guardian is charging up!", opcode `0x11`) and turn 6
(Soul Despair, spell 385), leaves the battle at frame 105090 and returns to
Map 1009. 20,000 idle ticks after that raised no stop. Idle ticks only: the
story after the fight has not been played by hand.

## Still stopping (25)

| Boundary | Count | Abilities |
|---|---|---|
| Opcode `0xfa` EVENT_START (summon sequences) | 12 | Ramuh, Titan, Shiva, Ifrit, Odin, Unicorn, Leviathan, Alexander, Diabolos, Bahamut, Dance of Veils, Gigaflare |
| Battle effect layer ownership | 4 | Sylph, Chocobo, Phoenix, Dark Judgment |
| Effect asset parsing | 2 | Chakra (`Truncated animation entry`), Argy (`Animation record span exceeds subsection`) |
| Follow-up of a scripted cast | 2 | Moogle Dance (its effect leaves the caster's object at x ≈ 36,700; the walk home then needs about 3,000 frames), Iai (`ChrActionExec action 27`, instant death) |
| Row change: actor parameter 50 (`+0xa0` and `SetPlayerBasePos`) | 2 | Battle Orders, Misty Charge |
| Single stops | 3 | Final Thrust (`0x37` STATUS_BITS), Alabaster Veil (SetAction enemy command), Midareyuki (flag bank 5 key 2) |

Chakra's damage and status results are in the technique fixture and match;
what stops it is the loader for its effect animation.

## Limits

- The stun word was not seen live. The sweep enemies die to the first hit, so
  the ATB-reset roll never landed on a survivor. The effect itself is tested
  on the retail asset and the `DamageActionExec` branch was re-read against
  the decompile, but no ARM run covers that branch.
- Technique categories are limited to the eight that the 16 fixture records
  span. A record of another category keeps its stop.
- Not run on the Linux check machine: the long live stories (`*_magic_live_story`
  and similar), which exceed its time limit; they run in the Windows ctest.
- Running the exporters needs the user's own `libjniproxy.so`; fixtures hold
  synthetic actors plus the retail magic record fields each profile uses.

## Archived replays

Save states from 0.1.208 and earlier that stopped at a boundary owned here
(the per-spell family stop of the 15 abilities and of spell 385, the
`PlayStanEfc` stop, the opcode `0x11` stop) drop only their failed final tick
on upgrade.
