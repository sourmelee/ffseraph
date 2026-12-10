# Native field effect resources (0.1.23)

## Field-scene endpoint cleanup

HIGH: `FieldClass::SetEffect` creates two otherwise empty endpoint objects;
effect layers may borrow one, causing `RemoveEffect` to retain it until manager
teardown. `ReleaseEffectWork` finalizes occupied objects after effects, including
their embedded animation controllers, then reinitializes the pool
(`libjniproxy.so_new.c:130216, 129742, 63410, 49719, 85555`).
The portable field endpoints have no independently loaded object animation;
cleanup resets their represented state and rejects unrecognized object owners.
This is source-derived, not a whole-manager ARM execution test.

A copied Map 1327 entry-save continuation passes this cleanup at frame 755147
and enters formation 115 at 755148. It next stops on a scripted party attack
at frame 755510. This is a new continuation, not a replay of the original stop.

Historical resource-preparation checkpoint. As of0.1.29, opening effect7/72 has
native evaluation, ownership and playback. See [EFFECT_PLAYBACK.md](EFFECT_PLAYBACK.md)
for the current scope, evidence and new frame697 boundary. The pending statements
below describe0.1.23 only.

The opening's next command now has a typed native request and native resource
preparation. Its playback remains pending. Preparation does not acknowledge the
command, create live effect actors, emit completion or move the event PC.

With explicit test confirmation at frame 533, the narration preview still stops
at frame 659, event 3 / block 3 / payload 922. It now decodes the selected effect,
its animation and its original texture, and reports the playback boundary.
The window still draws narration and an inspection backdrop, not the logo or map.

## Inspect the recovered assets

From FFSeraph, after `./build.ps1 -Retail`:

```powershell
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-effect 7 72 1
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-effect 7 72 1 ../Android/raw_obb
```

Arguments are bank, entry, language (0..5), followed by an optional image root.
Data archives always come from the first directory. No asset copying is needed.
This is asset inspection, not a standalone effect player or a field-state seed.

## Actual opening dependency chain

| Resource | Recovered value |
| --- | --- |
| Event packet | `2507480103000201400096020000000005` |
| Effect | bank 7, entry 72; not in the localization replacement table |
| Observe ID / draw order / variant argument | 1 / 3 / 0 |
| Source / target coordinate modes | 2 / 2 |
| Source / target coordinates | (320,150) / (0,0), before engine conversion |
| Normalized flags | `0x3005` |
| Effect record | `btlefc_sp.dat`, absolute byte 2206528 |
| Duration field | 2; this is not an inferred display lifetime |
| Layers | one category-1 event layer, three category-0 type-3 animation layers |
| Tracks | event layer has 4; each drawable layer has 8 |
| Shared animation | `btlanm_sp.dat`, bank 7, entry 3, four sequences / four sprite frames |
| Texture binding | resource group 3, image 38, variant 0 |
| Texture file | `efcimg3_38_0.dat`, or its Toolkit-decoded `.png` |
| Texture dimensions | 512 x 362; title logo artwork, visually inspected |

The prepared model preserves each layer and binding while decoding the shared
animation/texture once. This is a native preparation cache, not the original
texture-manager reference count or thirteen-slot effect/actor registry.
Raw ICP decoding produces exactly the same RGBA pixels as the Toolkit PNG.

The existing animation reader previously retained only two bytes per image
binding. Original bindings are signed (group, entry) pairs with a four-byte
stride. The reader now preserves both components. Existing externally bound
battle-preview checks remain valid; its presentation has not changed.

## Implemented contracts

- Exact 17-byte opcode-0x25 decoding, signed coordinates, 32-bit mode shifts,
  original flag replacement when neither attachment bit is set, and observe-ID
  clearing for auto-release. Actor lookup and position conversion remain pending.
- Thirteen six-language replacement rows for bank 7. This reads the raw language
  column. Korean remains column 5 here; the bank-5/index-4 event reference's
  Korean-to-English normalization is a separate behavior.
- Two-level effect archive lookup; 24 bounded sections; layer, track, key,
  loop and variant records. Other property payload sections remain raw bytes.
- Original sequential loop remapping, inclusive loop limit and exact-match
  binary key search, including duplicate timestamp behavior. Property interpolation
  and per-frame object updates are not yet implemented.
- Image and independent animation dependencies. Nested effects, actor/weapon
  binding, and the special bank-6/entry-0 image lifecycle stop explicitly.
- Original two-actor effect state selector, tested in isolation. A matching
  controller reports state 2 while elapsed < duration and state 1 at/after it;
  absent controllers report 3. State 1 takes precedence over 2, then 3. ARM
  confirms this unusual comparison. Do not replace it with an assumed timer.

