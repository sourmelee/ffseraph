# FFSeraph on Xbox 360

This is a homebrew test build. The ZIP holds a folder with `default.xex`, the
fonts and notices. It has no game data and no Microsoft software, and it is
built only with [xsdk](https://github.com/xenosworks/xsdk), an open-source
SDK made from public reverse engineering.

You need an Xbox 360 that already runs homebrew, with RGH or JTAG. **The
build has not run anywhere yet**, so it is not among the release downloads.
Every release run on GitHub keeps it for 7 days as the artifact
`test-Xbox-360`. Keep a separate copy of your saves.

## Install

1. In the desktop launcher, choose **Export for device**. It writes a folder
   named `FFSeraph-data`.
2. Unzip the package. Copy its `FFSeraph` folder to the hard disk or to a
   USB drive, where your dashboard looks for homebrew.
3. Copy `FFSeraph-data` into that folder:

   ```text
   FFSeraph/
   ├─ default.xex
   ├─ PixelMplus12-Regular.ttf
   ├─ PressStart2P-Regular.ttf
   ├─ FusionPixel12-Subset.ttf
   └─ FFSeraph-data/
      ├─ ffseraph-data.txt
      └─ game/
   ```
4. Start `default.xex` from the dashboard. The first start checks the
   exported files and shows **Checking game data** with a percentage. Later
   starts check only the file sizes, until you copy a new export.

Saves, settings and the logs live in the same folder. To update, replace
everything in it but `FFSeraph-data` and `saves`.

## Controls

The game shows the matching button names. They can be changed under
**Options → Controls**.

| Action | Controller |
| --- | --- |
| Confirm | A |
| Cancel, and hold to dash | B |
| Party menu | Y |
| Map and context actions | X |
| Previous and next member | LB, RB |
| Pause menu | START |
| Minimap | BACK |
| Optimize, remove equipment | Left stick, right stick |
| Mobile assets on or off | LT + RT |

The first controller that is switched on plays; it does not matter which
quarter of the ring it has. **Xbox Home** in the Guide ends the game at once,
without a last save, so save first or leave through the title menu.

## If something goes wrong

FFSeraph writes `ffseraph.log` in its folder and replaces it on each start.
The SDK writes `default.log` beside it. Copy both before starting the game
again. A crash leaves no report: the open SDK cannot catch it yet.

Without `FFSeraph-data`, or with an empty file named `device-check.enabled`
beside it, the game opens a check of the screen, buttons, sound and storage
instead. Its report is `device-check/report.txt`.

When you report a problem, include the FFSeraph version, both logs and, if
you ran the check, `report.txt`.

## Current limits

- **Not tested**, neither in an emulator nor on hardware.
- The picture is 1280×720 and the console scales it to the television. On a
  4:3 television it has black bars; an interlaced output gets 640×480.
- The built-in updater is not available; copy new versions by hand.

## Build on Linux or WSL

On Ubuntu 24.04:

```sh
sudo apt-get install build-essential bison flex texinfo libgmp-dev libmpfr-dev libmpc-dev \
  curl git patch xz-utils zip unzip ninja-build cmake python3 glslang-tools
eval "$(bash tools/fetch_console_sdk.sh xbox360 build/sdk-xbox360)"
bash build-xbox360.sh
```

The first command after the packages builds a complete GCC and takes a long
time. The ZIP is written to `build/xbox360-preview/dist/`.

## Notes for developers

- **Drawing.** `ports/xbox360/sdl/` has SDL 2 drivers for the screen, the
  graphics chip, sound and the controller. The chip draws into 10 MiB of its
  own memory and copies the result out. The screen keeps its place there for
  the whole frame, and a target texture gets a second place beside it.
- **Texture memory** comes from the console in 64 KiB pieces, so the driver
  hands out 4 KiB pages of larger blocks.
- **Threads.** The console starts a new thread on the hardware thread of its
  creator. `src/console_threads.cpp` moves each to another core first.
- **File names.** The hard disk takes 42 characters at most.
  `temporaryStamp()` in `src/file_replace.h` keeps temporary names short.
- **Byte order.** The console is big-endian, like the Wii U and PS3; see
  [Wii U](WIIU.md).
