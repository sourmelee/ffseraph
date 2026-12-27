# Performance across FFSeraph platforms

FFSeraph advances the game at 30 ticks per second. Drawing, simulation and
presentation share about 33.3 ms of wall time for a normal frame. The SDL
backend can accelerate compositing the UI and displaying the finished scene.
Field and battle still produce complete CPU rasters before the display upload.
Use the existing pixels and save fingerprints to check which changes affect
presentation and which change the game.

## Repeatable measurements

1. Build the `seraph_render_workload` target in Release mode and run the
   executable. It emits elapsed time and a pixel fingerprint for a 640×384
   vignette, battle background, tint, scaled actor and scaled or rotated
   spell layers. Use the same host and compiler when
   comparing code changes. A cross-build under emulation checks execution
   and pixel agreement during development. Device timings require hardware.
2. On the device, keep the same asset export and copy an ordinary save into
   a scratch slot. Record cold and warm time to title, one minute of field
   walking, and one battle with an effect and a result screen. Keep the
   graphics backend, aspect ratio, soundtrack and package version in the log.
3. Use `FFSERAPH_PROFILE=1` on SDL platforms with a shell. ROCKNIX and New 3DS
   enable logs by default. Compare achieved FPS, milliseconds in simulation,
   audio, drawing and present, and over-budget frames. The combined
   `draw_audio_ms` includes both `audio_ms` and `draw_ms`. A late frame
   can run several game ticks before the next presentation, so check both
   `fps` and `updates_hz` against 30. Measure peak resident memory
   where the OS exposes it. On small consoles record free heap at title,
   field entry, battle entry and after repeat field returns.
4. Run the existing field and battle render contracts and the opening
   smoke, then reload an ordinary save. A repeatable result needs identical
   input and gameplay fingerprints. Use screenshot comparisons for visual
   changes and keep reference geometry and blending tests for new backends.

The 0.2.23 changes fixed an unoptimized ARM64 Linux build and improved two
shared CPU paths. In the previous matched-pixel Linux microbenchmarks, a
battle background went from about 3.8 to 0.43 ms per draw and a vignette
from 6.5 to 1.7 ms. The R36S preview also completed the opening in ARM64
emulation. Those numbers describe the two workloads and the emulated boot.
A physical frame rate for any console still needs a device run.
Device export validation now reads the gameplay content identity once and
continues checking the manifest's file sizes and loop file. Replays still
compute their own fingerprint when needed.

### Handheld field and battle rendering

The flat world view at 1× draws only the visible crop at integer display
scales. The original camera, map coordinates, zoom controls and minimap
remain in effect. At 400×240 this avoids rasterizing 149,760 off-screen
pixels per layer of a 640×384 view. Perspective, scripted zoom and active
effects keep their existing sampling rules.

The SDL player reuses the field and battle image buffers. Large enemy and
spell draws resolve the palette once per draw. Rotated spell layers step
through source coordinates across a row and repeat the original inverse
calculation near texel boundaries. The software renderer keeps full effect
coverage and the original draw order.

New 3DS, Vita and Switch keep shared game tables in memory for the process
lifetime. These builds also retain up to 16 recently decoded effect images
within a 2 MiB pixel budget. Restart the application after replacing a
game export. Desktop builds still check the timestamps and sizes of shared
tables. These caches do not contain saves.

For comparison, a Windows Release replay of the Elgo and airship encounters
matched all 13,603 battle raster hashes, draw command counts and the ending
game state against revision `1746f01`. This comparison excludes the SDL
dialogue and HUD. The presentation changes can be checked separately with
`--device-shots`, `--shot-page dialogue` and `--shot-page battle-message`.
The timing log reports 120 presented frames per sample on 3DS and Switch,
and 30 on Vita. Compare steady play separately from the first sample after
loading a save or changing scenes.

