#!/usr/bin/env bash
# Package an already built ffseraph_desktop for a Linux device that runs it
# without the launcher (Raspberry Pi, R36S-class handhelds). Game data comes
# separately: the launcher's "Export for device..." writes FFSeraph-data/.
#
#   GAME=build/arm64/ffseraph_desktop SDL_LIB_DIR=path/to/sdl/libs \
#   ARCH=arm64 bash package-linux-device.sh
#
# SDL_LIB_DIR must hold libSDL2-2.0.so* and libSDL2_ttf-2.0.so* for ARCH
# (docs/LINUX_DEVICE_BUILD.md shows one way to get them). They are bundled
# in lib/, which the game finds through its $ORIGIN/lib run path.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
game=${GAME:?Set GAME to the built ffseraph_desktop}
sdl=${SDL_LIB_DIR:?Set SDL_LIB_DIR to the folder with the SDL2 and SDL2_ttf libraries}
arch=${ARCH:?Set ARCH, for example arm64}
output=${OUTPUT_DIR:-"$repo/build/FFSeraph-linux-$arch"}

if [[ -e "$output" ]]; then
    echo "$output already exists. Remove it or set OUTPUT_DIR." >&2
    exit 1
fi
find_library() {
    local name
    for name in "$1.so.0" "$1.so"; do
        if [[ -f "$sdl/$name" ]]; then echo "$sdl/$name"; return; fi
    done
    echo "No $1 in $sdl." >&2
    exit 1
}
sdl2=$(find_library libSDL2-2.0)
ttf=$(find_library libSDL2_ttf-2.0)

mkdir -p -- "$output/lib" "$output/Licenses"
install -m 644 -- "$repo/LICENSE" "$repo/NOTICE.md" "$output"
install -m 755 -- "$game" "$output/FFSeraphGame"
install -m 644 -- "$sdl2" "$output/lib/libSDL2-2.0.so.0"
install -m 644 -- "$ttf" "$output/lib/libSDL2_ttf-2.0.so.0"
install -m 644 -- "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$repo/CHANGELOG.md" "$output"
install -m 755 -- "$repo/packaging/linux-device/FFSeraph.sh" "$output"
install -m 644 -- "$repo/packaging/linux-device/README-DEVICE.txt" "$output"
install -m 644 -- "$repo/third_party/pixelmplus/LICENSE_E" "$output/Licenses/PixelMplus.txt"
install -m 644 -- "$repo/third_party/pressstart2p/OFL.txt" "$output/Licenses/PressStart2P.txt"
install -m 644 -- "$repo/third_party/fusionpixel/OFL.txt" "$output/Licenses/FusionPixel.txt"
for file in stb_image.h stb_vorbis.c; do
    sed -n '/This software is available under 2 licenses/,$p' "$repo/third_party/stb/$file" > "$output/Licenses/$file.txt"
done
if [[ -n "${SDL_LICENSE_DIR:-}" ]]; then
    cp -R -- "$SDL_LICENSE_DIR/." "$output/Licenses/"
else
    echo "Note: set SDL_LICENSE_DIR to include the SDL2 and SDL2_ttf licenses." >&2
fi
echo "Packaged $output. Copy it to the device, then put FFSeraph-data/ inside it."
