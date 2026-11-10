# Player abilities in 0.1.207

Starting FFSeraph commit `31b1eaa` (0.1.206 plus the party-menu fix), branch
`feature/player-abilities-tent`. Evidence order as usual: FFOracle
`formats/battle_scripts.md` (ARM-verified opcode table) first, then the retail
`bsc.dat` scripts, then live runs.

## Result

A live sweep of every player spell / technique the Debug party can submit
(232 trials, formation 3 from Map 1) had 97 that stopped. **40 of those 97 now
complete** and return to the command menu; 57 still stop at a named boundary.
Every completed cast pays its MP once (Dragon Soul shows a second MP write:
its own script deals maximum-MP damage to the caster).

Three owners were added:

1. **Opcode `0x50` MOVE** (u8 mode, s16 x, s16 y, u8 frames; modes 0 relative,
   1 home, 2 forward, 3 absolute). This is also the stop the Map 1009 /
   formation 152 enemy script reached at pc 6022. Confidence HIGH for decode
   (FFOracle table), MEDIUM for the on-screen motion of modes 0 / 3, which
   reuse the existing actor-move primitive and were not compared frame by
   frame with the original.
2. **Shared action scripts**: `0x32` / `0x33` SHAKE and `0xe6` ACTOR_ORDER are
   wired for them, and the admitted list grows from 5 to 45 bank-1 scripts.
3. **ATK_CAST payload families**: `SetActionMagicAttack` resolves its payload
   through the same hit and damage owners as a direct cast, so a script may now
   cast any record a direct cast already owns (Confuse, Silence, Poison,
   Berserk, Araise, the elemental spells ...), not only the plain HP family.

## How a script got on the list

- Static audit of the disassembly (`Python/tools/bsc_disasm.py --json`): every
  opcode in the script is implemented and every ATK_CAST payload is owned.
- The ability completed in the live sweep with the normal RNG.
- For scripts with a chance branch, a scratch build forced the roll so the
  branch ran (Taunt applied Berserk, status `0x200`, to both enemies).

Scripts that passed the sweep only because a roll failed were kept out: Aim:
Legs, Attack: Vitals, Iai, Pommel, Capoeira, Malediction, Steal Hearts, Wonder
Step.

## Limits of the evidence

- The sweep enemies are two 20 HP Hornets with Float. Most damaging abilities
  kill the target outright, so an added status on a *surviving* target was only
  observed for Berserk. The other payloads use the same owner as their direct
  casts; confidence MEDIUM until seen on a tougher enemy.
- Earthshatterer (earth element) dealt nothing: Float misses, which matches the
  hit rule. Guard and Bonecrusher only set actor flags / parameters. Osmotic
  Slash and White Draw returned MP. None of these four were compared with an
  ARM vector.
- No new ARM vectors were generated in this batch; the new CTest
  `shared_action_admission_contracts` covers decode, admission and the guards.

## Completed (40)

Columns: spell id, name, bank-1 script, MP cost, MP actually paid, observed
HP / status changes (P = party slot, E = enemy slot).

