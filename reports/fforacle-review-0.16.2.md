# Opus / FFOracle developments reviewed at FFSeraph0.1.67

2026-10-06. Committed FFOracle HEAD **b962eb16829c730d346c5604513eac674957430d**,
clean when observed. Canonical ffd/__init__.py confirms **0.16.2**.
Five committed files were copied into a separate ignored review snapshot; their
exact hashes are in [review manifest](fforacle-review-0.16.2-manifest.json).
No working-tree models/vectors were consumed or changed. FFSeraph's battle
milestone remains pinned to **0.13.0/35d1207**. No FFOracle/FFSmith changes.

## What changed upstream

0.16.2 is a documentation version correction for FFSmith's0.5.0 party-sprite
release.0.16.1 added FFSmith's FBCH party-sheet bake and fixed Animation-tab
field seed axes.0.16.0 released Mobile battle-effect/weapon/UI/party-sprite ports
from the0.15 series. These convert drawing data into Android-format containers
and PNGs while retaining Android gameplay/timing rules. They are not new native
FFSeraph battle gameplay implementation. The docs report447 unittest cases;
we did not run upstream tests or claim that count as a verified local result.
The new engine notes explicitly label their Android findings **DEC/DATA**, not
ARM-verified or vector-covered. Existing contracts remain authoritative.

## Concrete native follow-ups

| Work | Current FFSeraph state | What can be implemented |
|---|---|---|
| Live character appearance | Exact current call boundary, same real actors/models/background. Existing frozen battle-core contract already specifies it. | Continue AppearBtlCharacter, original waits/visibility/positions/palettes, then enemy rows/SetStartATB/BGM in dependency order. Recommended for playable-prototype progress. |
| Effect variant record correction | `src/field_effect.cpp` still parses section23 as n×4 bytes; variants remain explicitly unsupported in effect drawing. | Correct the parser/bounds to n×36 bytes (nine words per record), then independently implement environment colors when needed. This is a latent bug confirmed against the current tree; it is not encountered by today's variant-free opening. |
| Original battle UI | Native scene menu owners exist, but no battle status panel is drawn. | Decode sysanm/sysimg atlas records, original cursor/icons/window pieces and source gradient; attach actual member/status data. New notes give concrete source/data guidance. Keep command input and gameplay waits separate. |
| Weapon and actor-bound effect graphics | Battle bindings for actor/weapon/special images remain explicit unsupported paths. | Bind base/target actors, monster models, bank2 weapon animation/images and bank6 status sheet according to EffectPlay. Necessary before full battle effects, and usefully scoped after live appearance/timing. |
| Original saves | Separate save/continue support is pending. | Consume contract_ffseraph_saves with its ARM record/suspend/slot-info vectors in a separate frozen intake. Preserve original quirks and rebuild event stacks on load. Useful for a later prototype, outside this battle-start milestone. |

Party sprite selection is substantially already implemented: Toad over Mini,
member/job/own sheets, KO job fallback, palette-zero fallback where original,
actual bank0 record selection and party-style enemy model532→fldchr20. The new
notes agree with that native path. Variant v≥2 remains an explicit uninitialized
job-column boundary; do not copy FFSmith's chosen fallback or approximate pose
timing. Android's shared/shifted pose quirks and original part orientations must
stay intact. FBCH is an FFSmith asset format, not a required FFSeraph dependency.

## Portable drawing data

FFOracle's FFSeraph output is a merged proper_obb-style asset folder. Existing
FFSeraph loaders already prefer .dat over.png and read ICP/INP metadata. A
ported monster/background/party sheet can therefore be tested through an alternate
asset directory without changing original gameplay. Effects/UI still need their
native consumers. No port set was built, no retail asset was replaced and no
modified art was mixed into this milestone's fixture hashes. A future test should
pin the complete chosen output folder separately. The docs say Android in-game
verification remains pending; it is not inferred from desktop previews.

## Recommendation

Continue the real character-appearance corridor first. The36-byte effect-variant
parser correction is the best small independent correctness task from the new
notes; original battle UI is the next presentation option. None requires a broad
new reverse-engineering request to Opus. User choice remains required before
starting another milestone.
