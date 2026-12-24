# FFSeraph on PS4 and PS Vita

These are homebrew previews. The PS4 package is a PKG and the PS Vita
package is a VPK. Both use only open-source SDKs, and both contain the
engine, its font and notices. They have no game data and no Sony software.

You need a console that already runs homebrew: a PS4 with GoldHEN or an
equivalent, or a PS Vita with HENkaku or Ensō on firmware 3.60 or later.
Both builds have been played in emulators. **Neither has been confirmed on a
real console yet.** Keep a separate copy of your saves.

## Install

1. In the desktop launcher, choose **Export for device**. It writes a folder
   named `FFSeraph-data`.
2. Copy that folder to the console over FTP or USB:

   | Console | Folder |
   | --- | --- |
   | PS4 | `/data/FFSeraph/FFSeraph-data/` |
   | PS Vita | `ux0:data/FFSeraph/FFSeraph-data/` |

   Inside it you should see `ffseraph-data.txt` and `game/`.
3. Install the package from the release ZIP.
   - **PS4:** copy `FFSeraph.pkg` to the top folder of a USB drive and use
     **Debug Settings → Game → Package Installer**.
   - **PS Vita:** copy `FFSeraph.vpk` to the console and open it in VitaShell.
4. Start FFSeraph. The first launch checks the exported files and shows
   **Checking game data** with a percentage. Later launches check only the
   file sizes, until you copy a new export.

Saves, settings and the log live in the same `FFSeraph` data folder, outside
the application. Installing a newer package or removing the application
leaves them alone. The title ID on both consoles is `FFSE00001`.

## Controls

The game shows the matching button names. They can be changed under
**Options → Controls**.

| Action | PS4 | PS Vita |
| --- | --- | --- |
| Confirm | × | × |
| Cancel, and hold to dash | ○ | ○ |
| Party menu | △ | △ |
| Map and context actions | □ | □ |
| Previous and next member | L1, R1 | L, R |
| Pause menu | OPTIONS | START |
| Minimap | Touch pad click | SELECT |
| Optimize, remove equipment | L3, R3 | Assign a button in Controls |
| Mobile assets on or off | L2 + R2 | Assign two buttons in Controls |

On PS Vita, touching the screen shows the on-screen controls and any button
press or stick movement hides them again. The rear touch pad is not used.

**Options → Graphics** turns Mobile assets on by kind, and **Options →
Display → Screen fit** picks Expanded, Pixel-perfect or Pixel-perfect crop.
Automatic is Pixel-perfect crop on PS4 (3× at 1080p) and Expanded on Vita.

## If something goes wrong

