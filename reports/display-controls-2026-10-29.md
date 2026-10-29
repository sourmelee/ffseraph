# Display controls and pixel text — 2026-10-29

Opening Preview's existing launcher uses the rebuilt `ffseraph_narration.exe`.
No new launcher or font installation is required.

## Behavior

- F8 reveals extra field/world scenery at the fixed view's integer scale, even
  with debug panels visible. The centered native UI and gameplay camera stay
  unchanged. Expanded rendering remains active during scripts. Battles retain
  their fixed view; retained battle stages use the original captured image.
- F9 hides/shows the desktop header/footer. Hidden panels release the full client
  area for integer fitting, with black borders where the fixed image cannot fit.
- F11 toggles borderless full screen independently, restoring window placement
  and frame on exit. All preferences persist in `preview-display.cfg`, outside
  saves. Walk/NPC and standalone battle previews share display preferences.
- The world view rounds inverse zoom to a whole-number enlargement (minimum1),
  without altering original zoom or camera owners. The old fractional sampler
  remains available to source-contract tests.
- PixelMplus12 Regular is embedded for dialogue and in-game menus, drawn at12px
  with single-bit rasterization. The original extracted assets contain no bundled
  TTF/OTF font. This is a PC pixel-font alternative, not Android glyph parity.
- Dialogue now has a600px interior matching its original layout callback, rather
  than400px. Contents clip to the interior; original breaks/paging remain.
  Replay measurements retain Segoe UI16 and the original layout fingerprint.

## Verification

Release builds succeeded for `ffseraph_narration`, `ffseraph_walk`,
`ffseraph_preview`, `seraph_preview_tests` and `seraph_story_render_tests`.

Nine focused CTest targets passed, zero failures,156.40seconds:

- `windows_presentation_contracts` (41checks, including actual native full-screen
  frame/placement restoration, independent debug visibility, odd-size expanded
  bounds and exact1×/2×/3× pixel blocks).
- `title_frontend_windows` (including persisted F8/F9/F11 round trip in an isolated
  preferences directory, normal/debug save loading and overwrite protection).
- `field_story_render_contracts` (including every RGBA channel of the expanded
  Map1 central crop versus the fixed view, fractional zoom snapping to1×, exact
  2× world blocks and4,370 read-only render calls through the opening corridor).
- `field_story_presentation_contracts`, `field_walking_contracts`,
  `effect_contracts`, `field_scene_effect_contracts`, `field_map_zoom_contracts`,
  `field_message_contracts`.

Existing slots3/4 replayed to the world map and rendered expanded captures, with
panels both visible and hidden. Slot2 replayed and rendered its dialogue. Also
inspected a party-menu capture and opening tombstone dialogue. Captures live in
`build/display-check/`. SHA-256 comparisons of all four actual save files before
and after testing are identical; no real save was written. The entire test suite
was not run; the checks above cover the changed presentation paths.

Font attribution, original download URL and SHA-256 are in
`third_party/pixelmplus/README.md`; redistribution permission is in `LICENSE_E`.

## Slowdown correction

Reproduced severe slowdown with Slot3, after closing its party menu. The local
CMake cache had empty C++ Release flags, so the compiler generated unoptimized
runtime/preview code. Expanded scenery multiplied the cost of the per-pixel
floating-point palette renderer. Release targets now explicitly use MSVC `/O2`;
neutral tiles/sprites use a copy/integer-blend path, preserving the existing
general palette path for non-neutral colors, tints and partial opacity.

Repeatable full-paint benchmark: Slot3,12 input ticks, Back at1/4/7, panels on,
1920×1080,60 repeated paints with no gameplay advancement or PNG encoding:

| View | Before | After |
| --- | ---: | ---: |
| Expanded | 85.2429 ms/frame | 14.4919 ms/frame |
| Fixed | 52.5120 ms/frame | 10.8868 ms/frame |

Expanded rendering is5.88× faster in this measurement, below the33ms game timer.
Slot4 expanded at1600×900 also measured18.7814ms/frame (while regression tests
were running). These are local timings, not a hardware-independent guarantee.

Before/after PNG SHA-256 hashes are identical for each view:

- Expanded: `497ac21039b1b526e1682dd7b99cb1bf33916562533fa1b396755bfaf7c1ff8a`
- Fixed: `179d24685b4c9b464b32859390dd7e34679db86c88f4ef75c468b9d000c8cb9c`

Artifacts: `build/display-check/perf-*-before.png` and `perf-*-after.png`.
All four actual saves remain byte-identical. Use `--benchmark-frames N` with a
snapshot to repeat the measurement.
