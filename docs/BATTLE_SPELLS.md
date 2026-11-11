# Battle spell selection and early White Magic (0.1.114)

The agreed battle-command batch now covers Equipment, Change, Focus and the
actual early party's White Magic. Diana's Cure, Libra and Poisona complete through
selection, targeting, casting, original effects, pending damage/status application,
parent-command cleanup and the next battle turn. Other spell families remain
explicit boundaries. This is a native reconstruction, not calls into FFOracle.

## Reference inventory

Started from clean FFSeraph ec4f0b351d55544e70b677a7a40ff78fef9d7580.
FFOracle 3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc were clean, committed and unchanged.
No newer committed model updates were available or adopted. Gameplay remains
35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation remains
c0cc6681b255aace4c8695688b418df374d21897, and the scoped menu reference remains
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b. Exact source blobs/hashes are in
[the reference review](../reports/upstream-review-0.1.114.json).
Neither sibling working tree was consumed or modified.

Authority: original ARM64 libjniproxy SHA256
4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e;
original decompile SHA256
9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12.
The cost/action/magic sources match the existing gameplay pin even at the newer
committed Oracle head. Record layout is original runtime layout: magic category
+10, not the unrelated word at+14; category damage adjustment is member+198.
The independent native probes verified these accesses and their arithmetic.

## Shared ownership and supported path

| Owner | Behavior | Evidence |
| --- | --- | --- |
| MakeListToCommand | Category bits in order; learned spells and unknown placeholders; source trimming/padding; castable gate and Memorandom override. Existing knowledge/link resolver remains the authority. | 128 original ARM profiles; exact known/castable bitmaps are prescribed lookup seams. |
| StartBattleMenuSkill / CheckBattleMenuSkill | Native list compression and unusual rounding, phase2, cursor restoration, castable bits, Silence/Toad and MP eligibility. | 37 unchanged original full-BC vectors plus256 independent enable profiles. |
| Desktop controls | Actual original column count; keyboard navigation, descriptions, category glyphs, cost/current MP, Back to commands and target-cancel return. | Real menu/cancel replay and visual capture. Font, window skin and keyboard mapping are presentation seams. |
| GetMagicUseLostValue / CalcMagicUseLostValue | Types0/1/2; party cost adjustments and native minimum/rounding order; one payment when casting begins. | 320 original cost profiles and real MP25 to21/24/22. |
| SetMagicTarget / SetMagicHit | Native eligibility and chosen/all party/enemy modes0/1/4/5/9; original enemy ordering fallback; per-target hit rules and RNG order. | 256 hit profiles; real single/all Cure and enemy Libra. Random fallback, Reflect and Runic owners remain explicit boundaries. |
| CalcMagicDmg / HP application | INT/MND formulas with original signed wrapping, element/defense/revision, per-target spread and all-target scaling; Cure's healing/undead sign; existing pending-HP lifecycle. | 256 original numeric profiles, real healing queued and committed, all-party Cure. No claim that every formula or damage family is integrated. |
| ChrActionMagic2 / MagicUse11 / Effect12 | Native parent/child phases, casting, effects, application requests and normal command return. | Five actual input-journal routes, active spell save/replay and read-only drawing. |
| ChrActionRibra14 | HP/max HP (boss masking), then source weakness messages, scaled message waits and normal return. | Real Libra HP and weakness presentation. |
| ClsStatus | Poison/venom pair removal when either requested present bit is cleared; timer left intact. Other ailments keep their own explicit owner. | 64 original profiles and actual enemy-applied poison removed by Poisona. |

Original ARM probe counts total1280 executions with zero NULL accesses. The
seams are explicit: spell-record lookup, known/castable lookups for selected
profiles, raw GetRand input, allocated list row and intercepted text copying.
They do not claim native widget allocation or whole-game/GPU equivalence.
The 37 full-BC menu vectors are the existing pinned fixture, not rewritten outputs.

## Visual dependencies completed as a unit

All three spells use casting effect3/0. Target effects are Cure4/33,
Libra4/36 and Poisona4/272. Cure owns two children4/279. Poisona owns two4/279
children and one4/280. Each child has its actual controller/animation/texture
references, borrows the original base/target during allocation, then becomes a
nested controller with cleared object anchors and no independent active-list tick.
Parent completion releases child bindings, image references and pool entries.
The battle owner resolves these records and references; the field opening cache
has no prepared binding for them.