FFSeraph writes `ffseraph.log` in its data folder and replaces it on each
start. Copy it before starting the game again. If the PS4 build crashes, the
end of the log has a short report (what failed, the registers, return
addresses); the `symbols-PS4` file of the same version turns its addresses
into function names. A stack overflow leaves no report. The Vita build does
not write a crash report yet. For a Vita crash dump, the `symbols-PSVita` file of
the same version ([release builds](RELEASE_AUTOMATION.md#console-symbols))
matches its addresses.

Without `FFSeraph-data`, or with an empty file named `device-check.enabled`
beside it, the game opens a check of the screen, buttons, sound and storage
instead. Its report is `device-check/report.txt` in the data folder.

When you report a problem, include the console model, the firmware, the
FFSeraph version, `ffseraph.log` and, if you ran the check, `report.txt`.

## Current limits

- **Not tested on hardware.** See the results below.
- PS4 drawing uses the CPU at 1920×1080. If a scene cannot reach 30 frames
  per second, game speed stays correct and fewer frames are drawn. The log
  records this as `fps` and `updates_hz`.
- Pictures keep whole-pixel scaling. Battles on the 960×544 Vita screen are
  therefore framed at 1×.
- Save Transfer is included from 0.3.2 but has not run on a console. In the
  emulators, PS Vita sent and received saves and PS4 received them; sending
  from PS4 is untested (see below). If it fails, copy saves over FTP or USB
  and send `ffseraph.log`. The built-in updater is not available; install
  new packages by hand.
- The icons are placeholders.

## What has been tested

The 0.3.0 code was run with a private game-data export in shadPS4 0.21.0
and Vita3K 0.2.1.

| Check | PS4 (shadPS4) | PS Vita (Vita3K) |
| --- | --- | --- |
| Device check: screen, storage, sound callback, controller | Pass | Pass |
| Game-data check and title | Pass | Pass |
| Load a save, walk on the world map, party menu | Pass | Pass |
| Save to a new file | Pass | Pass |
| Load that file after a restart | Pass | Pass |
| Random battle, attacks and damage | Pass | Pass |
| Recovery copies are written | Pass | Pass |
| Real console | Not run | Not run |

The 0.3.1 code repeated the title, load, world map, random battle, save to a
new file, reload and recovery copy in shadPS4, and the title, load, world map
and touch controls in Vita3K. The first start measured the export in 2.3 s
(shadPS4) and 2.5 s (Vita3K) and later starts checked sizes in under 0.5 s.
Saving took 7 ms instead of reading the game data again. On Vita3K a tap
showed the touch controls, and a D-pad or × press hid them until the next tap.

The 0.3.2 code ran Save Transfer against the Linux build on the same
computer:

| Transfer | PS4 (shadPS4) | PS Vita (Vita3K) |
| --- | --- | --- |
| Receive from Linux: discovery, code, save card, keep in a new file | Pass | Pass |
| Send to Linux: save cards, discovery, code, copy | Not shown: the Linux build never saw the emulated PS4's broadcast | Pass |

Vita3K refused `accept` with no address buffer, so 0.3.2 always passes one.
The PS4 send path uses the same code as the other builds; whether the
emulator or the console drops the broadcast needs a hardware test.

An emulator does not show console speed, memory limits or package
installation. A console build leaves preview after the title, field, battle,
save and reload, and 30 minutes of play with sound all pass on hardware.

## Build on Linux or WSL

Install CMake, Ninja, curl, patch, zip and unzip. PS4 also needs zstd and
Clang, LLD and LLVM 18. PS Vita also needs pkg-config. On Ubuntu 24.04:

```sh
sudo apt-get install ninja-build patch unzip zip zstd pkg-config clang-18 lld-18 llvm-18
```

One script downloads the pinned SDK for a target and checks each file
against its SHA-256. The other builds the package:

```sh
eval "$(bash tools/fetch_console_sdk.sh ps4 build/sdk-ps4)"
bash build-ps4.sh

eval "$(bash tools/fetch_console_sdk.sh vita build/sdk-vita)"
bash build-vita.sh
```

The ZIPs are written to `build/ps4-preview/dist/` and
`build/vita-preview/dist/`. `WORK_DIR` changes the build folder,
`BUILD_JOBS` the number of parallel jobs, and `OO_LLVM_BIN` the LLVM 18
folder.

| Part | PS4 | PS Vita |
| --- | --- | --- |
| SDK | OpenOrbis 0.5.4 | VitaSDK 2026.08 |
| SDL2 | 2.32.10 with the drivers in `ports/ps4/sdl/` | 2.32.8 from VitaSDK |
| Drawing | SDL software renderer into two display buffers | SDL's GXM renderer |
| Text | SDL2_ttf 2.24.0 | SDL2_ttf 2.24.0 |

GitHub Actions builds the same packages. Run **PS4 and PS Vita packages** by
hand for any branch. The [full release](RELEASE_AUTOMATION.md) includes both.

## Notes for developers

`src/console_runtime.cpp` holds the console start-up differences:

- **Stacks.** The game thread needs more than either console gives by
  default. PS4 runs the game on its own 4 MiB thread, and Vita sets a 2 MiB
  main stack. Worker threads get at least 1 MiB on PS4 and 512 KiB on Vita.
- **PS4 clock and locks.** OpenOrbis's musl headers and the system library
  disagree about the monotonic clock number and the size of a mutex
  attribute. The file replaces the affected functions.
- **Vita threads.** libstdc++ refers to pthread weakly, so `CMakeLists.txt`
  links the whole library. Without that, `std::thread` always fails.
- **Vita textures.** SDL's Vita renderer loses its clip area when a texture
  is destroyed during a frame that uses it. The canvas keeps such textures
  until the next frame.

The PS4 window uses `XBGR8888`, because SDL has fast scaled blends for that
format. `tools/make_console_icons.py` draws the placeholder icons. Vita
images must stay 8-bit palette PNGs.

- [OpenOrbis SDK](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
- [VitaSDK](https://vitasdk.org/)
- [SDL notes for PS Vita](https://wiki.libsdl.org/SDL2/README-vita)
