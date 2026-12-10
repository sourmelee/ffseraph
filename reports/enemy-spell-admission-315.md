# Enemy spells and the formation sweep (0.1.315)

Started from FFSeraph 0.1.314 (`6bcf534`). The trigger was an owner stop log:
`BattleScene retained Spell 451 execution requires its native family owner: formation 85 from Map 600`.
Evidence order as usual: FFOracle `formats/battle_scripts.md` and the retail data first, then
live runs.

## Result

| | Before (0.1.314) | After (0.1.315) |
| --- | --- | --- |
| Retail formations swept (all 16 story banks) | 1,871 | 1,871 |
| Formations that reach a stop | **114** | **2** |
| Enemy spells monster AI can cast | 267 | 267 |
| …that stop at the spell family gate | 47 + 3 | 2 (328, 445) |

Two owners changed:

1. **45 enemy action scripts admitted.** Each spell's effect is its own bank-1 action script
   (magic record `+0x36` equals the spell id). The scripts use only opcodes that are already
   exercised by the 111 audited shared scripts. Every ATK_CAST payload they use already has an
   owner (`scriptPayloadRecord` or an owned direct-cast family).
   - Admitted: 280, 281, 284–287, 289, 290, 292–295, 397, 411, 447, 450, 451, 453–455,
     457, 458, 461–464, 466, 471, 472, 475, 476, 479, 480, 488, 491, 495, 497, 500, 501,
     504–507, 509 and 510.
   - The list grows from 111 to 156.
2. **Enemy auto statuses.** `SetBtlEnemyParam` now calls the existing timed-status owner
   (`applyBattleTimedStatus`) for each auto-status bit k with duration 10, in bit order, as
   the original does (FFOracle `battle_resolution.md` §2.4, ARM).
   - Before, any bit other than Float stopped the battle.
   - That cleared monster 607's Reflect (bit 13) in five bank-12 formations (71, 73, 77, 78
     and 79).
   - Sessions archived at the old stop replay to it (`battleEnemyStatusLegacyPrefix`).

Confidence:
- **HIGH** for which script each spell runs (record data).
- **MEDIUM** for the admitted behaviour. Each cast completed live in the lab below with
  the normal RNG. It was not compared with an ARM vector, and the party survived every cast,
  so a KO path was not observed.

## Tools added

Both are new modes of `ffseraph_battle_sweep`, defined in `tools/formation_sweep.h`.

- `--formation-sweep FIRST LAST [CAP [DEFEND [IDS]]]`
  - Loads the prepared Debug field (`debug-party-prepared-122.ffs`) once and captures it
    as a native save.
  - For every formation of story banks FIRST..LAST, it loads that save, sets story bank
    variable 5:0, and calls `startDebugEncounter(formation, 0)`.
  - The party defends for DEFEND frames (5,000 by default) so monster AI runs its
    repertoire, then attacks until the battle ends or reaches CAP (12,000 by default).
  - It writes one JSON line per formation: runtime, bank, formation, outcome, frames,
    reason and enemy ids. FFSeraph messages and ids only.
  - The 0.1.315 result is [`formation-sweep-315.jsonl`](formation-sweep-315.jsonl).
- `--enemy-spell-lab SPELL:MODE,...`
  - Starts Goblins ×2 (bank 0, formation 1). In the loaded copy of `bsc.dat` (never on
    disk), it rewrites the Goblin AI body to `TARGET <mode>; ACTION 1 <spell>; END_ACTION`.
    The party defends.
  - A case passes when two enemy casts start and return without a stop.
  - The mode is the one retail AI uses before that spell (FFOracle `bsc_disasm.py
    --actions`). Mode 250 (0xFA, last attacker) needs a counter, so the lab uses 2 there.
  - Exit 2 when any case fails, so the CTest `enemy_spell_lab` pins all 45 admissions.

## Lab, before and after

Baseline: all 108 enemy spells that a static family census left unowned.
- 52 already completed through context owners.
- 47 stopped at the family gate.
- 9 stopped on the lab's own mode 250 (a harness artefact, rerun with mode 2: 6 completed,
  3 were gated).

Admitting the 50 gated scripts:
- 45 completed.
- Five reach a further missing owner, so they stay gated. That way they stop before MP
  or RNG are spent.

| Spell | Further stop |
| --- | --- |
| 328, 502 | `Script ATTACK magic requires its native damage payload owner` (op 0x6e) |
| 445 | opcode 104 (0x68 COMMAND) has not been reconstructed for this frame |
| 489 | `Native BSC actor parameter write 5 requires its original handler` |
| 503 | `Battle script background fade requires its original backdrop owner` (op 0x19) |

## Remaining stops and limits

- **Formation 202, bank 5 (monster 257):** Spell 445, above.
- **Formation 176, bank 10 (monster 506):** op 0xD2 PAL_FADE with selector 0 while no actor
  is selected. What the original does with a NULL actor is open (FFOracle
  `unresolved_questions.md` 8c); kept as a stop until an ARM vector exists.
- **11 formations did not finish within 60,000 frames,** with no stop seen: bank/formation
  0/152, 0/155, 3/113, 4/149, 6/212, 7/150, 8/154, 9/183, 10/126, 11/227 and 12/12.
  - They are most likely scripted fights that wait for story conditions or are not meant to
    be won by attacking.
  - A stop later in those fights is not excluded.
- **What the sweep does not cover:**
  - Player abilities beyond Attack and Defend, and items.
  - Story battles with their own event context: the sweep starts each formation from the
    Debug field, not from its story map.
  - Counters that only trigger on specific player actions.
- **Player spells:** the isolated preflight of the Debug party's 211 learned spells passes
  the family gate for 210. The exception is Moogle Dance 195 (script 186), which needs the
  live destination anchors the leaf probe does not supply.

## Validation (Linux, retail 1.2.0 data)

- `shared_action_admission_contracts`, `battle_enemy_contracts` (new auto-status case) and
  `enemy_spell_lab` (45/45) pass.
- The formation sweep took about 40 min on two cores for all 1,871 formations, and about
  25 min for the 60,000-frame reruns.