MtxEfcData::Draw evaluates nested effects at the parent-selected frame. The
native type4 frame, speed, flip and inherited color are projected into local
child keys at draw time; nested anchor channels and deeper nested drawing follow
the source rules. Drawing does not advance gameplay, RNG or controller clocks.
Existing callers retain the old nested-drawing boundary unless a connected
battle owner opts into the new draw operation. Libra's type5 outline/fill shapes
are drawn by the desktop raster. Existing software geometry/color rounding,
rectangle edge coverage, alpha composition and desktop text are display seams;
no original GPU pixel equivalence is claimed.

Spell names use their original system glyphs. The previous top-message icon
boundary is replaced by the same system atlas owner already used by the HUD.
No AI-generated assets, invented effect images or invisible effect completion.
Integer-only nearest-neighbor gameplay scaling is unchanged.

## Actual routes and checkpoint recovery

The existing opening-encounter journal supplies the real Diana spells1/2/3 and
real party/inventory. Other members attack normally while Diana casts. No MP,
spell knowledge, status or inventory is manufactured for these routes.

| Route | Target / outcome | Target effect frame | Parent return | MP |
| --- | --- | --- | --- | --- |
| Cure | Injured Diana; healing queued through the normal HP lifecycle. | 8463 | 8517 | 25 to21 |
| Libra | Actual enemy; HP and weakness messages. | 8452 | 8687 | 25 to24 |
| Poisona | Normal single target; full effect/turn even without poison. | 8465 | 8519 | 25 to22 |
| All-party Cure | Three live party actors; native scaling and one MP payment. | 8467 | 8522 | 25 to21 |
| Poisoned Poisona | Archived104 failed AddStatus tick is validated/rebuilt, then the enemy's actual poison is applied and cured. | 8787 | 8840 | 25 to22 |

The archived113 reproduction stops at8306/Map1/generation12 with the original
spell-list guard. Failed partial9866144438831722742 and successful
prefix14458346686501124476 are preserved as separate files. They are a newly
reproduced journal, not the user's screenshot's exact inputs. Recovery validates
the complete old failed tick before rebuilding its successful prefix. A tampered
partial fingerprint rejects. The real menu can then open, cancel to commands
without paying MP, and replay the cancelled save. The original Defend-heavy
journal can subsequently reach its unrelated enemy ACTION branch at BSC4188;
that owner remains unsupported. The full spell routes use their own recorded
normal-attack journals and are not claimed as continuation past that guard.

114 accepts compatible97-113 checkpoints with identical assets/layout. Player
saves and historical captures are untouched. Automatic stop capture remains
bounded. See [the milestone report](../reports/battle-spells-0.1.114.md) for final
regression results and [the artifact manifest](../reports/battle-spells-fixtures.json)
for exact hashes.

## Remaining boundaries and next batch

Execution is deliberately scoped to the actual early spell IDs1/2/3. Later
spell IDs, MP/damage/status families, special actions, field magic, group/palette/
shake presentation, Reflect, Runic, scripted enemy spells/items and additional
random target modes require their actual native owners. A selectable list entry
does not claim that those later execution families are finished. Mixed item/spell
command paths retain their existing boundary. Remembered target-cursor and
Memorandom command-memory discrepancies retain existing guards.

The next agreed batch is field event/actor/root queries, including the reported
castle gate request. Walking Poison remains a separate field-status dependency.
Functional field menu screens follow in their own verified slices.

## Technique records (0.1.209)

A direct cast (record `+0x36` = 0, no action script) is owned as a technique
when the spell id is above 3, no earlier family claims it, and the record has:
category (`+0x10`) 4, 5, 6, 8, 9, 10, 11 or 17; kind / mode (`+0x22` / `+0x24`)
0 / 0, 1 / 1–3 or 2 / 1; `+0x34` = 0; `+0x3e` ≤ 2; `+0x52`, `+0x53` ≤ 27;
`+0x54` ≤ 2. Target damage goes through `generalMagicDamage`, a port of
`SetMagicDamage` (FFOracle `ffd/battle/magic.py`, `status.py`), and the effect
steps reuse the shared flash / shake / stagger path.

Evidence: `tests/fixtures/technique_magic_arm.txt`, 2048 runs of the original
`ChrActionMagic` over records 71, 72, 86, 106, 112, 117, 121, 125, 127, 128,
129, 131, 222, 229, 231 and 385: whole battle images, RNG draw counts and
ordered service calls. Confidence HIGH for those records; the category list is
exactly what they span, so another category keeps the stop "Spell N execution
requires its native family owner". Status and the remaining stops:
`reports/player-abilities-milestone-209.md`.

From 0.1.213 categories 16 and 19 are owned as well (records 213 and 233; 213
is Alabaster Veil's `ACTION magic`). The fixture holds 2304 original runs
(HIGH). Status: `reports/player-abilities-milestone-213.md`.
