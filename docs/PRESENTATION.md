# Adaptive presentation, UI layout and gameplay zoom

Audit snapshot: 2026-12-22. Branch `feature/adaptive-presentation-zoom`.

This is a PC presentation layer. It never reads back into gameplay: no
simulation owner, camera owner, RNG, journal input, save field or replay
fingerprint is changed by any setting here (HIGH — enforced by the
`presentation_matrix_*` tests, which compare `storyStateFingerprint`, frame,
journal and stop state before and after painting every configuration).

## Four coordinate systems

| System | Owner | Notes |
| --- | --- | --- |
| Simulation | original owners (`FieldStoryRuntime`, `BattleState`, camera, scripts) | Unchanged. Historical Segoe UI text measurements stay in the replay layout callback. |
| Scene | `renderBattleStory` (native 640×384), `renderFieldView(area)` (original screen pixels; 0..640×0..384 is the original frame, outside it is genuine expanded map) | Battle and field have different policies. |
| Physical | client device pixels (Per-Monitor V2 manifest) | `PresentationLayout`: region → viewport → transforms. |
| UI | logical UI canvas, own scale | 640×384 design blocks anchored inside it. Never uses the scene zoom. |

`src/presentation.h` is platform independent (geometry, settings file, hotkey
steps). `src/presentation_layers.h` is the GDI+ compositor. The previous
`preview_scale.h` / `preview_display.h` integer-fit functions remain and drive
**Original** presentation and the Walk/battle previews.

## Pipeline (Adaptive)

1. **Region**: the client area, or the `(0,48,960,576)` game area of the
   960×736 desktop layout while F9 debug panels are visible.
2. **Viewport**: the largest centred rectangle of the selected aspect inside
   the region (Auto = the whole region). Never stretched; the rest is black.
3. **Scene**: rendered at logical resolution, then composited once with the
   battle or field transform (nearest neighbour, integer origin), clipped to
   the viewport. Actor-attached sprites (ailment icons, Doom numbers, effects,
   particles) are inside the battle raster and therefore follow their actors.
4. **UI**: each interface group is drawn at 1× in its original 640×384
   design coordinates into a transparent logical UI layer and enlarged by the
   UI scale. Groups are anchored to canvas edges (below).
5. **Screen-wide effects** flush the pending UI layer, fill the complete
   viewport, and later UI groups continue on a fresh layer, so the original
   order is kept exactly:

| Effect | Original order | Layer |
| --- | --- | --- |
| Battle background magic tint (`ScreenEffectDraw` +0x50) | after background, before actors | scene (battlefield only) |
| Battle state-0 white (`BattleSceneDraw` state 0) | whole frame | fills the viewport before UI |
| Retained battle ending colour | whole frame | fills the viewport |
| Battle B layer (`ScreenEffectDraw` +0xa8) | after HUD, menus, results, top message; before item results | fullscreen between UI groups |
| Item-result fade | after item results | fullscreen |
| Battle startup white (`battleFadeWhiteAlpha`) | covers the complete BattleDraw incl. HUD | fullscreen, last |
| Field `DrawFade` type 0 and flash | after story sentences and map name, before dialogue | fullscreen between UI groups |
| Field screen filter (kind 1 bands, kind 2 vignette) | inside the field raster | scene; over Expanded View the edge/rim colour continues outside the original frame |

Effect colours, alpha, timing and their owners are unchanged; only the
covered area differs. Debug chrome (status lines, F9 panels, audio overlay) is
outside the effect region. Effects drawn inside the field effect player
(`field_effect_player`) still use their original screen geometry (see
limitations).

## Battle: integer-cover scaling

The battle source is always the native 640×384 composition. No actor, enemy,
background, effect, damage number or camera/shake value is moved for the
aspect ratio. The whole scene is scaled uniformly and cropped only at
presentation.

| Mode | Scale | Result |
| --- | --- | --- |
| Auto Cover (default) | smallest integer `s` with `640s ≥ w` and `384s ≥ h` | fills the viewport, crops symmetrically |
| Auto Fit | largest integer with the complete battlefield visible | letterbox/pillarbox |
| Manual | 1×..12× | centred; crops when larger, black margins when smaller |
| Fractional | 1.00×..8.00× in 0.25 steps, explicit opt-in | nearest neighbour, aspect kept, **not** pixel-perfect |

