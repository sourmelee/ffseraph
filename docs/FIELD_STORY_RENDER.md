# Live opening field presentation — 0.1.58

Audit snapshot: 2026-11-19.

**HIGH:** Field animation sprites now use the eight `DrawImageEx` orientation
geometries in both flat and perspective billboard rendering; modes 4–7 swap
the destination extent. Other signed orientation values use identity geometry.
The source rectangle retains texture-edge clamping, and the renderer retains
its existing top-left placement, tint, opacity and waterline handling.
Original ARM `DrawImageEx` GL traces were checked against FFOracle
`tools/gl_oracle.py` for modes 0–9, 12, -1 and -4, including top-left anchor 9.
The original `MtxAnmCtrl::Draw` record path calls `MtxAnmData::Draw`, which
passes anchor 9 to `DrawImageEx` for each animation part
(`libjniproxy.so_new.c:37049,36203-36205`). The reported slot 57's exact
runtime animation binding has not been established.
`tests/field_story_render_tests.cpp` checks non-square pixel orientations,
identity fallback, clipping and scaled billboards; these are not a claim of
complete Android GL pixel equivalence.

Current 0.1.61: battle scene entry captures the actual Map300 raster before
releasing shared textures35–511. Stopped drawing uses that read-only capture;
field image payloads are genuinely released while old field records/registry
metadata remain attached until reload. No scene replacement or tick is
introduced. [Battle scene ownership](BATTLE_SCENE.md),
[validation](../reports/battle-scene-0.1.61.md).

Historical0.1.58 corrects two gaps exposed by interactive use. Dimensions uses
GameClass edition0 from the actual FFL ver.txt; only the shared engine's FF5
edition1 uses actor-layer*3+1 priority. Normal FFL actors sort in group1 by
ground Y (with the existing terrain overrides). Map200's grave actor4/slot3/
layer1/tile13,9 must precede the knight actor3/slot2/layer0/tile13,10. The previous
layer-based grouping drew the grave over the nearer knight. The real-frame test
checks order and all1122 opaque knight pixels without changing game ownership.

Caption mode0 now fades every line together, while mode1 scrolls using
`max(viewportHeight, (20+spacing)*lineCount-spacing)`. Entrance uses that full
distance; hold aligns its bottom to the viewport; exit adds movement based on
viewport height. Both preserve original integer division and clipping. Mode2's
per-line reveal is preserved. All sentence timing, waits and trigger production
remain unchanged. These are DrawSentence source contracts at the PC presentation
seam, not new FFOracle gameplay vector passes.

The saved user's3426/Map300 failure came from mode0 caption60, produced by
event5/block15/payload4876/opcode01. Last traced instruction common280/block2/
payload18619 is serviced return57; it is not the caption producer or a pending
unsupported opcode. Painting threw before replacing the displayed3425 footer.
The window now completes a failed paint with its stop diagnostic, avoiding that
stale "running" display. The diagnostic report remains saved beside the executable.

All43 Release CTest targets/retail regressions pass, with147 frozen hash checks.
Three additional grouped cases check sentence modes, real grave/knight composition
and every active caption along the scheduled story (755 slot draws,193 mode0).
The original4276-call map renderer test now also draws active captions. These
observations are separate, not a unique combined gameplay total. Native screenshots
show the corrected cemetery, the naming caption and the unchanged4274 first-battle
boundary. [Current validation](../reports/story-presentation-0.1.58.md),
[additional source/edition pins](../reports/story-presentation-source-manifest.json).

The following0.1.57 implementation scope is historical; its actor-layer grouping
is superseded by the FFL rule above. Its remaining presentation limits still apply.

The opening window now draws the actual `FieldStoryRuntime` map instead of its
fixed blue inspection fill. Drawing reads existing scene owners; it does not load
a new scene, advance an event/animation, consume RNG or manufacture actor data.
This is PC presentation of the real New Game corridor, not a new story harness.

`renderFieldStory` supplies a640x384 RGBA canvas. It reads the loaded map layers,
presented scroll, chip textures108/109, character images44–107, resource images
111–126, animation bindings, shadows, far work, actor words and completed palette
colors. Chip animation uses the existing main-frame counter. The title uses the
existing effect player's read-only drawing seam. The window then draws sentences,
type0 fade/flash and message/name UI in that order.

The ordinary 2D source branch supplies layer/actor ordering, depth bias, terrain
priority/exclusion, actor visibility, original equal-key swapping, position/
elevation/offset/shake and wrapping. Serialized map fill is ARGB, including its
alpha; `0x000000ff` must not become an opaque blue rectangle. Invalid animation
sequences/sprite indices draw nothing under the original guards, rather than
clamping to a fabricated pose. Missing textures draw nothing. Unsupported bound
texture owners, rotations, background controllers or invalid rectangles remain
explicit drawing errors.

Original drawing evidence is pinned in
[source manifest](../reports/story-render-source-manifest.json). Its17 function
ranges cover LoadMapInfo, DrawMainProcess/DrawMapField/DrawMapAll/DrawMapChips,
SortIndexOfChara, both DrawChara paths, MtxAnmData/MtxAnmCtrl drawing, DrawFar/
DrawFarOfFore, DrawFade, IsShakeTargetOfChara, chip lookup/animation and IndexSort.
No fresh FFOracle vectors were imported. Frozen0.13.0 commit35d1207 remains the
gameplay authority; the source audit checks exact ranges separately.

The42-target Release suite includes three grouped presentation cases: integer
fade/flash composition; isolated serialized ARGB/animation guards; and drawing
through the actual scheduled opening. That continuous corridor makes4276
read-only render calls, observing Maps0/101/100/200/1/300 and retaining exactly
4274/Map300/generation9/game4 before BattleSceneInit/InitBtl. Actor words and
animation phases, game counters, RNG draws, battle words, event-loop identity
and trigger queue size remain unchanged across calls. Repeated drawing of the
retained boundary produces identical pixels. These are render-call observations,
not4276 distinct gameplay tests or whole DrawMainProcess verification.

The native Windows screenshots show the white logo field, Map101, dialogue on
Map100/200, Map300 and its retained first-battle stop. They were visually reviewed;
there is no original Android screenshot comparison or pixel-parity claim.
The viewport uses flat 2D nearest sampling and PC alpha/text services. Intermediate
palette interpolation/PaletteExec presentation, oblique projection and terrain
clipping, minimap/HUD, other wipe types and encounter event-layer drawing remain
unimplemented presentation seams. Current completed texture colors are used;
interpolation is not invented. These limits do not acknowledge unsupported VM
instructions or advance the live PC.

At a gameplay stop, the window saves version, frame, map, generation, game mode,
diagnostic and last field source beside the executable in
`opening-preview-last-stop.txt`. Interactive input timing affects the tick count.
The current first battle diagnostic is:

```
Live battle requires native BattleSceneInit/InitBtl ownership: formation 150 from Map 300
```

The next gameplay task remains persistent New Game member initialization and
battle actor derivation from the frozen battle-core contract. Rendering does not
claim battle initialization, a completed battle or field return.
[Historical reproduction and exact input hashes](../reports/story-render-0.1.57.md).
