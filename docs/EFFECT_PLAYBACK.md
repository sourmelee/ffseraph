# Opening image-effect playback — introduced0.1.29, continued0.1.31

Continuation0.1.54: the real [battle handover](FIELD_BATTLE_HANDOVER.md) uses the
existing effect pools for a manually driven effect6/45 controller. Actual32-tick
evaluation and controller/animation cleanup run without synthetic field actors;
texture references remain retained. Encounter drawing/event-layer composition
are separate presentation seams, not part of the logo renderer described below.

Continuation0.1.33: [map-request ownership](FIELD_MAP_CHANGE.md) now allows the
old frame831 tail to free the removed Prologue controller. Four texture references
remain;832 stops before InitInit/scene teardown. Map101 has not been entered.
The0.1.32 and earlier stops below are historical.

Continuation0.1.32: [logical music scheduling](FIELD_BGM.md) now passes the former
opcode0x34 boundary described below. The script removes Prologue actors/objects
at831 and stops inside that pass at common0x104/block35/payload2362/opcode0x41,
requesting map101. The effect controller still awaits frame-tail cleanup; map
transition and full scene teardown remain unimplemented.

`ffseraph_narration` now plays the original title logo after the English opening
narration. With the explicit test confirmation at533, opcode0x25 allocates on659,
the scan emits trigger(0x10,0), and event3's wait15 releases on660. Duration2 does
not remove the logo. At697 event1/block10/payload417/opcode0x67 now starts the
[keyboard wait](FIELD_KEY_WAIT.md). With explicit second confirmation at700,
the original0x26 removes the logo at737. At748 event4/block3/payload1212 creates
effect7/8, the original English Prologue title. Its wait15 releases749 and event1
waits for another key. With third input800, the next retained unsupported request
is **frame800/event1/block16/payload462/opcode0x34**.

This port follows Opus's delivered FFOracle contract atc48ae62:
`../../Python/docs/development/contract_opcode_0x25.md` and
`../../Python/docs/formats/effects.md`. No replacement effect research was done.

## Native implementation

`effect_keyframe` evaluates every drawable layer's original0xb4-byte state, in
track ordinal order. Defaults, retained fields, loops, duplicate-key search,
anchor sources, next-table-entry interpolation, fused float32 arithmetic and
polar offsets are preserved. The sine table is read from the pinned library
when needed, never approximated. The opening has no polar offsets and its live
player needs only the assets. Value lookup stays bounded to the complete effect
record: original interpolation can read the entry following a section boundary.

The native draw stream includes parent transforms, colors, visibility, blend,
images, animation selection/phase, rectangles and circles. It is a graphics call
contract, not an implementation of every primitive's final rasterization. The150
upstream vectors compare every byte of each layer across multiple ticks and all
graphics calls/arguments without a numerical tolerance.

`effect_runtime` owns13 records and13 borrowed actor slots, with original32-object,
256-effect and1024-animation pool defaults. Allocation/free-list order, nested
controller ownership, object-bound leaks, texture-reference multiplicity and
retention, observation lookup, float clocks, state precedence and removal match
the200 original lifecycle fixtures. Tests compare every frame's script PC/wait,
records, actors, controllers, object positions, triggers, pool lists and texture
references. Synthetic fixtures can supply smaller pools without changing the
production capacities. Original NULL-controller/object failures become explicit
`Unsupported` exceptions; no successful fallback or script acknowledgement is
invented. Actor-pair exhaustion returns no allocation and causes no wait.

`FieldMachine` owns wait15 and accepts only trigger0x10 with the matching record
index. `FieldEventLoop` consumes tail-generated triggers on the next pass, then
the scene tail places objects, evaluates layers, advances clocks and scans records.
The shared32-trigger limit can drop completion; the port preserves that behavior.
Opcode0x26 frees actors/eligible objects immediately and schedules controller and
animation cleanup on the next manager tick. Texture references remain retained.

## Live player scope

`FieldEffectPlayer` binds effects7/72 and7/8, variant0, source/target screen modes2/2.
The three drawable layers use ANM7/3 IDs3,0,1 with alternating phase0/1 and
three texture references to3/38/0. Decoded image data is shared independently of
those references. The logo's screen anchor is(320,150); the sprite artwork is
selected through the original animation keys and parts, not the entire atlas.

Effect7/8 lazily loads the localized title resource; the tested English binding
is image3/5/0, crop(5,5,310,150), screen reference(320,200), duration40. The existing
evaluator supplies visibility, anchor, position and opacity. The direct-image
renderer uses layer provenance to select the owning controller's texture and
multiplies texture alpha by vertex alpha before blending. Full opacity is reached
at effect frame39. This duration does not remove the title; it stays through the
key wait and current0x34 boundary. Unknown bindings refuse before pool mutation.

The preview draws integer sprite transforms, white vertex color, unit scale and
normal alpha blending, which cover this opening effect. It sorts active effects
by draw order but does not yet merge them into the complete map/actor draw list.
Direct images additionally support white vertex RGB with varying opacity and
integer crop/flip transforms. Other effects, variants, attached sides, unsupported transforms and palette
changes involving loaded effect textures stop explicitly. Object-bound layer
updates require MtxObjCtrl execution and also stop; nested-controller allocation
is tested, but nested drawing is not supported. Effect texture-manager palette
slot binding is still separate work. No battle presentation integration is claimed.

The blue background and Windows font remain inspection choices. Full map, camera,
actor and fade/palette composition is not connected to the narration window.
Rasterization has decompile/preview evidence, not an original GL capture.

## Validation and reproduction

Release and all12 CTest targets pass in0.1.31. The effect suite still has350 upstream
cases plus six local boundary checks; retail field tests now verify the route
through659/660/697/700/737/748/749/800 and script-driven logo teardown. Six title
frames match Opus's unchanged renderer pixel-for-pixel. Both logo phase0/1 images were compared to Opus's
renderer:38 pixels of245760 differ by at most one channel level because FFSeraph
stores bytes after each sprite and FFOracle keeps a float canvas until export.
Running the same reference renderer with byte storage after each draw gives zero
differences. Original game framebuffer rounding remains unverified.

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_narration.exe ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --tick 661 --snapshot build/diagnostics/opening-logo.png
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --tick 750 --snapshot build/diagnostics/opening-key-wait.png
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --tick 1000 --snapshot build/diagnostics/opening-after-logo.png
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --key-tick 800 --tick 1000 --snapshot build/diagnostics/prologue-boundary.png
./build/Release/seraph_effect_tests.exe build/effect-oracle '../Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so' ../Android/proper_obb build/diagnostics
python -B tools/compare_effect_oracle.py
python -B tools/compare_chapter_oracle.py
```

The conformance executable reads the original sine table for85 polar cases. The
optional comparison tool needs NumPy/Pillow and only reads FFOracle; it writes
diagnostic images under FFSeraph/build. `-B` prevents upstream bytecode writes.
See `../reports/effect-0.1.29.md` for counts, hashes and limitations.
Current title continuation: `../reports/chapter-effect-0.1.31.md`.