Archive safety checks reject truncated or out-of-range records before dereference.
These checks are defensive native behavior, not a claim that Android validated
malformed assets. Missing image files do not silently choose a different asset.

## Primary source evidence

All line references use `../Decomp/Functions/libjniproxy_c.c`. ARM addresses below
are ELF virtual addresses; Ghidra labels are these addresses plus `0x100000`.

| Routine | C line / ELF VA | Evidence |
| --- | --- | --- |
| FieldClass::MoveScript, case 0x25 | 126265 / 0x3d3660 onward | packet fields, modes, wait request |
| FieldClass::AddEffect (12 parameters) | 116524 / 0x3c7fe4 | flags, actor slots, coordinates, observe ID |
| FieldClass::SetEffect | 116833 / 0x3c867c | localization, base/target objects, EffectPlay binding |
| Language replacement table | ELF 0x319024 | 13 rows x 6 signed words |
| BattleClass::EffectPlay (object overload) | 77002 | bank/entry lookup, layer resource types |
| BattleClass::ReadPackBufferImage | 77942 | `efcimg{group}_{entry}_{variant}.dat`, reference key |
| MtxEfcCtrl::SetEffectData | 40260 | 24 offsets, layer count/duration, variant count |
| MtxEfcData::CalcLoopFrame / CalcKeyIndex | 38701 / 38740 | loop and key selection |
| MtxEfcData::SetViewParam | 39148 | property channels; next implementation target |
| FieldClass::GetEffectState | 116340 / 0x3c7c28 | actor-linked manager search and state ordering |
| FieldClass::MoveEffect | 116113 / 0x3c7740 | frame-tail order, trigger production, removal |
| FieldClass::RemoveEffect | 116409 / 0x3c7d74 | actor/object/controller disposal |

`tools/audit_field_binary.py` checks the original binary hash, localization rows,
mode-shift instructions, raw language indexing and state comparison. See
`reports/field-binary-audit.json`. This is a static binary audit plus native tests,
not an execution comparison against the whole Android effect system.

## Next implementation

Port the type-3 key-property evaluator and its anchor/transform/animation updates,
then the original effect/actor/object allocation and texture references. Connect
MoveEffect's tail order, wait 15 / effect completion trigger, and removal before
advancing the retained field request. Draw through the resulting original layer
state and palette/fade state. Do not turn the preparation result into a finished
service or display the atlas as a substitute for the layered effect.

This same effect system is also used by battle presentation. Field map rendering,
camera, collision and movement follow the opening presentation work.

## Chapter title cards (0.1.212)

Every bank-7 entry of `SetEffect`'s localisation table (DAT_00419024, 13 rows
× 6 languages) is a title card with the shape of the opening's 7/8: an event
layer and one efcimg bank-3 image layer. They are admitted with source and
target mode 2, variant 0, like 7/8 (`fieldTitleCardEffect`). First retail use
reached: Map 1603, "Chapter 1 — Reckoning" (7/13 in English). Save states
that stopped at "Opening effect binding unavailable for 7/N variant 0" for a
title card keep that stop on replay.

## Screen effects combining animation and rectangles (0.1.267)

Variant-zero field packets with two absolute screen endpoints can use an
unbound transform parent, independently bound animation layers and plain
rectangles in one controller. They follow the original evaluated layer order
and use the shared affine sprite renderer. The animation controller uses
the eight matrices of `MtxGraphics3D::Flip` before drawing its sprite parts.
The existing effect manager continues to own endpoints, animation
controllers and texture references.

When the field ends while a screen effect is held, the original pool-wide
release finalizes its controllers and endpoint objects before clearing the
field records. Map 1000 exercises this path when it enters battle.

Map 209 effect 6/53 is the retail specimen. Its original ARM comparison,
cleanup checks and campaign checkpoints are documented in the
[0.1.267 milestone](../reports/map209-screen-animation-267.md).

## Coordinate-bound animations (0.1.286)

Animation-only controllers can combine tile and absolute screen endpoints,
or use two tile endpoints. Actor-attached effects and screen-only
animation/rectangle effects retain their existing paths. Coordinate
animations use the original endpoint conversion and the shared affine draw
path. Field teardown finalizes their objects and animation controllers.
[Map 808 packets and ARM comparison](../reports/map808-effect-286.md)

## Nested coordinate-bound animations (0.1.317)

Variant-zero coordinate effects can host nested animated controllers. The
parent owns the child clocks, transforms, and lifetime. Field effect bank-5
animation layers use the second halfword in each animation image reference
to select the monster or character atlas at palette zero. Negative image
references leave the cell empty. The field loader uses the same texture
manager owner as battle for these references.

[Map 1211 ARM and replay evidence](../reports/nested-field-effects-317.md)
