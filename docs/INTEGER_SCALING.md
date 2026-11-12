# Integer-only game presentation

> 2026-11-12: this page now describes **Original** presentation (Shift+F7),
> the compatibility pipeline. The default is the Adaptive presentation with
> independent aspect, battle zoom (integer cover), field zoom and UI scale:
> see [PRESENTATION.md](PRESENTATION.md). `preview-display.cfg` is version 2;
> version 1 files migrate. In Original presentation, screen-wide fades and
> flashes now cover the complete Expanded View image.

## Display controls (2026-10-29)

- **F8:** toggle expanded map rendering for debug/testing. Keep the integer scale
  of the fixed view and render additional scenery into the unused space. This
  also works between visible debug panels. Scripts continue without automatically
  returning to fixed framing. Camera/gameplay owners remain unchanged.
- **F9:** show/hide desktop debug panels. With panels hidden, the game uses the
  complete client area and clears unused borders to black.
- **F11:** toggle borderless full screen on the current monitor. Restore the
  previous window placement and frame on exit. This does not change F8/F9.

The three preferences are stored in `preview-display.cfg` beside the executables,
shared by the previews. Defaults are fixed view, debug panels visible, windowed.
Menus, dialogue and HUD stay in the centered native 640×384 area; battles remain
fixed. At sizes that cannot divide into complete scaled pixels, subpixel-width
remainders are black. Finite map edges are not invented or stretched; existing
wrapping layers repeat. The native camera still obeys its original limits.

Opening Preview and Walk/NPC Preview support expanded maps. The standalone
battle preview supports F9/F11, with F8 remembered for map previews.

The desktop world's flat-view adapter now rounds inverse zoom to the nearest
integer, with a minimum of 1×. The original zoom/camera controller values stay
unchanged for gameplay/replay. `fieldZoomPixels` retains its historical sampler
for original-contract tests; `renderFieldView` applies the PC presentation policy.
Perspective, oblique projection and fog remain existing limitations.

Opening Preview's dialogue and in-game menus use embedded PixelMplus12 Regular,
at its native 12-pixel size with single-bit glyphs. Nearest-neighbor integer
enlargement preserves the grid. No font installation is needed. This is a PC
stylistic choice, not the original Android Java font rasterizer. Source and
license: [PixelMplus](https://github.com/itouhiro/PixelMplus),
[bundled attribution](../third_party/pixelmplus/README.md).

Dialogue boxes now provide the 600-pixel interior used by the original wrapping
callback, rather than a 400-pixel interior. Original line breaks and paging are
retained. Historical Segoe UI measurements remain exclusively in replay layout
callbacks so saved journals keep their fingerprints and timing; displayed glyphs
use the new pixel font. Desktop headings/debug information retain their font.

Developer snapshots ignore saved display preferences. Use `--expanded-view 0|1`
and `--debug-panels 0|1` with `--snapshot`, `--snapshot-width` and
`--snapshot-height` for reproducible captures.

Add `--benchmark-frames N` (1..1000) to time repeated paints of that same snapshot
without advancing gameplay or including PNG encoding. The benchmark includes
scene rasterization, UI composition, integer enlargement and buffered blitting.
MSVC Release runtime and preview targets explicitly enable optimization so an
empty local `CMAKE_CXX_FLAGS_RELEASE` cannot disable it. Unmodified tiles use an
integer copy/blend path; active palette changes retain the general renderer.

## Original fixed-view policy

Opening Preview, Walk/NPC Preview and the standalone battle preview fit the
native 640×384 game image at 1×, 2×, 3× or another whole-number multiplier.
The largest fitting multiplier is used, with an integer origin and centered
borders. The fixed 1.5× enlargement is removed. Window resizing cannot introduce
a fractional game-image transform; nearest-neighbor filtering remains explicit.
In-game messages, Help, fades and battle overlays use the same game transform.
Desktop headings, status, controls and audio settings retain their own layout.

The reserved game area follows the desktop layout, but its final transform is
computed in device pixels after resetting that layout's transform. Examples:

| Opening client size | Game scale | Game image bounds |
| --- | --- | --- |
| 960×736 (default) | 1× | x160, y144, 640×384 |
| 1280×1000 | 2× | x0, y73, 1280×768 |
| 2000×1500 | 3× | centered 1920×1152 |

Interactive resizing has a minimum large enough for the 1× raster. A forced
smaller drawing surface clips at 1× rather than fractionally downsampling.
The minimum outer size accounts for the window's current DPI. On a DPI change,
the suggested window rectangle is applied and the game viewport is recalculated.

All three previews embed a Per-Monitor V2 DPI-awareness manifest, also embedded
in the presentation-test executable. Windows therefore leaves bitmap scaling
to the app, which keeps the game image at its integer device-pixel scale.
See Microsoft's [DPI guidance](https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows)
and [WM_DPICHANGED contract](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged).

Original field zoom, camera and raster generation remain unchanged. This is the
desktop presentation policy applied to the completed game image. It does not
rewrite script zoom values or promote original renderer/3D conformance.

For deterministic Opening snapshots, --snapshot-width and --snapshot-height
select a 1..4096-pixel output size. They require --snapshot and do not change
gameplay, saved preferences or the interactive window's startup dimensions.

35 Windows presentation checks cover embedded PMv2 awareness, buffering and
whole-raster GDI+ color comparisons at eight window sizes, including 1×/2×/3×,
odd sizes and the native-size limit. All 2,949,120 RGB channel comparisons of
the real Map1 2× image against exact 2× blocks from its 1× capture agree.
Gameplay stop reports are identical. Walk and battle captures were inspected.

[Validation](../reports/integer-scaling-0.1.96.md),
[source/fixture/artifact pins](../reports/integer-scaling-fixtures.json).
