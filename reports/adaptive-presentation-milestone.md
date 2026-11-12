# Adaptive presentation, UI layout and gameplay zoom — milestone report

Date: 2026-11-12. Branch `feature/adaptive-presentation-zoom`, based on
`origin/main` 02cdc48 (0.1.218). Design and user documentation:
[docs/PRESENTATION.md](../docs/PRESENTATION.md).

## Validation environment (read first)

No Windows/MSVC machine was available to this session. The branch was built
with MinGW-w64 (GCC 13, posix threads, static) and every Windows executable was
run under Wine 9 + Xvfb with the retail `proper_obb`, the FFOracle fixtures
and the local `build/*-0.*` oracle snapshots. Segoe UI was replaced by
Microsoft's metric-compatible Selawik renamed to "Segoe UI". The same
toolchain built `origin/main` as the baseline, and every failing test was
re-run with the baseline binaries.

Build-only adjustments were applied to a mirror copy, never to the branch:
`0x4e+2`-style hex literals (a GCC pp-number) get a space, mingw's
`Bitmap::Save` gets its missing third argument, the three wWinMain/wmain
targets link with `-municode`, and `libxaudio2` resolves to `libxaudio2_8`.

**Re-run on Windows before merging** (`build.ps1`, full CTest). The Wine
results below are differential evidence, not a substitute.

## Results

### CTest (branch, Wine)

315 tests (311 existing + 4 new). 281 passed. 34 failed — **every one also
fails with the `origin/main` baseline binaries in this environment, with the
same exit code and the same first failure message** (checked one by one):

| Group | Tests | Environmental cause |
| --- | --- | --- |
| Oracle snapshot executables not built | battle_item_menu, battle_spell_menu, battle_presentation_movement, battle_death | the freeze tools need the FFOracle git repository (`git show`) |
| Missing data | field_encounter (`raw_obb`), field_map_zoom (`zoom-oracle`) | not staged |
| MinGW floating point vs MSVC | 17 palette/texture contracts, effect_contracts, battle_command_action, battle_disappearance, reconstruction, field_screen_filter (ARM vignette vertex), ailment_magic_live_story | float bit differences |
| Desktop text layout gate | title_frontend_windows, job/ability/row/system_menu_frontend, enemy_magic_live_recovery | Selawik ≠ Segoe UI metrics |
| Wine GDI+/DPI | windows_presentation_contracts (PMv2 stretching, GDI+ 3x nearest neighbour) | Wine |
| Sweep harness | battle_execution_sweep (exit 4, identical output) | baseline identical |

New tests: `presentation_geometry_contracts` 145/145 (also native Linux),
`presentation_render_contracts` 37/37, `presentation_matrix_field` and
`presentation_matrix_battle` pass (16 configurations each). One existing
expectation changed deliberately: `title_checkpoint_contracts` now expects 5
Options rows (Display was added) and 15 Display rows.

### Original presentation is pixel-identical to 0.1.218

Baseline and branch (`--presentation original`) snapshots at frame 200 of the
opening, field checkpoint 108, battle checkpoint 100 and the menu checkpoint
109; sizes 960×736 with panels, 640×384, 1280×768, 1919×1081; F8 off and on:
**32/32 game images identical**. Only the debug chrome text differs (new hint
line and presentation status).

### Gameplay invariance

`presentation_matrix_*` checks `storyStateFingerprint`, story frame, journal
inputs/ticks and the stop state before and after painting all configurations,
plus UI-scale and zoom changes: unchanged. Presentation keys return before the
held-key/journal path. No checkpoint runtime or version string was bumped.
Saves, Replay States and journals are byte-for-byte the same formats.

### Scene/UI independence and exactness (matrix)

- Every sampled physical scene pixel is the exact nearest-neighbour source
  pixel. Integer modes give whole s×s blocks, and Fractional samples the pixel
  centre. Unused space is black.
- The expanded field raster keeps the original frame's pixels exactly.
- Battle HUD pixels are identical at battle zoom 1×, 2×, 3×, 4× and 6×. Auto
  Cover stays 3× at UI 50/100/150 %, and the UI scale is unchanged by field
  zoom 1/2/4×.

## Paint benchmark (Wine, 2 vCPU, 60 frames, ms per frame)

| State | Size | Original | Adaptive |
| --- | --- | --- | --- |
| Battle | 1280×720 | 26.5 | 27.6 |
| Battle | 1920×1080 | 54.7 | 39.8 |
| Battle | 2560×1440 | 94.3 | 54.1 |
| Field (F8) | 1280×720 | 35.1 | 13.2 |
| Field (F8) | 1920×1080 | 72.2 | 23.9 |
| Field (F8) | 2560×1440 | 115.3 | 36.8 |

At 1080p and above, Adaptive is faster. The scene is rasterized once at
logical size and composed by an explicit integer nearest-neighbour loop
instead of a scaled GDI+ DrawImage. The UI layers are reused (one allocation
per canvas size), and the frame vector is reused. The absolute numbers are
Wine's, so measure again on Windows.

## Captures (`reports/adaptive-presentation/`)

Battle (checkpoint 100):
- `battle-original-640x384`
- `battle-4x3-1280x960` (Auto Cover 3×, cropping 320 px at the sides)
- `battle-16x9-1920x1080` (Auto Cover 3×)
- `battle-16x9-1920x1080-manual-4x`
- `battle-16x9-1920x1080-auto-fit`
- `battle-16x9-1920x1080-ui-150`
- `battle-4x3-viewport-on-1920x1080`

Field (checkpoint 108, world map, Expanded View):
- `field-original-640x384`
- `field-4x3-1280x960`
- `field-16x9-1920x1080`
- `field-16x9-1920x1080-fixed-field` (F8 off)
- `field-16x9-1920x1080-field-zoom-1x`

Menu: `menu-16x9-1920x1080`.

## Found and fixed during validation

- Consecutive UI groups of one family erased each other (the party HUD
  disappeared behind the enemy window group). Layers are now cleared only when
  first prepared. Covered by a render test and the matrix HUD probe.
- GDI+ DrawImage nearest-neighbour scaling is not exact at 3× under Wine (the
  baseline's own `windows_presentation_contracts` fails the same way).
  Adaptive composition therefore uses the portable software compositor and a
  1:1 `SetDIBitsToDevice` copy, which is exact everywhere.

## Remaining limitations

See docs/PRESENTATION.md § Limitations. Summary:
- Effects with explicit full-screen geometry inside the field effect player or
  battle effect owners stay scene-local.
- The front-end pages keep the 960×736 desktop layout.
- Integer UI scale is reachable only in whole steps.
- Walk/NPC and the battle preview keep the Original pipeline.
- Nothing was verified on real Windows (see top).