Auto Cover examples (`presentation_geometry_contracts`):

| Viewport | Scale | Scaled field | Crop per side |
| --- | --- | --- | --- |
| 640×384 | 1× | 640×384 | none |
| 1280×720 | 2× | 1280×768 | 24 px top/bottom |
| 1920×1080 | 3× | 1920×1152 | 36 px top/bottom |
| 2560×1440 | 4× | 2560×1536 | 48 px top/bottom |
| 3840×2160 | 6× | 3840×2304 | 72 px top/bottom |
| 1280×960 | 3× | 1920×1152 | 320 px left/right, 96 px top/bottom |

Cropping is deliberate. The debug status reports how many combatants are
partly outside the viewport (`n cropped: \ Auto Fit`); `\` switches to Auto
Fit immediately and back to Auto Cover. The optional **Keep combatants
visible** setting pans the oversize scene inside its own crop range so that
the union of the visible combatant boxes stays on screen when it fits. It
never exposes anything outside the battlefield and never changes an actor
(boxes are read from `battleModels[*].box` and the same anchor as the
ailment overlay; MEDIUM — a presentation approximation of the sprite bounds).

## Field and world map

Field rendering keeps `renderFieldView(area)` — genuine map tiles, layers,
actors, effects and wrapped/far layers for the requested logical rectangle.
The original frame stays centred in the viewport; F8 Expanded View fills the
complete viewport with real scenery around it:

| Viewport | Field zoom | Logical area (expanded) |
| --- | --- | --- |
| 1920×1080 (16:9) | Auto 2× | x −160..800, y −78..462 (960×540) |
| 1280×960 (4:3) | Auto 2× | x 0..640, y −48..432 (640×480) |
| 1920×1080 | Manual 4× | 480×270 |
| 1920×1080 | Manual 1× | 1920×1080 |

Zooming in shrinks the logical area; zooming out reveals more real scenery
where the map has it. Finite map edges are not invented; wrapping layers
repeat only where the map wraps (existing renderer behaviour). Partial edge
pixels are rendered (no black sub-pixel strips as in the previous expanded
view). Without F8 the original 640×384 frame is shown at the field zoom.
Battle-opening and released-scene frames remain fixed 640×384 images.

World map: the original zoom controller still produces its PC integer
inverse zoom inside `renderFieldView` around the original centre (320,192);
the field zoom is a separate presentation multiplier applied once at
composition. Neither rewrites the controller values (no double application
of the game's zoom).

Field zoom, battle zoom and UI scale are independent settings.

### Experimental field perspective

Enable **Experimental field perspective** in **Options → Display**. It is
off by default and also available for snapshots as `--field-perspective 1`.
Both asset launchers use the Android camera for compatible field views,
with the current look actor's height, scripted oblique angle and map zoom.
Terrain uses camera-depth fog, character sprites face the camera, and UI
and far backdrops keep their screen coordinates. The view applies to local
maps as well as the world map.

Active field effect controllers, shops, retained battle frames and maps
whose background animation has no owner use the flat renderer. Perspective
geometry is checked against two 640×384 `view3d` specimens from FFOracle
`field_view_vectors.json`. Desktop chip sampling and fog blending are
experimental rasterization. The raster tests exercise the world map and
local maps, verify cropping and repeatability, and check live actor and
simulation state after drawing.

## UI layout and scale

**Classic battle layout** uses the battlefield's integer grid for the
enemy list, commands, party status, messages, and pointer coordinates.
It can keep 2× in a 1280×720 viewport by trimming 24 logical rows in
total. The presenter centres the view when possible and checks drawn
combatant rectangles before accepting the trim. Battle results use a
full-frame fit. The menu look (**Options → Graphics**) arranges the
windows; the old **Battle layout** choice under Display is gone, and a saved
`classic_battle_layout 0` is ignored by the player game.

Two UI spaces share the settings:

* **Overlay** families (battle HUD, battle command/target lists, dialogue,
  speaker names, Yes/No, map-name banner, top messages, story sentences).
* **Party menu pages** are laid out for the screen itself in whole UI
  pixels (`src/party_pages.h`, `partyPageScale`): about 640×360 of them on a
  landscape screen, about 360 across on a portrait phone, never fewer than
  320×240. UI scale applies; positions are not stretched.
* **The game's own screens** (`src/scene_pages.h`): the name screen, the
  World Map, Help and battle results are laid out like the party menu's
  pages. Results get the room above the battle windows (`resultFrame`).
  `NameScreen` holds only the cursor's moves; the page says where cells are.
  Place names on the World Map come from `fieldEventDestinations`, because
  every retail place names the empty message 0 (HIGH, checked on seven saves). Help keeps its
  own reading position, which is not part of the game's state.
* **Field and battle dialogue** uses the bottom centre of the visible game
  picture, including in portrait and on dual screens. `dialogue_layout.h`
  measures a complete page before typing starts. It keeps authored line
  breaks, wraps at words or UTF-8 character boundaries and sizes the panel
  to the widest line plus 12 UI pixels on each side. The lines align left.
  A speaker gets a separate label above the left edge. In narrow landscape
  views the touch controls move above the text if it cannot fit between them.
  Use `--shot-page dialogue` and `--shot-page battle-message` to inspect long
  pages. Battle status rows still use the line pitch in `battle_strip.h`.
* **Long texts** (`src/text_fit.h`, `Canvas::place`): a text wider than its
  place ends in an ellipsis; in the row under the cursor, and outside lists,
  it scrolls instead. Widths leave out the last column of a letter, which is
  spacing. `tests/page_checks.h` fails on any other cut text.
* **Menu motion** (`src/menu_motion.h`): `PageFade` darkens the picture kept
  before the press (`keepPicture`, a render target) and brings the next page
  up from black; `WindowMotion` opens and closes a window by its id. It is
  presentation only, runs on `menuClock()` and is off in self-tests and
  layout pictures. While something moves, two pictures are drawn per game
  step on devices that are not paced.
* **Button pictures** (`src/button_pictures.h`) are characters of Unicode's
  private range (U+E000 to U+E1FF) in a prompt, so prompts are measured and
  wrapped as text; `Canvas` draws the picture, one picture pixel to one font
  pixel. A key or button without a picture keeps its name.
* **Lists under a finger**: `ListRoll` holds the position, the page lays its
  rows out at that offset (`ListSlide`, `FieldMenuPresentation::clips`), and
  the frontend walks the menu's own cursor along with ordinary direction
  input, so replays and saves see nothing new.
* **Film of the motion**: `--device-shots DIR --shot-keys … --shot-film KEYS
  --shot-size WxH` presses KEYS (also `wait` and `drag`) and keeps every
  picture at 60 a second; `--shot-pad` and `--shot-touch` choose the prompts
  and the finger-sized rows.
* **Panel** families (shops, Help, game files,
  and contextual panels) start from a 640×384 design space and clamp to a
  scale that holds it. Adaptive panels can scale below 1× if a narrow
  viewport would otherwise clip the controls.

UI scale is a percentage (50–200 %, step 25) of the automatic size (the
largest integer that fits 640×384). By default it snaps to a whole number of
physical pixels per UI pixel, matching the pixel-art rule: at 1920×1080,
100 % = 2×, 150 % = 3× for overlays (panels stay 2×), 50 % = 1×. "Fractional
UI" is an explicit opt-in for non-integer enlargement.

Adaptive anchoring (`UiSpace::offset`) places each original design group:

| Group | Anchor |
| --- | --- |
| Party HP/MP/status/ATB window | bottom-right |
| Enemy names window | bottom-left |
| Command heading, command/target lists | by list position (right lists top-right, left lists top-left, bottom lists bottom) |
| Magic/item/equipment title bars, hand slots | top-left |
| Description windows (original 0..640) | bottom, full-width band |
| Top message (original 0..640) | top, full-width band, text centred |
| Victory and item results | centre (panel) |
| Map-name banner | top, full-width band |
| Story sentences | centre (composed against the original frame) |
| Field and battle dialogue | bottom centre of the picture |
| Money, Yes/No | scripted anchor |
| Shops, Help, game files | the panels, rows and labels use the available canvas |
| Name entry and chapter prompt | centre (panel) |

Safe margins (0–64 UI px) inset every anchored group. **Original** UI layout
keeps the fixed centred 640×384 block, still with its own UI scale.
Adaptive menus expand their layout geometry and keep text and sprites
proportional at the chosen scale. The main menu, options, controls, and
debug pages also use the adaptive aspect viewport. Explicit aspect ratios can
leave bars outside that viewport when the window has a different shape.
Dialogue measurements and menu paging remain stable across resizes.

## Original compatibility

`Presentation: Original` (Shift+F7) is the previous pipeline: one logical
image for scene and UI, one integer fit transform, battles fixed, F8 expanded
field with UI in the centred 640×384 area. The only change is the fix that
screen-wide fades and flashes now cover the complete expanded image instead
of only its centre. With F8 off it is pixel-identical to 0.1.218
(`presentation_render_contracts` original cases and the baseline capture
comparison in `reports/adaptive-presentation-milestone.md`).

## Controls

These keys belong to the Windows developer tool. The player game dropped
F7 and F8 in 0.3.5; **Options → Display** holds the same settings.

| Key | Action |
| --- | --- |
| F7 | Aspect: Auto → 16:9 → 4:3 → 5:3 |
| Shift+F7 | Presentation: Adaptive ↔ Original |
| F8 | Expanded field view (fields only; battles keep their own zoom) |
| F9 | Debug panels |
| F11 | Borderless full screen |
| `]` / `[` | Zoom in / out of the active scene (battle zoom in battle, field zoom in the field). Leaving Auto continues from the scale on screen. |
| `\` | Battle: Auto Fit ↔ Auto Cover. Field: Auto zoom |
| Shift+`]` / Shift+`[` | UI scale ±25 % |

Zoom keys are ignored during name entry and in the audio overlay; none of
these keys reach gameplay input or the journal. Changing settings never
advances a frame.

**Options → Display...** (title, pause and in-game Options) starts with
**Screen fit** and **Zoom** (0.3.2), then lists the advanced settings:
presentation, aspect, window size (Current / 640×384 … 3840×2160),
full screen, battle zoom mode and level, keep combatants visible, field zoom
mode and level, expanded field view, UI layout, UI scale, fractional UI and
safe margin. Left/Right change, Enter steps forward, Esc returns. Changes
apply immediately.

### Screen fit (0.3.2)

Screen fit chooses the presentation settings for the current window, so one
choice works at any resolution (`presentation.h` `screenFitSettings`,
`integerCropScale`, `followFieldFocus`; HIGH, covered by
`app_display_menu_contracts`):

| Fit | Field | Battle |
| --- | --- | --- |
| Expanded | Auto zoom, or the chosen Zoom; more map to every edge | Auto Cover, or the chosen Zoom |
| Pixel-perfect | Largest whole zoom that shows the full frame, or the chosen Zoom; not expanded | Same zoom, centred, black edges |
| Pixel-perfect crop | Largest whole zoom that hides at most 10% of each axis, or the chosen Zoom; expanded, and the crop moves inside its range to keep the hero (look actor) in view | Same zoom, centred, black edges |
| Custom | The advanced rows, as before 0.3.2 | The advanced rows |

Automatic is Expanded on Vita, Android, the R36S and Switch handheld, and
Pixel-perfect crop on PS4, PCs and Switch docked. The New 3DS resolves
Automatic to Custom, so its 1× view is unchanged. Each fit forces the aspect
to Auto. Crop zooms by screen (`integerCropScale`): 1280×720 and 1280×800
2×, 1920×1080 3×, 2560×1440 4×, 3840×2160 6×; 960×544, 1024×768 and 640×480
stay at 1× because 2× would hide more than 10%.

Changing an advanced row, F7 or F8 sets the fit to Custom. A 0.3.1 file
without a `fit` line loads as Automatic when its presentation rows equal the
defaults, otherwise as Custom, so nobody's tuned settings change.

## Configuration file

`preview-display.cfg` beside the executables, version 2 (one `key value`
per line; unknown keys ignored, invalid values rejected and replaced by
defaults, ranges sanitized):

```
FFSERAPH_DISPLAY 2
expanded 0
debug 1
fullscreen 0
mode adaptive          # adaptive | original
aspect auto            # auto | 16:9 | 4:3 | 5:3 | W:H (custom, 1..64, ratio ≤ 4)
window 0 0             # windowed client size; 0 0 keeps the current size
battle_zoom cover      # cover | fit | manual | fractional
battle_scale 3         # manual 1..12
battle_fraction 2.50   # fractional 1.00..8.00, step 0.25
battle_safe 0          # keep combatants visible
field_zoom auto        # auto | manual | fractional
field_scale 2
field_fraction 2.00
ui_layout adaptive     # adaptive | original
ui_scale 100           # 50..200 percent of the automatic size, step 25
ui_fractional 0
safe_margin 0          # UI pixels, 0..64
fit auto               # auto | expanded | pixel | crop | custom (0.3.2)
fit_zoom 0             # 0 Auto, else the whole-number zoom
```

Version 1 files (`FFSERAPH_DISPLAY 1` + `expanded debug fullscreen`) are
read and migrated with presentation defaults; the next change writes
version 2. The file is not part of saves, Replay States, journals or
fingerprints.

Developer snapshots ignore the saved file. Reproducible captures use the
existing `--expanded-view`, `--debug-panels`, `--snapshot-width/height`
plus `--presentation`, `--aspect`, `--battle-zoom`, `--battle-scale`,
`--battle-fraction`, `--battle-safe`, `--field-zoom`, `--field-scale`,
`--field-fraction`, `--ui-layout`, `--ui-scale`, `--ui-fractional`,
`--safe-margin` (same values as the file). `--presentation-matrix DIR`
paints the snapshot state in 16 configurations and verifies it (CTest
`presentation_matrix_field`, `presentation_matrix_battle`).

## Input

Every transform has an inverse: `SceneTransform::toScene`,
`UiSpace::toCanvas` / `toDesign(anchor)`. With debug panels visible the
status line shows the pointer's scene and UI coordinates. Title, pause,
options, Display and save/load pages keep their own 960×736 desktop layout
and mouse mapping (unchanged). In-game controls are keyboard driven; UI hit
testing never uses the battle zoom (`presentation_geometry_contracts`).
DPI: all geometry is in device pixels (Per-Monitor V2); the window size
setting is applied with `AdjustWindowRectExForDpi`.

## Performance

The battle raster is still produced once at 640×384 and scaled in the final
composition; the field raster covers only the visible logical area; UI layer
bitmaps are allocated once per canvas size and reused. Measurements:
`reports/adaptive-presentation-milestone.md`.

Use `--benchmark-frames 120 --benchmark-advance 1` with a gameplay snapshot
to advance one neutral gameplay tick per paint. The report separates tick,
paint, and combined frame timings and prints the endpoint fingerprint.
For 1280×720 handheld use, Manual 2× field zoom preserves integer pixels and
crops 24 physical pixels on the top and bottom. A safe margin of 8 UI pixels
keeps the minimap inset in the tested world-map scene.

Android startup keeps the decoded Mobile overlay out of memory until the
first artwork switch. The overlay is prepared on a worker and the renderer
publishes it as a complete set. See the
[0.1.266 measurements](../reports/presentation-performance-266.md).

## Limitations

* Effects drawn by the field effect player and battle effect owners with
  explicit full-screen geometry keep their original 640×384 rectangle inside
  the raster (they are scene-local by construction). Battle Auto Cover always
  covers the viewport with the battlefield, so this is only visible in Fit,
  Manual-undersize and Expanded field views (LOW risk; none found in the
  first-hours route).
* Title, Load/Save, Options/Display and the pause page are the desktop
  960×736 layout (fit-scaled vector UI), not the pixel-art UI scale.
* Fractional scene or UI scaling cannot be pixel perfect; it is opt-in.
* Integer UI scaling means only whole-number steps are reachable without
  Fractional UI (e.g. 1×/2×/3× at 1080p).
* Walk/NPC Preview and the standalone battle preview keep the Original
  pipeline (F8/F9/F11 as before) and read version 2 preferences.
* Projected field effects and Android raster-level parity remain open.
