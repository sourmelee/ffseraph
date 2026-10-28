# Offensive F-Abilities — 0.1.141

Nine previously bounded F-Abilities now use the existing original HP, timed
status and effect owners. There is no new scalar math or presentation owner.
Retail command 5 is named F-Ability, verified directly from the original
message table. The earlier Blue naming survives only in internal identifiers
and evidence filenames; the UI retains the original retail name.
Only category 16 HP damage with supported formulas 1/2, optional timed Stop,
owned flags and effects enters this family. Drain, MP damage, other mixed
statuses, scripts, specials and extra/shake dependencies stay explicit.

| ID | Retail name | MP | EFD entry | Result |
| --- | --- | ---: | ---: | --- |
| 155 | Magic Missile | 8 | 131 | HP |
| 156 | Magic Bomb | 10 | 129 | HP |
| 160 | Magic Bomb 2 | 16 | 134 | HP |
| 163 | Aqua Breath | 22 | 137 | HP |
| 170 | Dark | 32 | 147 | HP |
| 174 | Deep Freeze | 38 | 146 | Stop |
| 187 | Tempest | 42 | 164 | HP |
| 189 | Magic Bomb 3 | 48 | 165 | HP |
| 199 | Dark Star | 86 | 169 | HP |

Aqua Breath and Dark Star target the original all-enemy row (-4), in native
model order, with one shared effect. Aqua Breath's explicit tint overrides
the normal screen state. Dark Star's 0x200 priority path sets and clears
foreground work and eligible target priority flags. Other spells use native
per-target effects, target palettes, default black preludes when requested,
reflection, source attribution and existing damage application. Deep Freeze
queues Stop in the same target-damage pass; the original timer owner applies
and advances it. Status immunity and target scaling remain original.

Reviewed scripted examples stay guarded: Piercing Blast 161, Self-Destruct 178,
Grand Delta 183, Meltdown 184, Shock 193 and Gigaflare 203. Their nonzero
scripts require a separate native script milestone. White Wind 173 stays
owned by the previous current-HP formula family. General F-Ability support spells,
command/loadout families, Runic/refunds, field activation and Auto-battle
remain outside this admission.

Before implementation the unchanged 140 library, all 110 headers and frozen
140 helper were preserved. Real F-Ability menu input independently captures all
nine original failures before MP payment. The first driver attempt learned
that Aqua Breath uses the all-enemy row -4, preserving the three completed
captures before continuing. Original complete failed states verify before
successful-prefix reconstruction; altered states reject. No golden rewrite
or live combat-state injection is used.

Independent native evidence executes 4,176 original ARM calls: 576 scalar,
576 HP, 576 complete target-damage, 1,008 cast, 864 use and 576 effect phases.
It compares whole normalized images, RNG and ordered external services,
with zero NULL hits and byte-identical regeneration. It covers both sides,
self targets, resource refusal, reflection, misses, defenses, elements,
Stop queue/immunity, shared effects and tint/priority state. Isolated cases
are distinct from real-input live coverage. Eleven retail asset probes
execute all nine effects, both shared target partitions, sample pixels
and restore resource ownership. No original GPU pixel parity claim.

Actual input-only routes resume each original failure, pay the exact cost
once, deal HP damage and complete results/field return. A separate Shell/Reflect/Deep Freeze route returns damage to a surviving
party member and checks applied Stop, frozen ATB and expiry. Every distinct
complete saved
file is fully replayed; only byte-identical entire files within each
session are deduplicated. Final counts, evidence hashes and limits are in
the accompanying milestone report and immutable fixture manifest.

All four real saves and all previous frozen artifacts remain unchanged.
No newer upstream update or save-format change is adopted. Existing mutable
HP/group preflight tests explicitly retain their old category-16 boundary;
their original frozen expected outputs are preserved.