On the 2,533-file export, Azahar measured 85 seconds for file-size checks
and 87 seconds for the content scan before the 0.2.24 changes. The packaged
0.2.24 preview completed verification within 43 wall seconds of launch and
resumed a current native save on Map 1. Its 120-frame sample averaged
17.3 FPS and 29.8 simulation updates per second. It spent 35.4 ms per frame
in drawing and audio and 3.0 ms in presentation. The emulator lacked DSP
firmware, so the timing does not cover active audio playback.

The ARM64 world-map benchmark used the same Map 1 save in the original and
optimized cores. At 640×480, drawing the default view and minimap went from
6.91 to 4.86 ms. The 2× world-map view went from 18.51 to 6.43 ms. The pixel
fingerprints matched at both zooms. These are QEMU measurements. Check the
physical R36S with the default zoom and keep its renderer and timing log.

On the New 3DS preview, the 0.2.25 field sample with emulated controller
movement reached 29.0 FPS and 30.2 simulation updates per second. In
matched 24-frame samples, world-map drawing fell from 32.88 to 19.39 ms
and battle-command drawing fell from 156.93 to 23.63 ms. All eight SDL
screenshots from the route matched pixel for pixel. The battle draw
measurement excludes simulation and screen presentation.

Screen presentation took about 2 ms. SDL2's 3DS backend uses software
rendering. A PICA200 backend could move tile, actor and effect compositing
to the GPU. Accelerating the final screen transfer alone has about 2 ms
of headroom in these samples.
[SDL2 New 3DS notes](https://wiki.libsdl.org/SDL2/README-n3ds) ·
[Citro2D](https://github.com/devkitPro/citro2d)

## Drawing without a GPU

PS4 and any desktop without an accelerated renderer use SDL's software
renderer. 0.3.0 keeps the scaled interior of each window size, draws window
edges without the area behind them, uses plain copies for solid colors and
pictures, and blends only the visible part of a picture.

| Party menu at 1920×1080 on one test computer | Draw time per frame |
| --- | --- |
| 0.2.27 | 52 ms |
| 0.3.0 | 6 ms |

The 23 captures from `--smoke` and `--device-shots` are byte-identical to
0.2.27 with the software renderer, and with the OpenGL renderer. These
figures compare the two versions. They do not predict console speed.

## Console start-up and frame work (0.3.1)

Reports from Switch, PS Vita and New 3DS described slow play and long
loading screens. Logs from those devices were not available, so 0.3.1
removed the largest costs that the code and a desktop profile showed.
Confidence: MEDIUM for the effect on each console until its `ffseraph.log`
confirms it; HIGH for the measured desktop figures and for unchanged output.

| Work | Before | 0.3.1 |
| --- | --- | --- |
| Game-data check on each start | sizes, then 91 MB read for the content identity | sizes; the content identity is measured once per export and kept in `game-data-check.txt` |
| First save on a device export | replay and artwork fingerprints, about 400 MB read on the game thread | identities from the export manifest |
| First recovery copy | about 490 MB read by the capture writer | identities from the export manifest |
| Battle effect | `btlefc_sp.dat` (2.25 MB) read for each effect | read once per run |
| Field menu, battle start | text table (753 KB) read each time | read once per run |
| Field script start | every event script of the map copied | scripts shared |

On the test computer (one x86 core), a world-map tick fell from 0.15 to
0.06 ms. Field drawing now blends identity-colour pixels in integers,
resolves each column of an unrotated billboard once and copies or skips
four fully opaque or fully transparent pixels at a time. Averaged over 600
frames of a scripted walk from one field save:

| Field frame on the test computer | Before | 0.3.1 |
| --- | --- | --- |
| 640×384 | 0.54 ms | 0.40 ms |
| 960×544 (PS Vita) | 0.92 ms | 0.67 ms |
| 1280×720 (Switch) | 1.42 ms | 1.05 ms |
| 400×240 | 0.25 ms | 0.18 ms |
| Map with an animated background, all four sizes | 13.2 ms | 6.7 ms |

The raster hash of every frame matched for ten saves, including 301 battle
frames. The 120 `--device-shots` captures from those saves and the
`--smoke` captures are byte-identical with the software and the OpenGL
renderer. PS Vita now runs at 444 MHz (CPU), 222 MHz (bus and GPU) and
166 MHz (GPU crossbar) while the game is open. Switch keeps game speed
when a frame is late and logs frame timing, like the other consoles.

Console logs also record `Game data check: OK (checked before) in N ms`,
`First frame N ms after start`, and the time of each load and save.

## Platform priorities

| Target | Highest-value next measurement | Likely optimization if the measurement confirms it |
| --- | --- | --- |
| Windows x64, Windows ARM64 and Linux x64 | Establish a Release baseline with an accelerated SDL backend, then measure startup, field and battle separately. | Reuse unchanged scene uploads and bound allocations. Profile duplicate package checks and asset reads if startup dominates. |
| macOS Intel and Apple Silicon | Check the native SDL backend and drawable sizes on a Mac. | Address high-DPI scale and upload overhead first if present time dominates. Core raster changes already apply. |
| Desktop Linux ARM64 | Verify the new compiler flags and distinguish native GL/GLES from software GL. | Use the same CPU benchmarks and tune only for the target CPU after comparing exact output. |
| Android ARM64, ARMv7 and emulator ABIs | Measure frame pacing and audio underruns over a longer scene on a physical device. | Reuse scene buffers and prevent decode or texture pressure from blocking frame work. Check ARMv7 separately after the 32-bit type fixes. |
| R36S and similar ROCKNIX devices | Compare GPU-backed GLES and software using `rocknix.log` on the same save. | Move recurring tile or sprite work out of the CPU compositor if draw time still exceeds budget. Fix GPU selection first when logs show software fallback. |
| Switch | Read `fps`, `draw_audio_ms` and the start-up lines from `ffseraph.log` on hardware after 0.3.1. The linked player includes GLES2 and software. | Keep working textures resident and avoid redundant uploads. Profile data load and audio at map and battle transitions. |
| PS Vita | Verify graphics, memory and the 0.3.1 frame timing on hardware. Vita3K held 30 FPS on the world map and in a battle with the GXM renderer. | Bound decoded assets and encoded audio, then remove upload and present overhead if GXM is the limiting stage. [SDL2 Vita notes](https://wiki.libsdl.org/SDL2/README-vita) |
| PS4 | Read `draw_audio_ms` and `present_ms` from `ffseraph.log` on hardware. The player draws with the CPU at 1920×1080. | Split the enlargement of the scene across CPU cores if draw time exceeds budget. |
| New 3DS | Verify the first playable field/battle path, actual heap, text legibility and frame pacing on hardware. | Reduce retained assets and reuse buffers before adding a GPU-backed scene path. The current SDL2 backend uses software; Citro3D is a candidate for draw work that remains above budget. [SDL2 New 3DS notes](https://wiki.libsdl.org/SDL2/README-n3ds) |

## Earlier targets

1. **Finish the New 3DS and R36S measurements first.** They can identify CPU
   raster, I/O and memory work that benefits both older handhelds and consoles.
   Keep native save, input and rendering conformance tests independent of the
   platform adapters.
2. **Try the Wii next for a home console.** devkitPPC, libogc and a Wii SDL2
   port exist. The initial gate is a big-endian core build, then field and
   battle within the Wii's two memory banks. Explicit LE/BE readers already
   exist; compare save bytes and data identity before treating endian-sensitive
   code as portable. [Wii SDL2 port](https://github.com/devkitPro/pacman-packages/blob/master/wii/SDL2/PKGBUILD) · [Wii memory map](https://wiibrew.org/wiki/Memory_map)
3. **Evaluate PSP after memory measurements.** Its narrow memory budget makes
   an asset and audio residency profile more useful than compiling every menu
   first. Use the same data and replay tests if a 32-bit handheld frontend links.
4. **Defer PS2, GameCube and smaller handhelds until there is a measured budget.**
   A 32-bit compiler does not prove that the renderer, filesystem and audio
   fit. Establish feature costs before choosing a reduced frontend, GPU
   adapter or asset streaming work for those targets.
