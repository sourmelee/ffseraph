#!/usr/bin/env bash
# Cross-build the SDL game for 64-bit ARM Linux devices (Raspberry Pi,
# R36S-class handhelds) from any x86-64 or ARM64 Linux PC, then package it
# with package-linux-device.sh. See docs/LINUX_DEVICE_BUILD.md.
#
# The binary targets glibc 2.27 so it runs on older handheld firmware, links
# C++ statically (Zig's libc++), and uses the SDL2 / SDL2_ttf build from the
# pinned pysdl2-dll wheel (manylinux_2_28, with X11, Wayland and KMSDRM).
# Needs: python3 with pip, cmake, ninja, pkg-config and SDL2 + SDL2_ttf
# development headers on the build PC (any architecture).
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
python=${PYTHON:-python3}
work=${WORK_DIR:-"$repo/build/linux-device-arm64"}
jobs=${BUILD_JOBS:-4}
zig_version=0.17.1
sdl_wheel=pysdl2-dll==2.32.10
sdl_hash=sha256:248b1c6c6ba1f43e964f2f9bc723ee4ce39892aca840aee6de25da90c46f685d
target=aarch64-linux-gnu.2.27
rocknix=${ROCKNIX_R36S:-0}
cpu_flags=()
if [[ "$rocknix" == 1 ]]; then cpu_flags=(-mcpu=cortex_a35); fi

mkdir -p -- "$work"
work=$(cd -- "$work" && pwd)
deps="$work/deps"
mkdir -p -- "$deps/bin" "$deps/pc" "$deps/include" "$deps/wheel"

# Zig as the cross compiler (pip wheel, no system packages needed).
if [[ ! -x "$deps/zig/ziglang/zig" ]]; then
    "$python" -m pip install --quiet --disable-pip-version-check --target "$deps/zig" "ziglang==$zig_version"
fi
zig="$deps/zig/ziglang/zig"
for tool in cc c++; do
    printf '#!/bin/sh\nexec "%s" %s -target %s %s "$@"\n' "$zig" "$tool" "$target" "${cpu_flags[*]}" > "$deps/bin/zig-$tool"
done
for tool in ar ranlib; do printf '#!/bin/sh\nexec "%s" %s "$@"\n' "$zig" "$tool" > "$deps/bin/zig-$tool"; done
chmod +x "$deps"/bin/zig-*

# SDL runtime: the pinned aarch64 wheel, checked against its hash.
sdl="$deps/wheel/sdl2dll/dll"
if [[ ! -f "$sdl/libSDL2-2.0.so" ]]; then
    printf '%s --hash=%s\n' "$sdl_wheel" "$sdl_hash" > "$deps/sdl-requirements.txt"
    "$python" -m pip download --quiet --disable-pip-version-check --no-deps --only-binary=:all: \
        --platform manylinux_2_28_aarch64 --require-hashes -r "$deps/sdl-requirements.txt" -d "$deps/download"
    "$python" -m zipfile -e "$deps"/download/pysdl2_dll-*.whl "$deps/wheel"
fi
mkdir -p -- "$deps/lib"
ln -sf "$sdl/libSDL2-2.0.so" "$deps/lib/libSDL2.so"
ln -sf "$sdl/libSDL2_ttf-2.0.so" "$deps/lib/libSDL2_ttf.so"

# SDL headers from the build PC. Only the generated config is
# architecture-specific; drop its x86 intrinsics header so it suits ARM.
headers=${SDL_INCLUDE_DIR:-$(pkg-config --variable=includedir sdl2 2>/dev/null || echo /usr/include)/SDL2}
[[ -f "$headers/SDL.h" && -f "$headers/SDL_ttf.h" ]] ||
    { echo "Install SDL2 and SDL2_ttf development headers, or set SDL_INCLUDE_DIR." >&2; exit 1; }
config=$(find "$headers" /usr/include/*-linux-gnu/SDL2 -maxdepth 1 -name _real_SDL_config.h 2>/dev/null | head -n 1 || true)
rm -rf -- "$deps/include/SDL2"
cp -R -- "$headers" "$deps/include/SDL2"
if [[ -n "$config" ]]; then
    sed 's|^#define HAVE_IMMINTRIN_H 1|/* #undef HAVE_IMMINTRIN_H (ARM) */|' "$config" > "$deps/include/SDL2/_real_SDL_config.h"
fi
for module in sdl2:SDL2 SDL2_ttf:SDL2_ttf; do
    printf 'Name: %s\nDescription: pysdl2-dll aarch64\nVersion: 2\nLibs: -L%s -l%s\nCflags: -I%s -I%s/SDL2 -D_REENTRANT\n' \
        "${module%%:*}" "$deps/lib" "${module#*:}" "$deps/include" "$deps/include" > "$deps/pc/${module%%:*}.pc"
done
cat > "$deps/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER "$deps/bin/zig-cc")
set(CMAKE_CXX_COMPILER "$deps/bin/zig-c++")
set(CMAKE_AR "$deps/bin/zig-ar")
set(CMAKE_RANLIB "$deps/bin/zig-ranlib")
EOF

export PKG_CONFIG_LIBDIR="$deps/pc"
# CMake's Zig compiler wrapper does not supply Release flags by default.
# Set them explicitly so the ARM build has optimized code instead of Zig's
# unoptimized, instrumented defaults.
cmake -S "$repo" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' \
    -DCMAKE_TOOLCHAIN_FILE="$deps/toolchain.cmake" -DSERAPH_SDL_FRONTEND=ON -DSERAPH_ORACLE_TESTS=OFF \
    "-DSERAPH_ROCKNIX_R36S=$rocknix" \
    -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON '-DCMAKE_INSTALL_RPATH=$ORIGIN/lib' -DCMAKE_EXE_LINKER_FLAGS=-s
cmake --build "$work/build" --target ffseraph_desktop --parallel "$jobs"

rm -rf -- "$work/licenses" "$work/FFSeraph-linux-arm64"
mkdir -p -- "$work/licenses"
for library in SDL2 SDL2_ttf; do
    cp -R -- "$deps"/wheel/pysdl2_dll-*.dist-info/licenses/libs/"$library" "$work/licenses/$library"
done
GAME="$work/build/ffseraph_desktop" SDL_LIB_DIR="$sdl" ARCH=arm64 SDL_LICENSE_DIR="$work/licenses" \
    OUTPUT_DIR="$work/FFSeraph-linux-arm64" bash "$repo/package-linux-device.sh"
