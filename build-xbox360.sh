#!/usr/bin/env bash
# Build the retail-data-free Xbox 360 homebrew preview with the open xsdk.
set -euo pipefail

repo=${SERAPH_SOURCE_DIR:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)}
hint='Run: eval "$(bash tools/fetch_console_sdk.sh xbox360 build/sdk-xbox360)"'
: "${XSDK_FOLDER:?$hint}" "${XSDK_TOOLCHAIN:?$hint}" "${XBOX360_SDL_SOURCE:?$hint}" "${XBOX360_TTF_SOURCE:?$hint}"
work=${WORK_DIR:-"$repo/build/xbox360-preview"}
jobs=${BUILD_JOBS:-4}
port="$repo/ports/xbox360"
mkdir -p "$work/dist"
work=$(cd "$work" && pwd)

# The Xbox 360 drivers go into a fresh copy of the SDL release.
sdl="$work/sdl-source"
if [[ ! -f "$sdl/.prepared" || -n $(find "$port/sdl" -newer "$sdl/.prepared" -print -quit) ]]; then
    rm -rf -- "$sdl"
    cp -R "$XBOX360_SDL_SOURCE" "$sdl"
    patch -d "$sdl" -p1 --quiet < "$port/sdl/SDL2-2.32.10-xbox360.patch"
    for part in audio joystick render video; do
        cp -R "$port/sdl/$part" "$sdl/src/$part/xbox360"
    done
    cp "$port/sdl/SDL_config_xbox360.h" "$sdl/include/"
    touch "$sdl/.prepared"
fi

base=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$XSDK_FOLDER/cmake/xsdk.cmake"
    -DXSDK_TOOLCHAIN="$XSDK_TOOLCHAIN")
cmake -S "$port" -B "$work/libraries" "${base[@]}" -DSDL_SOURCE="$sdl" -DTTF_SOURCE="$XBOX360_TTF_SOURCE"
cmake --build "$work/libraries" --parallel "$jobs" --target SDL2 SDL2_ttf
cmake -S "$repo" -B "$work/player" "${base[@]}" -DCMAKE_PROJECT_INCLUDE="$port/player.cmake" \
    -DXBOX360_LIBRARIES="$work/libraries" -DXBOX360_SDL="$sdl" -DXBOX360_TTF="$XBOX360_TTF_SOURCE" \
    '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' -DSERAPH_SDL_FRONTEND=ON \
    -DSERAPH_FORCE_NO_FLOCK=ON -DSERAPH_ORACLE_TESTS=OFF -DSERAPH_PLAYER_UPDATE=OFF
cmake --build "$work/player" --parallel "$jobs" --target ffseraph_desktop

version=$(sed -nE 's/^project\(FFSeraph VERSION ([0-9.]+) LANGUAGES CXX\)[[:space:]]*$/\1/p' "$repo/CMakeLists.txt")
test -n "$version"
stage=$(mktemp -d "$work/stage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
device="$stage/FFSeraph"
mkdir -p "$device/notices"
# Dashboards such as Aurora look for default.xex.
cp "$work/player/ffseraph_desktop.xex" "$device/default.xex"
python3 - "$device/default.xex" <<'PY'
import sys
from pathlib import Path

if Path(sys.argv[1]).read_bytes()[:4] != b"XEX2":
    raise SystemExit("Invalid Xbox 360 executable header")
PY
cp "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$device/"
cp "$repo/LICENSE" "$repo/NOTICE.md" "$device/"
cp "$repo/docs/XBOX_360.md" "$device/README.md"
cp "$repo/third_party/pixelmplus/LICENSE_E" "$device/notices/PixelMplus.txt"
cp "$repo/third_party/pressstart2p/OFL.txt" "$device/notices/PressStart2P.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$device/notices/FusionPixel.txt"
cp "$sdl/LICENSE.txt" "$device/notices/SDL2.txt"
cp "$XBOX360_TTF_SOURCE/LICENSE.txt" "$device/notices/SDL2_ttf.txt"
cp "$XBOX360_TTF_SOURCE/external/freetype/docs/FTL.TXT" "$device/notices/FreeType.txt"
cp "$XSDK_FOLDER/LICENSE" "$device/notices/xsdk.txt"
cp "$XSDK_FOLDER/THIRD_PARTY_NOTICES.md" "$device/notices/xsdk-third-party.md"
name="FFSeraph-v$version-Xbox-360-preview.zip"
rm -f -- "$work/dist/$name"
(cd "$stage" && zip -qr "$work/dist/$name" FFSeraph)
unzip -tq "$work/dist/$name"
