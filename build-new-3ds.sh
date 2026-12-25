#!/usr/bin/env bash
# Build a local 3DSX and package the player without game data.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
work=${WORK_DIR:-"$repo/build/new-3ds"}
mkdir -p "$work"
work=$(cd -- "$work" && pwd)
: "${DEVKITPRO:?Set DEVKITPRO to a devkitARM SDK with 3ds-dev and 3ds-freetype}"
export DEVKITARM=${DEVKITARM:-"$DEVKITPRO/devkitARM"}
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
port="$DEVKITPRO/portlibs/3ds"
toolchain="$DEVKITPRO/cmake/3DS.cmake"
prefix=${SDL_PREFIX:-"$work/sdl"}
sources=${SDL_SOURCE_CACHE:-"$work/sources"}
player=${BUILD_DIR:-"$work/build"}
jobs=${BUILD_JOBS:-4}

fetch() {
    local name=$1 version=$2 digest=$3 archive
    archive="$sources/$name-$version.tar.gz"
    if [[ ! -f "$archive" ]]; then
        curl -fsSL --retry 2 --max-time 120 \
            "https://codeload.github.com/libsdl-org/$name/tar.gz/refs/tags/release-$version" -o "$archive.part"
        printf '%s  %s\n' "$digest" "$archive.part" | sha256sum --check
        mv "$archive.part" "$archive"
    fi
    printf '%s  %s\n' "$digest" "$archive" | sha256sum --check
    if [[ ! -d "$sources/$name-release-$version" ]]; then
        tar -xzf "$archive" -C "$sources"
    fi
}

mkdir -p "$sources"
fetch SDL 2.32.10 03f9d7c191a837525c9cda6406af2f2e48be02b5e7eb03d949cc9f1e9ca41c8b
fetch SDL_ttf 2.24.0 2c45241a56203a59d66ec6b4eae9457e5675fc609376566a257391fd29d341a2
sdl="$sources/SDL-release-2.32.10"
ttf="$sources/SDL_ttf-release-2.24.0"
freetype=(-DFREETYPE_LIBRARY="$port/lib/libfreetype.a" -DFREETYPE_INCLUDE_DIRS="$port/include/freetype2")
base=(-G Ninja -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DCMAKE_BUILD_TYPE=Release)

if [[ -z "${SDL_PREFIX:-}" ]]; then
    cmake -S "$sdl" -B "$work/sdl-build" "${base[@]}" -DCMAKE_INSTALL_PREFIX="$prefix" \
        -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL_TESTS=OFF -DSDL_DISABLE_INSTALL=OFF
    cmake --build "$work/sdl-build" --parallel "$jobs" --target install
    cmake -S "$ttf" -B "$work/ttf-build" "${base[@]}" "${freetype[@]}" -DCMAKE_INSTALL_PREFIX="$prefix" \
        -DSDL2_DIR="$prefix/lib/cmake/SDL2" -DBUILD_SHARED_LIBS=OFF -DSDL2TTF_VENDORED=OFF \
        -DSDL2TTF_HARFBUZZ=OFF -DSDL2TTF_SAMPLES=OFF
    cmake --build "$work/ttf-build" --parallel "$jobs" --target install
fi

cmake -S "$repo" -B "$player" "${base[@]}" "${freetype[@]}" \
    '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' -DSERAPH_SDL_FRONTEND=ON \
    -DSERAPH_FORCE_NO_FLOCK=ON -DSERAPH_ORACLE_TESTS=OFF \
    -DSDL2_DIR="$prefix/lib/cmake/SDL2" -DSDL2_ttf_DIR="$prefix/lib/cmake/SDL2_ttf"
cmake --build "$player" --parallel "$jobs" --target ffseraph_desktop_3dsx

stage=$(mktemp -d "$work/stage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
device="$stage/3ds/FFSeraph"
mkdir -p "$device/notices" "$work/dist"
cp "$player/FFSeraph.3dsx" "$device/"
cp "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$device/"
cp "$repo/third_party/pixelmplus/LICENSE_E" "$device/notices/PixelMplus.txt"
cp "$repo/third_party/pressstart2p/OFL.txt" "$device/notices/PressStart2P.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$device/notices/FusionPixel.txt"
cp "$sdl/LICENSE.txt" "$device/notices/SDL2.txt"
cp "$ttf/LICENSE.txt" "$device/notices/SDL2_ttf.txt"
cp "$repo/LICENSE" "$repo/NOTICE.md" "$device/"
cp "$repo/docs/NINTENDO_3DS.md" "$device/README.md"
for path in "$port/licenses/3ds-freetype/FTL.TXT" "$port/licenses/3ds-freetype/LICENSE.TXT"; do
    if [[ -f "$path" ]]; then cp "$path" "$device/notices/FreeType-$(basename "$path")"; fi
done

python3 - "$device/FFSeraph.3dsx" <<'PY'
from pathlib import Path
import struct
import sys

data = Path(sys.argv[1]).read_bytes()
magic, hdr, reloc, version, flags, code, rodata, rwdata, bss = struct.unpack_from("<4sHHIIIIII", data)
assert magic == b"3DSX" and hdr >= 32 and reloc >= 8 and code > 0 and bss <= rwdata
assert len(data) >= hdr + 3 * reloc + code + rodata + rwdata - bss
print(f"3DSX verified, {len(data):,} bytes")
PY
name=FFSeraph-New-3DS-preview.zip
(cd "$stage" && zip -qr "$name" 3ds)
unzip -tq "$stage/$name"
install -m 644 "$stage/$name" "$work/dist/$name"
cp "$device/FFSeraph.3dsx" "$work/dist/FFSeraph.3dsx"
(cd "$work/dist" && sha256sum "$name" FFSeraph.3dsx > SHA256SUMS.txt)
printf 'New 3DS preview in %s\n' "$work/dist"
