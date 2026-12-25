# Linux device build (64-bit ARM)

Audit snapshot: 2026-12-15.

FFSeraph's SDL frontend (`src/linux_desktop.cpp`) runs unchanged on 64-bit
ARM Linux devices: Raspberry Pi OS on a Pi 400, and R36S-class handhelds
(ArkOS, dArkOS and similar). Those devices run without the launcher. The
launcher on a PC prepares the game data and exports it with
**Export for device…** (see `src/game_data_package.h`).

## Build

On any Linux PC with Python 3 and pip, CMake, Ninja, pkg-config and the SDL2
and SDL2_ttf development headers:

```sh
bash build-linux-device.sh
```

The result is `build/linux-device-arm64/FFSeraph-linux-arm64/`:

| File | Purpose |
| --- | --- |
| `FFSeraphGame` | The game, aarch64, stripped |
| `lib/libSDL2-2.0.so.0`, `lib/libSDL2_ttf-2.0.so.0` | Bundled SDL, found through the `$ORIGIN/lib` run path |
| `FFSeraph.sh` | Starts the game with `FFSeraph-data/game` beside it and keeps saves in `saves/` |
| `README-DEVICE.txt` | Player instructions |
| `PixelMplus12-Regular.ttf`, `PressStart2P-Regular.ttf`, `FusionPixel12-Subset.ttf`, `Licenses/`, `CHANGELOG.md` | Fonts and notices |

The folder contains no game data.

### Choices

- **Zig as the cross compiler** (pip `ziglang`, pinned). With Zig, the binary
  can target **glibc 2.27**, which older handheld firmware still ships.
  Ubuntu's own cross compiler links against the build PC's glibc (2.39 on
  Ubuntu 24.04), so its output does not start on such firmware. C++ is linked
  statically (Zig's libc++), so the game itself needs only libc, libm,
  libpthread and libdl. (HIGH: `readelf -d` and `objdump -T` on the build,
  where the newest symbol version is GLIBC_2.27.)
- **SDL from the pinned `pysdl2-dll` aarch64 wheel**, checked by hash. That
  SDL loads X11, Wayland and KMSDRM at runtime, so the same file serves the
  Pi desktop and handhelds without a desktop. SDL2_ttf needs the system's
  `libstdc++.so.6` and `libgcc_s.so.1`. (HIGH: `readelf -d`.)
- **SDL headers come from the build PC.** Only the generated
  `_real_SDL_config.h` is architecture-specific. For ARM, the script removes
  its x86 `immintrin.h` switch. (MEDIUM: the other settings match a
  64-bit Linux build. The emulated checks below pass.)

## Verification

The following ran in the cloud, under QEMU user mode (`qemu-aarch64-static`,
dummy video and audio), with the owner's retail data:

- **Presentation matrices:** `--presentation-matrix` with the field fixture
  `pc_checkpoint_0_1_108_field.ffs` and the battle fixture
  `pc_checkpoint_0_1_100_attack.ffs`. The images at 1280x720, 1280x960,
  1280x1024, 640x480 and 960x544 are byte-identical to the x86-64 build's.
- **Desktop smoke run:** `--smoke`, audio enabled on the dummy driver. It
  reaches the same frame, map and state fingerprint as x86-64
  (`frame=4880 map=300 state=4607225282867647666`). Every screenshot, settings
  file and save it writes is byte-identical.

**Not verified on hardware:**
- startup on Raspberry Pi OS or on handheld firmware
- KMSDRM output
- controller mappings
- audio latency
- performance on the RK3326 (R36S)

Those need the owner's devices; record results here with the firmware name
and version.

## Handheld notes (to confirm on hardware)

- **Screen:** R36S-class screens are 640x480. With **Expand the view**, the
  field fills the whole screen at 1x nearest-neighbour. Battles keep their
  640x384 page with bars above and below. (Owner decision: expand the view
  on non-16:9 screens.)
- **Controller:** SDL must recognise the built-in controller. If it does not,
  the firmware's `SDL_GAMECONTROLLERCONFIG` mapping is needed. `FFSeraph.sh`
  passes the environment through unchanged.
- **Ports menu:** ArkOS-style firmware lists `.sh` files under its Ports menu.
  Where the folder goes is firmware-specific; `README-DEVICE.txt` stays
  generic until a device has been tested.
