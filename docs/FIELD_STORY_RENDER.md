# Live opening field presentation — 0.1.57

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
[Reproduction and exact input hashes](../reports/story-render-0.1.57.md).
