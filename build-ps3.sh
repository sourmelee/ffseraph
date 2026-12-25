#!/usr/bin/env bash
# Build the retail-data-free PS3 homebrew package with ps3toolchain and PSL1GHT.
set -euo pipefail

repo=${SERAPH_SOURCE_DIR:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)}
hint='Run: eval "$(bash tools/fetch_console_sdk.sh ps3 build/sdk-ps3)"'
: "${PS3DEV:?$hint}" "${PS3_CXX_LIBRARY:?$hint}" "${PS3_SDL_SOURCE:?$hint}" "${PS3_TTF_SOURCE:?$hint}"
export PS3DEV PS3_CXX_LIBRARY PSL1GHT="$PS3DEV"
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
work=${WORK_DIR:-"$repo/build/ps3-preview"}
jobs=${BUILD_JOBS:-4}
port="$repo/ports/ps3"
mkdir -p "$work/dist"
work=$(cd "$work" && pwd)

# The PS3 drivers go into a fresh copy of the SDL release.
sdl="$work/sdl-source"
if [[ ! -f "$sdl/.prepared" || -n $(find "$port/sdl" -newer "$sdl/.prepared" -print -quit) ]]; then
    rm -rf -- "$sdl"
    cp -R "$PS3_SDL_SOURCE" "$sdl"
    patch -d "$sdl" -p1 --quiet < "$port/sdl/SDL2-2.32.10-ps3.patch"
    for part in audio joystick render thread video; do
        cp -R "$port/sdl/$part" "$sdl/src/$part/ps3"
    done
    cp "$port/sdl/SDL_config_ps3.h" "$sdl/include/"
    touch "$sdl/.prepared"
fi

base=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$repo/cmake/ps3-psl1ght.cmake")
cmake -S "$port" -B "$work/libraries" "${base[@]}" -DSDL_SOURCE="$sdl" -DTTF_SOURCE="$PS3_TTF_SOURCE"
cmake --build "$work/libraries" --parallel "$jobs" --target SDL2 SDL2_ttf
cmake -S "$repo" -B "$work/player" "${base[@]}" -DCMAKE_PROJECT_INCLUDE="$port/player.cmake" \
    -DPS3_LIBRARIES="$work/libraries" -DPS3_SDL="$sdl" -DPS3_TTF="$PS3_TTF_SOURCE" \
    '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' -DSERAPH_SDL_FRONTEND=ON \
    -DSERAPH_FORCE_NO_FLOCK=ON -DSERAPH_ORACLE_TESTS=OFF -DSERAPH_PLAYER_UPDATE=OFF
cmake --build "$work/player" --parallel "$jobs" --target ffseraph_desktop

version=$(sed -nE 's/^project\(FFSeraph VERSION ([0-9.]+) LANGUAGES CXX\)[[:space:]]*$/\1/p' "$repo/CMakeLists.txt")
IFS=. read -r major minor patch <<< "$version"
# System versions have two digits on each side: 0.3.10 becomes 03.10. It is
# above the 00.30 to 00.39 of the packages up to 0.3.9.
system_version=$(printf '%02d.%02d' "$((major * 10 + minor))" "$patch")
# The title ID is also in src/device_layout.h and packaging/ps3/PARAM.xml.
content=UP0001-FFSE00001_00-FFSERAPH00000000

stage=$(mktemp -d "$work/stage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
app="$stage/app"
device="$stage/zip/FFSeraph-PS3"
mkdir -p "$app/USRDIR" "$device/notices"
program="$stage/FFSeraph.elf"
ppu-strip "$work/player/ffseraph_desktop" -o "$program"
sprxlinker "$program"
make_self_npdrm "$program" "$app/USRDIR/EBOOT.BIN" "$content"
sed "s/@VERSION@/$system_version/" "$repo/packaging/ps3/PARAM.xml" > "$stage/PARAM.xml"
sfo --fromxml "$stage/PARAM.xml" "$app/PARAM.SFO"
cp "$repo/packaging/ps3/ICON0.PNG" "$app/"
cp "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$app/USRDIR/"
pkg --contentid "$content" "$app/" "$device/FFSeraph.pkg"
package_finalize "$device/FFSeraph.pkg"
python3 - "$device/FFSeraph.pkg" "$content" <<'PY'
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
if data[:4] != b"\x7fPKG" or data[0x30:0x54] != sys.argv[2].encode():
    raise SystemExit("Invalid PS3 package header")
PY

cp "$repo/LICENSE" "$repo/NOTICE.md" "$device/"
cp "$repo/docs/PLAYSTATION.md" "$device/README.md"
cp "$repo/third_party/pixelmplus/LICENSE_E" "$device/notices/PixelMplus.txt"
cp "$repo/third_party/pressstart2p/OFL.txt" "$device/notices/PressStart2P.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$device/notices/FusionPixel.txt"
cp "$sdl/LICENSE.txt" "$device/notices/SDL2.txt"
cp "$PS3_TTF_SOURCE/LICENSE.txt" "$device/notices/SDL2_ttf.txt"
cp "$PS3_TTF_SOURCE/external/freetype/docs/FTL.TXT" "$device/notices/FreeType.txt"
cp "$PS3DEV/PSL1GHT-LICENSE.txt" "$device/notices/PSL1GHT.txt"
name="FFSeraph-v$version-PS3-preview.zip"
rm -f -- "$work/dist/$name"
(cd "$stage/zip" && zip -qr "$work/dist/$name" FFSeraph-PS3)
unzip -tq "$work/dist/$name"
