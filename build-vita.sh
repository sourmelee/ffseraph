#!/usr/bin/env bash
# Build the retail-data-free PS Vita homebrew package with VitaSDK.
set -euo pipefail

repo=${SERAPH_SOURCE_DIR:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)}
: "${VITASDK:?Run: eval \"\$(bash tools/fetch_console_sdk.sh vita build/sdk-vita)\"}"
export VITASDK PATH="$VITASDK/bin:$PATH"
export PKG_CONFIG_LIBDIR="$VITASDK/arm-vita-eabi/lib/pkgconfig:$VITASDK/arm-vita-eabi/share/pkgconfig"
unset PKG_CONFIG_SYSROOT_DIR
work=${WORK_DIR:-"$repo/build/vita-preview"}
mkdir -p "$work/dist"
work=$(cd "$work" && pwd)

# The prebuilt VitaSDK FreeType can open PixelMplus12 but report zero
# character maps in Vita3K. Compile the same upstream version with the
# player's toolchain. These TrueType fonts need no external codecs.
ft=VER-2-14-3
archive="$work/$ft.tar.gz"
digest=dc49de6b01a266eef4876a4dd34d9842c475d3e28ff2eff63bd2fb760ab56261
if [[ ! -f "$archive" ]]; then
    curl -fsSL --retry 2 --max-time 120 "https://github.com/freetype/freetype/archive/refs/tags/$ft.tar.gz" -o "$archive.part"
    printf '%s  %s\n' "$digest" "$archive.part" | sha256sum --check
    mv "$archive.part" "$archive"
fi
printf '%s  %s\n' "$digest" "$archive" | sha256sum --check
if [[ ! -d "$work/freetype-$ft" ]]; then tar -xzf "$archive" -C "$work"; fi
cmake -S "$work/freetype-$ft" -B "$work/ft-pinned-build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DBUILD_SHARED_LIBS=OFF \
    -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_ZLIB=ON
cmake --build "$work/ft-pinned-build" --parallel "${BUILD_JOBS:-4}"

cmake -S "$repo" -B "$work/player" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DFREETYPE_LIBRARY="$work/ft-pinned-build/libfreetype.a" -DFREETYPE_LIBRARY_RELEASE="$work/ft-pinned-build/libfreetype.a" \
    -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DPKG_CONFIG_ARGN=--static \
    '-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG' -DSERAPH_SDL_FRONTEND=ON \
    -DSERAPH_FORCE_NO_FLOCK=ON -DSERAPH_ORACLE_TESTS=OFF -DSERAPH_PLAYER_UPDATE=OFF
cmake --build "$work/player" --parallel "${BUILD_JOBS:-4}" --target ffseraph_desktop

version=$(sed -nE 's/^project\(FFSeraph VERSION ([0-9.]+) LANGUAGES CXX\)[[:space:]]*$/\1/p' "$repo/CMakeLists.txt")
IFS=. read -r major minor patch <<< "$version"
# System versions have two digits on each side: 0.3.9 becomes 03.09. It is
# above the 00.30 to 00.37 of the packages up to 0.3.7.
system_version=$(printf '%02d.%02d' "$((major * 10 + minor))" "$patch")

stage=$(mktemp -d "$work/stage.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
device="$stage/zip/FFSeraph-PSVita"
mkdir -p "$device/notices"
# vita-elf-create reads the stack size from the symbols, so strip afterwards.
vita-elf-create "$work/player/ffseraph_desktop" "$stage/FFSeraph.velf"
vita-make-fself -c -s "$stage/FFSeraph.velf" "$stage/eboot.bin"
# ATTRIBUTE2 12 asks for the extended 365 MiB application memory.
vita-mksfoex -s TITLE_ID=FFSE00001 -s "APP_VER=$system_version" -s "VERSION=$system_version" \
    -d ATTRIBUTE2=12 FFSeraph "$stage/param.sfo"
art="$repo/packaging/vita"
vita-pack-vpk -s "$stage/param.sfo" -b "$stage/eboot.bin" \
    -a "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf=PixelMplus12-Regular.ttf" \
    -a "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf=PressStart2P-Regular.ttf" \
    -a "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf=FusionPixel12-Subset.ttf" \
    -a "$art/icon0.png=sce_sys/icon0.png" \
    -a "$art/bg.png=sce_sys/livearea/contents/bg.png" \
    -a "$art/startup.png=sce_sys/livearea/contents/startup.png" \
    -a "$art/template.xml=sce_sys/livearea/contents/template.xml" \
    "$device/FFSeraph.vpk"
unzip -tq "$device/FFSeraph.vpk"

cp "$repo/LICENSE" "$repo/NOTICE.md" "$device/"
cp "$repo/docs/PLAYSTATION.md" "$device/README.md"
cp "$repo/third_party/pixelmplus/LICENSE_E" "$device/notices/PixelMplus.txt"
cp "$repo/third_party/pressstart2p/OFL.txt" "$device/notices/PressStart2P.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$device/notices/FusionPixel.txt"
cp "$VITASDK/arm-vita-eabi/share/licenses/SDL2/LICENSE.txt" "$device/notices/SDL2.txt"
cp "$VITASDK/arm-vita-eabi/share/licenses/SDL2_ttf/LICENSE.txt" "$device/notices/SDL2_ttf.txt"
cp "$art/FreeType.txt" "$device/notices/"
name="FFSeraph-v$version-PSVita-preview.zip"
rm -f -- "$work/dist/$name"
(cd "$stage/zip" && zip -qr "$work/dist/$name" FFSeraph-PSVita)
unzip -tq "$work/dist/$name"
