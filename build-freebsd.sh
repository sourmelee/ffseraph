#!/usr/bin/env bash
# Cross-build the SDL game for FreeBSD from any x86-64 or ARM64 Linux PC and
# package it. See docs/FREEBSD.md.
#
#   bash build-freebsd.sh x86_64|arm64|x86
#
# Zig supplies the compiler, the C++ library (linked statically) and FreeBSD
# 14.0's C library symbols, so nothing is downloaded from FreeBSD. SDL2 and
# SDL2_ttf come from the player's FreeBSD packages at run time; here the game
# is linked against empty stand-ins with the same names.
# Needs: python3 with pip, cmake, ninja, pkg-config, and SDL2 + SDL2_ttf
# development headers on the build PC (any architecture).
# EXTRA_TARGETS names further CMake targets to build, for example tests.
set -euo pipefail

arch=${1:?Name the processor: x86_64, arm64 or x86}
case "$arch" in
    x86_64) cpu=x86_64; processor=amd64 ;;
    arm64) cpu=aarch64; processor=aarch64 ;;
    x86) cpu=x86; processor=i386 ;;
    *) echo "Unknown processor $arch. Use x86_64, arm64 or x86." >&2; exit 1 ;;
esac
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
python=${PYTHON:-python3}
work=${WORK_DIR:-"$repo/build/freebsd-$arch"}
jobs=${BUILD_JOBS:-4}
zig_version=0.17.1
target=$cpu-freebsd.14.0

mkdir -p -- "$work"
work=$(cd -- "$work" && pwd)
deps="$work/deps"
mkdir -p -- "$deps/bin" "$deps/pc" "$deps/include" "$deps/lib"

if [[ -n "${ZIG:-}" ]]; then
    zig=$ZIG
else
    zig="$deps/zig/ziglang/zig"
    [[ -x "$zig" ]] ||
        "$python" -m pip install --quiet --disable-pip-version-check --target "$deps/zig" "ziglang==$zig_version"
fi
for tool in cc c++; do
    printf '#!/bin/sh\nexec "%s" %s -target %s "$@"\n' "$zig" "$tool" "$target" > "$deps/bin/zig-$tool"
done
for tool in ar ranlib; do printf '#!/bin/sh\nexec "%s" %s "$@"\n' "$zig" "$tool" > "$deps/bin/zig-$tool"; done
chmod +x "$deps"/bin/zig-*

# SDL headers from the build PC. The x86 intrinsics header in the generated
# config does not suit every target.
headers=${SDL_INCLUDE_DIR:-$(pkg-config --variable=includedir sdl2 2>/dev/null || echo /usr/include)/SDL2}
[[ -f "$headers/SDL.h" && -f "$headers/SDL_ttf.h" ]] ||
    { echo "Install SDL2 and SDL2_ttf development headers, or set SDL_INCLUDE_DIR." >&2; exit 1; }
config=$(find "$headers" /usr/include/*-linux-gnu/SDL2 -maxdepth 1 -name _real_SDL_config.h 2>/dev/null | head -n 1 || true)
rm -rf -- "$deps/include/SDL2"
cp -R -- "$headers" "$deps/include/SDL2"
if [[ -n "$config" ]]; then
    sed 's|^#define HAVE_IMMINTRIN_H 1|/* #undef HAVE_IMMINTRIN_H */|' "$config" > "$deps/include/SDL2/_real_SDL_config.h"
fi

# The stand-in libraries: every function the headers declare, no code.
stand_in() { # module, function prefix, headers
    local module=$1 prefix=$2
    shift 2
    # Some declarations break the line after SDLCALL or the name.
    cat -- "$@" | tr '\n' ' ' | grep -oE "SDLCALL[[:space:]]+${prefix}_[A-Za-z0-9_]+" |
        grep -oE "${prefix}_[A-Za-z0-9_]+" | sort -u | sed 's/.*/void &(void){}/' > "$deps/$module.c"
    [[ -s "$deps/$module.c" ]] || { echo "No $prefix functions in the SDL headers." >&2; exit 1; }
    "$deps/bin/zig-cc" -shared -fPIC -fno-builtin -w -Wl,-soname,"lib$module-2.0.so.0" -o "$deps/lib/lib$module.so" "$deps/$module.c"
}
ttf_header="$deps/include/SDL2/SDL_ttf.h"
mapfile -t sdl_headers < <(find "$deps/include/SDL2" -name 'SDL*.h' ! -name 'SDL_ttf.h' ! -name 'SDL_image.h' ! -name 'SDL_mixer.h' ! -name 'SDL_net.h')
stand_in SDL2 SDL "${sdl_headers[@]}"
stand_in SDL2_ttf TTF "$ttf_header"
for module in sdl2:SDL2 SDL2_ttf:SDL2_ttf; do
    printf 'Name: %s\nDescription: FreeBSD package stand-in\nVersion: 2\nLibs: -L%s -l%s\nCflags: -I%s -I%s/SDL2 -D_REENTRANT\n' \
        "${module%%:*}" "$deps/lib" "${module#*:}" "$deps/include" "$deps/include" > "$deps/pc/${module%%:*}.pc"
done
cat > "$deps/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_VERSION 14.0)
set(CMAKE_SYSTEM_PROCESSOR $processor)
set(CMAKE_C_COMPILER "$deps/bin/zig-cc")
set(CMAKE_CXX_COMPILER "$deps/bin/zig-c++")
set(CMAKE_AR "$deps/bin/zig-ar")
set(CMAKE_RANLIB "$deps/bin/zig-ranlib")
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(CMAKE_FIND_ROOT_PATH "$deps")
EOF

export PKG_CONFIG_LIBDIR="$deps/pc"
cmake -S "$repo" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' '-DCMAKE_C_FLAGS_RELEASE=-O2 -DNDEBUG' \
    -DCMAKE_TOOLCHAIN_FILE="$deps/toolchain.cmake" -DSERAPH_SDL_FRONTEND=ON -DSERAPH_ORACLE_TESTS=OFF \
    -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON -DCMAKE_INSTALL_RPATH=/usr/local/lib -DCMAKE_EXE_LINKER_FLAGS=-s
# shellcheck disable=SC2086 # a list of target names
cmake --build "$work/build" --parallel "$jobs" --target ffseraph_desktop ${EXTRA_TARGETS:-}

output="$work/FFSeraph-freebsd-$arch"
rm -rf -- "$output"
mkdir -p -- "$output/Licenses"
install -m 755 -- "$work/build/ffseraph_desktop" "$output/FFSeraphGame"
install -m 755 -- "$repo/packaging/linux-device/FFSeraph.sh" "$output"
install -m 644 -- "$repo/packaging/freebsd/README-FREEBSD.txt" "$repo/LICENSE" "$repo/NOTICE.md" "$repo/CHANGELOG.md" \
    "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$output"
install -m 644 -- "$repo/third_party/pixelmplus/LICENSE_E" "$output/Licenses/PixelMplus.txt"
install -m 644 -- "$repo/third_party/pressstart2p/OFL.txt" "$output/Licenses/PressStart2P.txt"
install -m 644 -- "$repo/third_party/fusionpixel/OFL.txt" "$output/Licenses/FusionPixel.txt"
for file in stb_image.h stb_vorbis.c; do
    sed -n '/This software is available under 2 licenses/,$p' "$repo/third_party/stb/$file" > "$output/Licenses/$file.txt"
done
echo "Packaged $output"
