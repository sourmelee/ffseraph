# FFSeraph on FreeBSD

Three packages, `FreeBSD-x86_64`, `FreeBSD-arm64` and `FreeBSD-x86`, hold the
game without the launcher. The x86 package is for FreeBSD 14; FreeBSD 15 has
no 32-bit x86 release.

## Play

1. `pkg install sdl2 sdl2_ttf curl` (curl is only for the built-in updates).
2. Unpack the download and copy the `FFSeraph-data` folder from the
   launcher's **Export for device…** into it.
3. Run `./FFSeraph.sh` in a graphical session.

Saves and settings stay in `saves/` beside the game, and Save Transfer works
as on every other platform.

## Build

On an x86-64 or ARM64 Linux PC with python3 (pip), CMake, Ninja, pkg-config
and the SDL2 and SDL2_ttf development headers:

~~~sh
bash build-freebsd.sh x86_64   # or arm64, or x86
~~~

The result is `build/freebsd-ARCH/FFSeraph-freebsd-ARCH/`. The script uses
Zig 0.17.1 from PyPI, which brings the compiler, the C++ library (linked
statically) and the symbols of FreeBSD 14.0's C library, so nothing comes from
FreeBSD's servers. The game is linked against empty stand-ins for SDL2 and
SDL2_ttf and loads the player's packages from `/usr/local/lib`.

On FreeBSD itself the ordinary CMake build should work with the `sdl2`,
`sdl2_ttf`, `cmake`, `ninja` and `pkgconf` packages; it has not been tried.

## Check

**FreeBSD packages** (`release-freebsd.yml`) builds all three. Run by hand it
also starts official FreeBSD images in QEMU, installs SDL2 from FreeBSD's
packages, and runs the version, device, save, updater, Save Transfer and menu
layout checks with `tools/check_freebsd_vm.sh`:

~~~sh
gh workflow run release-freebsd.yml --repo sourmelee/ffseraph --ref main -f ref=main
~~~

Releases only use the build part, so FreeBSD's servers cannot hold one up.
These checks run without a screen, sound or game data. Playing on a FreeBSD
desktop has not been tested yet.
