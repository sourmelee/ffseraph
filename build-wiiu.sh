#!/usr/bin/env bash
# Build the retail-data-free Wii U preview with devkitPro's Wii U SDK (wut).
set -euo pipefail

repo=${SERAPH_SOURCE_DIR:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)}
: "${DEVKITPRO:?Set DEVKITPRO to a devkitPPC SDK with wut and the Wii U SDL2 and SDL2_ttf}"
export DEVKITPPC=${DEVKITPPC:-"$DEVKITPRO/devkitPPC"}
export PATH="$DEVKITPPC/bin:$DEVKITPRO/tools/bin:$PATH"
work=${WORK_DIR:-"$repo/build/wiiu-preview"}
mkdir -p "$work"
work=$(cd "$work" && pwd)
port="$DEVKITPRO/portlibs/wiiu"

cmake -S "$repo" -B "$work/player" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/WiiU.cmake" -DCMAKE_BUILD_TYPE=Release \
    '-DCMAKE_CXX_FLAGS_RELEASE=-g -O2 -DNDEBUG' -DSERAPH_SDL_FRONTEND=ON \
    -DSERAPH_FORCE_NO_FLOCK=ON -DSERAPH_ORACLE_TESTS=OFF \
    -DSDL2_DIR="$port/lib/cmake/SDL2" -DSDL2_ttf_DIR="$port/lib/cmake/SDL2_ttf"
cmake --build "$work/player" --parallel "${BUILD_JOBS:-4}" --target ffseraph_desktop

version=$(sed -nE 's/^project\(FFSeraph VERSION ([0-9.]+) LANGUAGES CXX\)[[:space:]]*$/\1/p' "$repo/CMakeLists.txt")
test -n "$version"
stage=$(mktemp -d "$work/stage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
device="$stage/wiiu/apps/FFSeraph"
mkdir -p "$device/notices" "$work/dist" "$stage/content"
program="$work/player/ffseraph_desktop.elf"
# Crash reports count addresses from here (src/console_crash.cpp).
powerpc-eabi-nm "$program" | grep -i '^02000000 T ffseraphCodeStart$' > /dev/null
elf2rpl "$program" "$stage/FFSeraph.rpx"
python3 "$repo/tools/set_wiiu_stack.py" "$stage/FFSeraph.rpx" 0x200000
cp "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" \
    "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$stage/content/"
art="$repo/packaging/wiiu"
wuhbtool "$stage/FFSeraph.rpx" "$device/FFSeraph.wuhb" --content="$stage/content" \
    --name=FFSeraph --short-name=FFSeraph --author="FFSeraph contributors" \
    --icon="$art/icon.png" --tv-image="$art/tv.png" --drc-image="$art/gamepad.png"
python3 - "$device/FFSeraph.wuhb" <<'PY'
import sys
from pathlib import Path

if Path(sys.argv[1]).read_bytes()[:4] != b"WUHB":
    raise SystemExit("Invalid Wii U bundle header")
PY
cp "$repo/LICENSE" "$repo/NOTICE.md" "$device/"
cp "$repo/docs/WIIU.md" "$device/README.md"
cp "$repo/third_party/pixelmplus/LICENSE_E" "$device/notices/PixelMplus.txt"
cp "$repo/third_party/pressstart2p/OFL.txt" "$device/notices/PressStart2P.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$device/notices/FusionPixel.txt"
curl -fsSL --retry 2 --max-time 30 \
    https://raw.githubusercontent.com/libsdl-org/SDL/release-2.32.10/LICENSE.txt \
    -o "$device/notices/SDL2.txt"
curl -fsSL --retry 2 --max-time 30 \
    https://raw.githubusercontent.com/devkitPro/wut/v1.9.2/LICENSE.txt \
    -o "$device/notices/wut.txt"
cp "$repo/packaging/vita/FreeType.txt" "$device/notices/FreeType.txt"
curl -fsSL --retry 2 --max-time 30 \
    https://raw.githubusercontent.com/libsdl-org/SDL_ttf/release-2.20.2/LICENSE.txt \
    -o "$device/notices/SDL2_ttf.txt"
name="FFSeraph-v$version-Wii-U-preview.zip"
(cd "$stage" && zip -qr "$name" wiiu)
unzip -tq "$stage/$name"
install -m 644 "$stage/$name" "$work/dist/$name"
