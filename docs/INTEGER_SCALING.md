# Integer-only game presentation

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
