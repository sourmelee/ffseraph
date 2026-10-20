# FFSeraph 0.1.96 — integer-only nearest-neighbor previews

Validated 2026-10-20. Started at clean HEAD
`32950be7b56a3b950a9e9950a070f77d94df8069` (0.1.95). The user explicitly selected
integer-only scaling after confirming that nearest-neighbor filtering was already
enabled. The local commit containing this report is titled
`Use integer-only nearest-neighbor scaling in all previews`.
Resolve with `git log -1 --format=%H -- reports/integer-scaling-0.1.96.md`.

## Result

The shared desktop game viewport fits the 640×384 native image at a whole-number
multiplier, centered at integer device coordinates. Opening, walking/NPC and
battle previews all use it. Both the old 1.5× enlargement and fractional resize
transform are removed from game drawing. Messages/Help/fades/battle overlays use
the same transform. Desktop vector text, controls and audio settings retain their
layout. Minimum resizing preserves a complete 1× raster; forced smaller drawing
surfaces clip at 1×. Original scene zoom and native raster generation are unchanged.

An embedded Per-Monitor V2 manifest prevents Windows from bitmap-stretching the
finished preview. Each window handles WM_DPICHANGED and computes its minimum
outer dimensions at the current DPI. This follows Microsoft's
[DPI guidance](https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows)
and [window DPI-change contract](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged).
The compiled three preview executables and presentation test all contain the
PMv2 manifest; the Windows test also verifies the actual runtime awareness.

Opening snapshots accept explicit width/height (1..4096) to exercise the same
resize drawing path. Snapshot preferences remain temporary and audio defaults
silent. No original settings, input, clocks or game ownership changes.

## Verification

- Release and all98 CTest targets pass, zero failures, **159.64 seconds**. Full-suite elapsed time
  and exact final build/test hashes are recorded in the pinned manifest.
- 35 Windows presentation checks pass, including the actual PMv2 awareness,
  existing buffer/lifetime behavior and every GDI+ output pixel at eight sizes.
  Cases cover 1×, 2×, 3×, odd sizes, minimum native size and forced undersizing.
  The test begins with an unrelated 1.5× transform, proving that game drawing
  resets the chrome transform instead of multiplying its integer scale by it.
- Actual Counter-route captures at960×736 and1280×1000 both stop at7866,
  Map1/generation12, with the same exact walking-input boundary. At1× the game
  origin is160,144; at2× it is0,73. Every2×2 output block matches its1× pixel:
  2,949,120 RGB channel comparisons, zero differences. Full stop reports match.
- Final Opening1×/2×, walking and battle captures are visually inspected.
  All preview captures complete successfully and retain native image proportions.

The actual story checkpoint remains7866 Counter /8226 established,
Map1/generation12, ready mode0x20000 and zero event roots before a normal Right
press. Exact retained reason: `Live player input movement is not integrated`.
No unsupported script packet is pending there. Player125/layer0/cell66,84 /
direction1, party [0,6,-1,7,-1,-1,-1,-1], Sol HP71/MP21 and battle result/RNG
0x100/230 or0x200/144 remain. Both routes with both soundtracks still match
silent gameplay every tick. The prior exact actor-query and earlier checkpoints
remain asserted. This milestone does not implement player walking.

## Authority and preserved inputs

No new FFOracle intake, fixture expectation edits, native renderer promotion or
whole-vector promotion. Desktop captures intentionally change layout under the
user's request. Gameplay remains0.13.0 at
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`; presentation remains0.19.0 at
`c0cc6681b255aace4c8695688b418df374d21897`. FFOracle/FFSmith are untouched.
All original source/fixture inputs, all261 retail audio hashes and all55 frozen
gameplay files are rechecked. The previous milestone's30 input/artifact pins
matched before rebuilding. Historical executable/capture hashes remain historical.

Registered native2635/0/1402, field1033/0/3172 across18 transports, 350 separate
effects, presentation200/0/400 and all150 whole actions pending remain unchanged.

[Implementation policy](../docs/INTEGER_SCALING.md),
[exact hashes and captures](integer-scaling-fixtures.json),
[GitHub Desktop description](commit-0.1.96.txt).

Next recommended milestone remains actual player walking through existing
control/collision/motor/camera contracts, then following the story's destination.
World-map presentation/minimap or menu/configuration work are alternatives.
Let the user choose first; one verified local commit per milestone, never push.
