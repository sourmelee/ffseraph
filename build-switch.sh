#!/usr/bin/env bash
# Build the retail-data-free Switch preview with devkitPro's Switch SDK.
set -euo pipefail

repo=${SERAPH_SOURCE_DIR:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)}
: "${DEVKITPRO:?Set DEVKITPRO to a devkitA64 SDK with Switch SDL2 and SDL2_ttf}"
export DEVKITA64=${DEVKITA64:-"$DEVKITPRO/devkitA64"}
export PATH="$DEVKITA64/bin:$DEVKITPRO/tools/bin:$PATH"
work=${WORK_DIR:-"$repo/build/switch-preview"}
mkdir -p "$work"
work=$(cd "$work" && pwd)
port="$DEVKITPRO/portlibs/switch"

cmake -S "$repo" -B "$work/player" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/Switch.cmake" -DCMAKE_BUILD_TYPE=Release \
    '-DCMAKE_CXX_FLAGS_RELEASE=-g -O2 -DNDEBUG' -DSERAPH_SDL_FRONTEND=ON \
    -DSERAPH_FORCE_NO_FLOCK=ON -DSERAPH_ORACLE_TESTS=OFF \
    -DSDL2_DIR="$port/lib/cmake/SDL2" -DSDL2_ttf_DIR="$port/lib/cmake/SDL2_ttf"
cmake --build "$work/player" --parallel "${BUILD_JOBS:-4}" --target ffseraph_desktop

version=$(sed -nE 's/^project\(FFSeraph VERSION ([0-9.]+) LANGUAGES CXX\)[[:space:]]*$/\1/p' "$repo/CMakeLists.txt")
test -n "$version"
stage=$(mktemp -d "$work/stage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
device="$stage/switch/FFSeraph"
mkdir -p "$device/notices" "$work/dist"
nacptool --create FFSeraph FFSeraph "$version" "$stage/FFSeraph.nacp"
elf2nro "$work/player/ffseraph_desktop.elf" "$device/FFSeraph.nro" --nacp="$stage/FFSeraph.nacp"
python3 - "$device/FFSeraph.nro" <<'PY'
import struct
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
magic, _, size = struct.unpack_from("<4sII", data, 16)
if magic != b"NRO0" or size < 128 or size > len(data):
    raise SystemExit("Invalid Switch NRO header")
PY
cp "$repo/LICENSE" "$repo/NOTICE.md" "$device/"
cp "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$device/"
cp "$repo/third_party/pixelmplus/LICENSE_E" "$device/notices/PixelMplus.txt"
cp "$repo/third_party/pressstart2p/OFL.txt" "$device/notices/PressStart2P.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$device/notices/FusionPixel.txt"
curl -fsSL --retry 2 --max-time 30 \
    https://raw.githubusercontent.com/libsdl-org/SDL/release-2.32.10/LICENSE.txt \
    -o "$device/notices/SDL2.txt"
for library in switch-sdl2_ttf switch-freetype switch-zlib; do
    test -d "$port/licenses/$library"
    cp -R "$port/licenses/$library" "$device/notices/"
done
name="FFSeraph-v$version-Switch-preview.zip"
(cd "$stage" && zip -qr "$name" switch)
unzip -tq "$stage/$name"
install -m 644 "$stage/$name" "$work/dist/$name"
