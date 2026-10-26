# Holy and third-tier elemental battle spells

Milestone 0.1.125 starts from clean commit
`c4a83c499a7d2bc151f90457a40dff2adddff1b3` (0.1.124).
It continues the battle subsystem batch with Holy 23, Firaga 40, Blizzaga 41
and Thundaga 42. Normal story, the separate Sol/Nacht lab and all four actual
save slots are preserved. Earlier evidence remains frozen.

## The missing owner

The four retail records have zero shared-group/extra effect IDs at offsets
0x48 and 0x4a. Their visual bit 0 requests the original black-background prelude
before their existing per-target effects. The initial planning label "group
visuals" therefore does not mean shared effect routing is implemented here.
Blizzaga also has visual bit 2 for the original mirrored-effect rule.

The new strict family retains the prior White/Black HP, formula, flag, palette
and dependency checks, requires bit 0 and accepts only owned visual bits.
It admits these four player records and enemy variants 272–274. There are now
17 admitted player spell IDs among the lab's 211 learned spells; 194 still stop
at their explicit family guard. The default loadout still exposes 111 actual
menu entries and needs other loadouts for the remaining 100 learned records.

Actual shared-group/extra routing, Quake's shake, Comet's extra effect,
status/timed/aura, drain/MP, high caps, special formulas and scripts/Fusions remain
guarded. Existing Reflect/Runic/chant-refund and item-consumption boundaries are
retained. The earlier Cure/Libra/Poisona, plain HP and physical families keep
their contracts. The old plain-family predicate remains unchanged.

## Native action and presentation

At effect action 12 step 0, bit 0 installs black RGB in battle offsets 0x54/0x58,
alpha 0 -> 128 in 0x5c/0x60, a five-frame duration in 0x64/0x68 and the original
0x50 flags. This happens before any explicit tint override. The existing screen
owner advances the fade, holds half-opacity through the effect, then restores
zero at the native step 100 fade-out and clears the transient bits at step 101.

The existing DrawBtlBg layer draws this color after the background and before
actors/effects. Party UI is drawn later. The live checker observes actual black
RGBA and the maximum alpha 128 rather than treating a transient flag as proof.
The battle image already fingerprints this state; no new production fingerprint
field is required. Target palettes use the previous mode 2 owner and restore
through the existing native status-palette path.

Effects remain per target, including all-target casts:

| Spell | Effect | Duration | Isolated effect controllers |
| --- | --- | --- | --- |
| Holy | bank 4, entry 32 | 110 frames | 7 |
| Firaga | bank 4, entry 27 | 40 frames | 1 |
| Blizzaga | bank 4, entry 19 | 100 frames | 8 |
| Thundaga | bank 4, entry 52 | 30 frames | 1 |

The asset inventory hashes each root/nested record and both effect/animation
archives. All layers use existing animation/nested-effect types and banks.
The separate adapter probe samples each graph's raster and verifies complete
object/animation/controller cleanup. This is explicitly isolated adapter
evidence, not a live gameplay or original ARM numeric parity claim.

## Old checkpoint verification

Before rebuilding the core, the previous locally built 0.1.124 library was
preserved and hashed. Real UI input from the frozen lab prefix selected Holy
against an enemy and reached its original family boundary at frame 7680,
Map 1, generation 14, seed 1397051970, fixed-width 10 layout. MP remained 111.
This controlled baseline capture writes no player slot. Its provenance records
the exact source commit, preserved library hash and capture/helper/header hashes.

The captured failed state is `13246149838186742855`; its independently captured
successful prefix is `5555372871931897626`. Upgrade forces the old guard only
on the final old failed tick, verifies its complete partial state, then rebuilds
the prefix without that failed input. Altered fingerprints reject. Migration is
limited to the four player and three enemy IDs newly owned by this family;
still-unsupported boundaries are preserved.

## Verification routes

Five independent routes use ordinary battle menus and the original seed:

- Resume the old Holy stop and complete its damage, fade, target effect and return.
- Select Firaga, Blizzaga and Thundaga individually against an actual Goblin.
- Select all-target Firaga against both actual Goblins, observing two separate
  primary effects, two target palette owners, HP loss and complete return.

Every route verifies action 2/11/12, one exact MP payment, expected per-target
effects, black alpha reaching 128, palette restoration and cleared fade work at
return. Before, active-fade, active-effect/palette and returned checkpoints are
fully replayed. Holy costs 42 MP and each elemental 32 MP in the level 30 lab.
No live HP/MP/RNG/action/formation injection is used.

The shared test helper keeps the previous plain HP routes unchanged and adds
black-fade/per-target-effect observations. The broader survey now reports 17
player execution entries and 194 explicit boundaries. Its earlier positive and
negative routes retain their behavior.

## Original ARM and pins

The new fixture contains 512 original action invocations: 192 casting,
192 use and 128 effect profiles. Complete normalized battle images, RNG counts
and ordered animation/effect services match. It covers black setup before tint
override, both sides, target order, mirrors, phase timing, cleanup and the exact
legacy guard. There are zero NULL hits and regeneration is byte-identical.
Prescribed RNG, normalized pointer identities and platform callbacks are explicit
seams. Whole GPU/widget parity is not claimed.

Original binary, decompile, harness, exporter and fixture hashes are pinned.
Relevant immutable Oracle sources are unchanged from gameplay 0.13.0; only Mobile
documentation differs. No newer update is adopted, and neither sibling tree is
modified. The final milestone report records Release regression totals, all
earlier artifact/slot hashes, rendered evidence and the GitHub Desktop description.

See `reports/group-magic-0.1.125.md`, `reports/group-magic-validation-125.json`,
`reports/group-magic-fixtures.json` and `reports/commit-0.1.125.txt`.
Next reasonable batches: status/timed spells with complete effect/removal owners,
or the actual shared-group/extra/shake effects needed by Quake and Comet.
