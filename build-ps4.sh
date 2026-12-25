#!/usr/bin/env bash
# Build the retail-data-free PS4 homebrew package with the OpenOrbis SDK.
set -euo pipefail

repo=${SERAPH_SOURCE_DIR:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)}
hint='Run: eval "$(bash tools/fetch_console_sdk.sh ps4 build/sdk-ps4)"'
: "${OO_PS4_TOOLCHAIN:?$hint}" "${PS4_SDL_SOURCE:?$hint}" "${PS4_TTF_SOURCE:?$hint}" "${PS4_OPENSSL_LIB:?$hint}"
export OO_PS4_TOOLCHAIN OO_LLVM_BIN=${OO_LLVM_BIN:-/usr/lib/llvm-18/bin}
work=${WORK_DIR:-"$repo/build/ps4-preview"}
jobs=${BUILD_JOBS:-4}
port="$repo/ports/ps4"
mkdir -p "$work/dist"
work=$(cd "$work" && pwd)

# The PS4 drivers go into a fresh copy of the SDL release.
sdl="$work/sdl-source"
if [[ ! -f "$sdl/.prepared" || -n $(find "$port/sdl" -newer "$sdl/.prepared" -print -quit) ]]; then
    rm -rf -- "$sdl"
    cp -R "$PS4_SDL_SOURCE" "$sdl"
    patch -d "$sdl" -p1 --quiet < "$port/sdl/SDL2-2.32.10-ps4.patch"
    for part in video audio joystick; do
        mkdir "$sdl/src/$part/ps4"
        cp "$port/sdl/$part/"*.c "$sdl/src/$part/ps4/"
    done
    cp "$port/sdl/SDL_config_ps4.h" "$sdl/include/"
    touch "$sdl/.prepared"
fi

base=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$repo/cmake/ps4-openorbis.cmake")
cmake -S "$port" -B "$work/libraries" "${base[@]}" -DSDL_SOURCE="$sdl" -DTTF_SOURCE="$PS4_TTF_SOURCE"
cmake --build "$work/libraries" --parallel "$jobs" --target SDL2 SDL2_ttf
cmake -S "$repo" -B "$work/player" "${base[@]}" -DCMAKE_PROJECT_INCLUDE="$port/player.cmake" \
    -DPS4_LIBRARIES="$work/libraries" -DPS4_SDL="$sdl" -DPS4_TTF="$PS4_TTF_SOURCE" \
    '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' -DSERAPH_OPENORBIS=ON -DSERAPH_SDL_FRONTEND=ON \
    -DSERAPH_FORCE_NO_FLOCK=ON -DSERAPH_ORACLE_TESTS=OFF -DSERAPH_PLAYER_UPDATE=OFF
cmake --build "$work/player" --parallel "$jobs" --target ffseraph_desktop

version=$(sed -nE 's/^project\(FFSeraph VERSION ([0-9.]+) LANGUAGES CXX\)[[:space:]]*$/\1/p' "$repo/CMakeLists.txt")
IFS=. read -r major minor patch <<< "$version"
# System versions have two digits on each side: 0.3.10 becomes 03.10. It is
# above the 00.30 to 00.39 of the packages up to 0.3.9.
system_version=$(printf '%02d.%02d' "$((major * 10 + minor))" "$patch")
title=FFSE00001
content=IV0000-${title}_00-FFSERAPH00000000

stage=$(mktemp -d "$work/stage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
app="$stage/app"
device="$stage/zip/FFSeraph-PS4"
mkdir -p "$app/sce_sys/about" "$app/sce_module" "$device/notices"
"$OO_PS4_TOOLCHAIN/bin/linux/create-fself" -in "$work/player/ffseraph_desktop" -out "$stage/FFSeraph.oelf" \
    --eboot "$app/eboot.bin" --paid 0x3800000000000011
cp "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$app/"
cp "$port/../../packaging/ps4/icon0.png" "$app/sce_sys/"
# OpenOrbis's own open-source stubs. The system loads modules by these names.
cp "$OO_PS4_TOOLCHAIN/src/modules/"{libc,libSceFios2}.prx "$app/sce_module/"
cp "$OO_PS4_TOOLCHAIN/src/modules/right.sprx" "$app/sce_sys/about/"

package_tool() {
    DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 LD_LIBRARY_PATH="$PS4_OPENSSL_LIB" \
        "$OO_PS4_TOOLCHAIN/bin/linux/PkgTool.Core" "$@"
}
sfo="$app/sce_sys/param.sfo"
package_tool sfo_new "$sfo"
entry() { package_tool sfo_setentry "$sfo" "$1" --type "$2" --maxsize "$3" --value "$4"; }
entry APP_TYPE Integer 4 1
entry APP_VER Utf8 8 "$system_version"
entry ATTRIBUTE Integer 4 0
entry CATEGORY Utf8 4 gd
entry CONTENT_ID Utf8 48 "$content"
entry DOWNLOAD_DATA_SIZE Integer 4 0
entry SYSTEM_VER Integer 4 0
entry TITLE Utf8 128 FFSeraph
entry TITLE_ID Utf8 12 "$title"
entry VERSION Utf8 8 "$system_version"
(
    cd "$app"
    "$OO_PS4_TOOLCHAIN/bin/linux/create-gp4" -out project.gp4 --content-id="$content" --files \
        "eboot.bin PixelMplus12-Regular.ttf PressStart2P-Regular.ttf FusionPixel12-Subset.ttf sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx"
    package_tool pkg_build project.gp4 "$stage"
)
mv "$stage/$content.pkg" "$device/FFSeraph.pkg"
package_tool pkg_validate "$device/FFSeraph.pkg" | tee "$stage/validation.txt"
if ! grep -q '\[OK\]' "$stage/validation.txt" || grep -Eq '\[(ERROR|FAIL)' "$stage/validation.txt"; then
    echo "The PS4 package did not validate" >&2
    exit 1
fi

cp "$repo/LICENSE" "$repo/NOTICE.md" "$device/"
cp "$repo/docs/PLAYSTATION.md" "$device/README.md"
cp "$repo/third_party/pixelmplus/LICENSE_E" "$device/notices/PixelMplus.txt"
cp "$repo/third_party/pressstart2p/OFL.txt" "$device/notices/PressStart2P.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$device/notices/FusionPixel.txt"
cp "$sdl/LICENSE.txt" "$device/notices/SDL2.txt"
cp "$PS4_TTF_SOURCE/LICENSE.txt" "$device/notices/SDL2_ttf.txt"
cp "$PS4_TTF_SOURCE/external/freetype/docs/FTL.TXT" "$device/notices/FreeType.txt"
cp "$OO_PS4_TOOLCHAIN/LICENSE" "$device/notices/OpenOrbis.txt"
name="FFSeraph-v$version-PS4-preview.zip"
rm -f -- "$work/dist/$name"
(cd "$stage/zip" && zip -qr "$work/dist/$name" FFSeraph-PS4)
unzip -tq "$work/dist/$name"
