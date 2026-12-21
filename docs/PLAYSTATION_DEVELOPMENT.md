# FFSeraph PS4 and PS Vita development files

The PlayStation development ZIPs for 0.2.26 contain unsigned binaries
built from [the release source](https://github.com/sourmelee/ffseraph/tree/v0.2.26),
the ELF build recipe, and the project's font and notices. PS4 uses x86-64
OpenOrbis. PS Vita uses ARM VitaSDK and includes an unsigned VELF for
development tooling alongside the debugging ELF. The archives have no
retail game data, firmware, SDK binaries, or signing material.

## Rebuild on Linux or WSL

Use the 0.2.26 source checkout, Bash, CMake, Ninja, and the relevant
open-source SDK. The recipe is in each ZIP. If running it outside the
source checkout, set `SERAPH_SOURCE_DIR` to that checkout.
`BUILD_DIR` and `BUILD_JOBS` can override the output path and job count.
Set `PLAYER_BUILD_DIR` to an existing CMake build for the same target to
reuse its objects.

| Target | Toolchain and dependencies |
| --- | --- |
| PS4 | OpenOrbis 0.5.4 with SDL2, Clang and LLD 18, SDL_ttf 2.0.15 source, and FreeType 2.13.3 source. Set `OO_PS4_TOOLCHAIN`, `OO_LLVM_BIN`, `OO_SDL_TTF_SRC`, and `OO_FREETYPE_SRC` to their real directories. |
| PS Vita | VitaSDK 2026.08 with SDL2, SDL2_ttf, FreeType, and pkg-config. Set `VITASDK` to its install directory. |

```sh
bash build-playstation-elf.sh ps4
bash build-playstation-elf.sh vita
```

Default outputs are `build/ps4-elf/FFSeraph.elf` and
`build/vita-elf/FFSeraph.elf` plus `FFSeraph.velf`. You can compare the
release files with `SHA256SUMS.txt` inside each archive. Use the same
toolchain and source versions to reproduce the build.

- [OpenOrbis SDK](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
- [SDL_ttf 2.0.15 source](https://github.com/libsdl-org/SDL_ttf/tree/release-2.0.15)
- [FreeType 2.13.3 source](https://gitlab.freedesktop.org/freetype/freetype/-/tree/VER-2-13-3)
- [VitaSDK setup](https://vitasdk.org/)

## Assemble an installer with authorized tooling

The ELF or VELF is a development input. The system that will install and
launch the package must accept the executable and package produced by your
authorized development workflow.

For **PS Vita**, once you have a platform-authorized `eboot.bin` for this
build, prepare `param.sfo` using the title ID assigned to your application.
VitaSDK can create the VPK container from those files and the included font.
Run this in the extracted FFSeraph directory.

```sh
vita-mksfoex -s "TITLE_ID=$VITA_TITLE_ID" 'FFSeraph' param.sfo
vita-pack-vpk -s param.sfo -b eboot.bin \
  -a app0/PixelMplus12-Regular.ttf=PixelMplus12-Regular.ttf FFSeraph.vpk
```

The packer places `eboot.bin` and `sce_sys/param.sfo` in the archive and
adds the font beside the executable. Install the resulting VPK using the
authorized installer on your target. [VitaSDK packer documentation](https://github.com/vitasdk/vita-toolchain#vita-pack-vpk)

For **PS4**, use your licensed PlayStation development tools and the title
and signing profile assigned to your project. Prepare the required PS4
executable and application metadata in that toolchain. Include
`app0/PixelMplus12-Regular.ttf` at the package root beside the executable,
build the development PKG, then use your authorized test system's
deployment workflow. [PlayStation Partners](https://partners.playstation.net/)

## Use your own game data

Use **Export for device** in the desktop launcher. Keep the export and
saves outside your installer. The experimental builds look for
`FFSeraph-data` under `/data/FFSeraph/` on PS4 and
`ux0:data/FFSeraph/` on Vita.

The unsigned archives are cross-builds. PS4 and Vita hardware boot and
writable storage still need verification. On a booting build, start
without game data to run the display, controller, audio, and storage
diagnostic. Its report is under `device-check/` in the writable folder.
Save Transfer is currently available on the desktop, Android, Switch and
New 3DS builds.
