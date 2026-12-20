# FFSeraph for the R36S on ROCKNIX

This port targets the 64-bit RK3326 ROCKNIX build for the Game Console R36S.
Use the [R36S device page](https://rocknix.org/devices/unbranded/game-console-r35s-r36s/)
to identify the firmware for your device.

## Install

1. Download **FFSeraph-v0.2.22-ROCKNIX-R36S-arm64.zip** from the
   [device release](https://github.com/sourmelee/ffseraph/releases/tag/v0.2.22).
   Extract it on your computer.
2. On your computer, open **FFSeraphLauncher** and select or import your own
   Android game data. Choose **Export for device…** and select a folder.
   The launcher writes an **FFSeraph-data** directory there.
3. On the ROCKNIX games card, open **roms/ports**. Copy **FFSeraph.sh** and the
   **ffseraph** folder from the ZIP into it. If you copy over the network, the
   corresponding path is **/storage/roms/ports**. See
   [Adding Games](https://rocknix.org/play/add-games/) for card and network setup.
4. Copy the entire **FFSeraph-data** folder into **roms/ports/ffseraph**. Check
   that the resulting layout matches the example below.
5. Refresh the game list or restart EmulationStation. Open **Ports → FFSeraph**.

```text
roms/ports/
├── FFSeraph.sh
└── ffseraph/
    ├── FFSeraphGame
    ├── PixelMplus12-Regular.ttf
    ├── lib/
    └── FFSeraph-data/
        ├── ffseraph-data.txt
        └── game/
            └── boot_data.dat
```

The port uses ROCKNIX's SDL controller mappings. Follow the button prompts in
game. Use the D-pad to move, Start to pause, and Select to toggle the minimap.
Save before using ROCKNIX's exit shortcut, **L1 + Start + Select**.

## Saves, updates and startup problems

The game creates **roms/ports/ffseraph/saves/**. To bring over a compatible
ordinary save from a PC, close the game and copy the `save-N.ffsave` file into
that folder. Keep a backup of this folder and your existing saves.

The game checks for new ROCKNIX R36S builds when the handheld is online.
Use **Confirm** to install or **Cancel** to defer in the game's update window.
Restart once installation completes. The update uses
the firmware's `curl` and `sha256sum`, replaces **FFSeraphGame**, and leaves the
previous executable in **FFSeraphGame.previous**. You can also update manually
by extracting the new ZIP over the two program paths after backing up saves.

If the port exits immediately, open **roms/ports/ffseraph/rocknix.log**.
Check the **FFSeraph-data/game/boot_data.dat** path first. On an ext4 card,
make both **FFSeraph.sh** and **ffseraph/FFSeraphGame** executable if copying
removed their execute bits.

## Graphics and performance

The optimized device build prefers SDL's OpenGL ES 2 renderer with draw
batching. `rocknix.log` records the selected SDL video and render drivers,
the OpenGL renderer when available, and periodic timings for simulation,
drawing, and presentation. A Mali or Panfrost renderer indicates a GPU path.
`software`, `llvmpipe`, or `softpipe` indicates that the display path is
running on the CPU. `over_budget` counts frames whose work exceeded the
game's 33 ms frame budget. Compare `fps` with `updates_hz` to see whether
slow drawing is affecting game speed. The world-map renderer uses the same
default zoom and minimizes pixel work at that zoom.

Try the default first. For a comparison over SSH, close the game and run
the following from the `ports` folder. Each run replaces `rocknix.log`, so
copy the first log before running the second command.

```sh
SDL_RENDER_DRIVER=opengles2 ./FFSeraph.sh
SDL_RENDER_DRIVER=software ./FFSeraph.sh
```

Load the same save and try standing still, walking and one battle in each
run. `FFSERAPH_PROFILE=0` turns off periodic frame timings. FFSeraph still
composites scene pixels on the CPU, so the OpenGL ES renderer accelerates
presentation, texture scaling, blending and UI. Vulkan would need a new
rendering backend and working device drivers to move scene work to the GPU.

## Build from source

On a Linux host or WSL, install CMake, Ninja, pkg-config, Python 3 with pip,
zip, and the SDL2 and SDL2_ttf development headers. Check out the release tag
and run:

```sh
bash build-rocknix-r36s.sh
```

The build pins the cross compiler and SDL runtime through
[the Linux device build](LINUX_DEVICE_BUILD.md). The output ZIP, updater payload
and checksums are in **build/rocknix-r36s/dist/**. The cross-build explicitly
enables release optimization and tunes AArch64 code for Cortex-A35. The
game starts with the R36S's 640×480 layout. The port prefers
ROCKNIX's SDL implementation and uses the bundled runtime if needed.

The archive contains the engine, font and support libraries. Supply your own
game data using the PC launcher.
