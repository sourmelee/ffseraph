# Broader development batches

Agreed with the user on2026-10-23 after0.1.109: switch from isolated reported
stops to subsystem batches. First add bounded automatic evidence capture; then
work on battle equipment, Change and spell selection together. Field event
queries/castle entry follow as their own shared-contract family. Existing exact
reference pins, explicit unsupported boundaries, local commits and no-push policy
remain in force.

## Why this covers more ground

A visible choice often crosses a shared list builder, availability rules,
target selection, command commit, action execution, effects and turn cleanup.
Completing only the first missing call exposes the next dependency during play.
We will inventory the reachable chain up front and verify it as a unit.

Before implementation, map each family to original owners and callees, existing
native authority/fixtures, missing branches and actual early-game records. Port
shared rules and handlers together, then test a matrix of valid, unavailable,
cancelled and boundary cases. Finally replay complete user-facing routes. Only
label a flow supported when it finishes through the appropriate return/cleanup.
A broad batch may contain several verified local commits; each should deliver a
coherent slice and keep unrelated unsupported paths explicit.

## Agreed order and acceptance

| Batch | Scope | Exit evidence |
| --- | --- | --- |
| Evidence foundation | Three rolling checkpoints, five stop reports, preceding successful state, attempted input and separate failed-state evidence where supported. | Real failed input reproduces the same stop/partial fingerprint; retention, restart and write failures leave gameplay unchanged. |
| Battle commands: next | Native equipment choices/eligibility and derived-state ownership; Change execution/turn completion; spell/category lists, availability, targeting, commit/cancel and the early spell execution needed by the actual party. | Equipment commit/cancel and Change complete in a real battle; current White Magic selection is exercised through its downstream action/return. Native vectors cover source branches and edge records; unsupported effect families are listed before claiming coverage. |
| Field interactions | Event/actor/root query selectors as a family, including the castle gate request; map entry/talk/trigger regressions. Walking Poison is a separate field-status dependency within this area of work. | Actual gate route advances, with owned actor/root data and scheduler order; neighbouring query selectors and asynchronous/finished/absent states are checked. No default-success query results. |
| Functional field menus | Items, Magic, Equipment, Abilities, Jobs and Formation in chosen functional slices using the shared UI and real persistent owners. | Navigation, availability, commit/cancel, save/reload and battle/field consistency for each enabled screen. |

The battle batch is the user's selected next priority. It does not imply that
all spells, special effects or battle outcomes are already in scope or supported.
We will name the covered flows explicitly after the source/dependency inventory.

## Route and boundary ledger

Keep one record per distinct contract family, with examples linked to it. Record
reported-only, reproduced, implemented and verified as different states. A
screenshot cannot recreate inputs, RNG history or an exact replay by itself.
Automated routes should cover several commands and exits in one pass, including
cancellation and save/reload, so the developer discovers reachable downstream
gaps before the next manual playtest.

Do not use the number of Unsupported strings or passing tests as a percentage of
whole-game completion. Some guards protect invalid ownership; some represent
large missing systems; many data records share one implemented rule.

## Preserved0.1.109 observations

| Evidence | Observed stop | Family/status |
| --- | --- | --- |
| Castle screenshot:6501,Map400,event3/block11/payload8700 | Field event reference requires owned actor/root state:target3,type1,index2. The displayed target is the event-reference parameter; the outer reference family is6. | Field event/actor/root selectors. Reported screenshot; exact input journal unavailable. |
| White Magic screenshot:8186,Map1 | Battle spell/category lists are not integrated. | Shared spell/category selection, guarded by the existing item-only menu path. Reported screenshot; exact input journal unavailable. |
| Separate existing log:7480,Map1,generation13 | Battle item Equip header requires equipment-change ownership. | Battle equipment. Different stop from either screenshot; preserved separately. |

Original PNGs and the separate diagnostic are preserved byte-for-byte with
SHA-256 hashes in [the archive](../reports/user-stops-0.1.109/index.json).
The screenshot observations are not marked reproduced or fixed.