| Spell | Name | Script | Cost | Paid | Observed |
|---|---|---|---|---|---|
| 47 | Meteor | 47 | 58 | 58 | E5 -20 HP, status 0x2000→0x80; E6 -20 HP, status 0x2000→0x80 |
| 83 | Strike | 84 | 4 | 4 | E5 -20 HP, status 0x2000→0x80 |
| 84 | Bash | 88 | 5 | 5 | E5 -20 HP, status 0x2000→0x80 |
| 87 | Assault | 85 | 28 | 28 | P0 -772 HP; E5 -20 HP, status 0x2000→0x80 |
| 91 | Double Attack | 83 | 16 | 16 | E5 -20 HP, status 0x2000→0x80 |
| 97 | Onyx Wave | 96 | 1 | 1 | P1 -589 HP; E5 -20 HP, status 0x2000→0x80; E6 -20 HP, status 0x2000→0x80 |
| 100 | Ebony Slash | 98 | 28 | 28 | E5 -20 HP, status 0x2000→0x80 |
| 108 | Dragon Soul | 107 | 64 | 89 | P0 -1010 HP, status 0x0→0x80; P1 +757 HP |
| 109 | Kick | 109 | 1 | 1 | E5 -20 HP, status 0x2000→0x80; E6 -20 HP, status 0x2000→0x80 |
| 111 | Aurablast | 113 | 14 | 14 | E5 -20 HP, status 0x2000→0x80 |
| 114 | Dropkick | 116 | 29 | 29 | E5 -20 HP, status 0x2000→0x80 |
| 116 | Earthshatterer | 112 | 28 | 28 | — |
| 136 | Saber Dance | 129 | 34 | 34 | E5 -20 HP, status 0x2000→0x80 |
| 137 | Burning Slash | 135 | 8 | 8 | E5 -20 HP, status 0x2000→0x80 |
| 138 | Freezing Slash | 136 | 8 | 8 | E5 -20 HP, status 0x2000→0x80 |
| 139 | Arcing Slash | 137 | 8 | 8 | E5 -20 HP, status 0x2000→0x80 |
| 140 | Putrid Slash | 138 | 8 | 8 | E5 -20 HP, status 0x2000→0x80 |
| 141 | Muted Slash | 139 | 8 | 8 | E5 -20 HP, status 0x2000→0x80 |
| 142 | Drowsy Slash | 140 | 8 | 8 | E5 -20 HP, status 0x2000→0x80 |
| 143 | Draining Slash | 141 | 10 | 10 | P0 +20 HP; E5 -20 HP, status 0x2000→0x80 |
| 144 | Osmotic Slash | 142 | 10 | 8 | — |
| 145 | Curative Slash | 143 | 8 | 8 | P0 +826 HP |
| 146 | Stoning Slash | 144 | 20 | 20 | E5 -20 HP, status 0x2000→0x80 |
| 148 | Aim: Mouth | 146 | 4 | 4 | E5 -20 HP, status 0x2000→0x80 |
| 150 | Aim: Heart | 149 | 6 | 6 | E5 -20 HP, status 0x2000→0x80 |
| 151 | Quick Shot | 150 | 9 | 9 | E5 -20 HP, status 0x2000→0x80 |
| 153 | Spreadshot | 151 | 19 | 19 | E5 -20 HP, status 0x2000→0x80 |
| 169 | Bonecrusher | 170 | 1 | 1 | — |
| 171 | Taunt | 172 | 16 | 16 | — |
| 172 | White Draw | 173 | 12 | 5 | — |
| 177 | Id Break | 178 | 20 | 20 | E5 -20 HP, status 0x2000→0x80 |
| 178 | Self-Destruct | 166 | 88 | 88 | P0 -1010 HP, status 0x0→0x80; E5 -20 HP, status 0x2000→0x80 |
| 180 | Valiant Blow | 180 | 55 | 55 | E5 -20 HP, status 0x2000→0x80 |
| 181 | Life Divider | 181 | 32 | 32 | E5 -20 HP, status 0x2000→0x80 |
| 186 | Sunder Earth | 194 | 34 | 34 | E5 -20 HP, status 0x2000→0x80 |
| 194 | Final Heaven | 201 | 35 | 35 | E5 -20 HP, status 0x2000→0x80 |
| 196 | Sange | 195 | 6 | 6 | E5 -20 HP, status 0x2000→0x80 |
| 200 | Phantom Rush | 198 | 34 | 34 | E5 -20 HP, status 0x2000→0x80 |
| 223 | Guard | 94 | 10 | 10 | — |
| 224 | Wide Slash | 91 | 35 | 35 | E5 -20 HP, status 0x2000→0x80; E6 -20 HP, status 0x2000→0x80 |

## Still stopping (57)

| Boundary | Count | Abilities |
|---|---|---|
| ATK_CAST payload family not owned yet | 13 | Argy, Enrage, Last Resort, Lancet, Grand Delta, Meltdown, Shock, Moogle Dance (own record: HP or timed status outside the admitted families); Aim: Legs (Roar), Pommel and Wonder Step (Stunner), Capoeira, Malediction (Noxious Gas, Flash) |
| Death payload follow-up (`ChrActionExec action 27`) | 2 | Attack: Vitals, Iai |
| ATTACK sub-operations 1 / 2 (ATK_MAGIC) and others | 6 | Lotus Strike, Steal Hearts, Vacuum Wave, Runic Requiem, Battle Orders, Misty Charge |
| Spell family without a script owner | 15 | Noxious Gas, Flash, War Cry, Roar, Chakra, Lovely Lullaby, Restful Refrain, Dire Dirge, Cure Waltz, Drain Samba, Osmose Dance, Heal Waltz, Mighty Guard, Stunner, Image |
| Opcode `0xfa` EVENT_START (summon sequences) | 12 | Ramuh, Titan, Shiva, Ifrit, Odin, Unicorn, Leviathan, Alexander, Diabolos, Bahamut, Dance of Veils, Gigaflare |
| Battle effect layer ownership | 4 | Sylph, Chocobo, Phoenix, Dark Judgment |
| Single stops | 5 | Final Thrust (`0x37` STATUS_BITS), Alabaster Veil (SetAction enemy command), Midareyuki (flag bank 5 key 2), Charge (SetValue type 1), Trance (status palette event) |

Two Debug loadouts also still stop while the battle is being set up
(`ability-48`: battle condition subtype 5; `ability-82`: `BSC_GetValue` type 4).

## Archived replays

Save states that stopped at one of the boundaries above keep replaying to
their recorded stop: the opcode 50 / 51 / 80 / 230 stops, the ATK_CAST payload
stop and the per-spell family stop of the 40 abilities each drop only the
failed final tick on upgrade (`story_save.cpp`).
