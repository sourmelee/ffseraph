#!/usr/bin/env bash
# Build the SDL game frontend natively on macOS (Intel or Apple silicon).
# Needs Xcode Command Line Tools and Homebrew. Written for the bash 3.2
# that ships with macOS. See docs/MACOS_BUILD.md.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
build=${BUILD_DIR:-"$repo/build/macos"}
jobs=${BUILD_JOBS:-2}            # 4 GB Macs: keep this at 2
targets=${TARGETS:-ffseraph_desktop}

[[ "$(uname -s)" == Darwin ]] || { echo "This script is for macOS." >&2; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Install the Command Line Tools: xcode-select --install" >&2; exit 1; }
if [[ "${VENDORED_SDL:-0}" == 1 ]]; then
    # Avoid building Homebrew's entire font stack from source on Intel.
    mkdir -p "$build/deps"
    fetch() {
        local archive="$build/deps/$2.tar.gz"
        curl -fsSL --retry 3 "https://github.com/libsdl-org/$1/releases/download/release-$3/$2.tar.gz" -o "$archive"
        echo "$4  $archive" | shasum -a 256 -c -
        tar -xzf "$archive" -C "$build/deps"
    }
    fetch SDL SDL2-2.30.11 2.30.11 8b8d4aef2038533da814965220f88f77d60dfa0f32685f80ead65e501337da7f
    fetch SDL_ttf SDL2_ttf-2.24.0 2.24.0 0b2bf1e7b6568adbdbc9bb924643f79d9dedafe061fa1ed687d1d9ac4e453bfd
    configure=(-S "$repo/android" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release
        "-DSDL2_SOURCE_DIR=$build/deps/SDL2-2.30.11" "-DSDL2_TTF_SOURCE_DIR=$build/deps/SDL2_ttf-2.24.0"
        '-DCMAKE_BUILD_RPATH=@executable_path/../Frameworks' -DSDL2_DISABLE_INSTALL=ON)
    binary="$build/ffseraph/ffseraph_desktop"
else
command -v brew >/dev/null 2>&1 || { echo "Install Homebrew from https://brew.sh first." >&2; exit 1; }
missing=""
for formula in cmake ninja pkg-config sdl2 sdl2_ttf; do
    brew list --versions "$formula" >/dev/null 2>&1 || missing="$missing $formula"
done
if [[ -n "$missing" ]]; then echo "Missing Homebrew packages. Run: brew install$missing" >&2; exit 1; fi

configure=(-S "$repo" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DSERAPH_SDL_FRONTEND=ON
    "-DSERAPH_ORACLE_TESTS=${ORACLE_TESTS:-OFF}")
binary="$build/ffseraph_desktop"
fi
if [[ -n "${ASSETS:-}" ]]; then configure+=("-DSERAPH_ANDROID_ASSETS=$ASSETS"); fi
cmake "${configure[@]}"
# shellcheck disable=SC2086
cmake --build "$build" --target $targets --parallel "$jobs"
echo "Built $binary"

# BUNDLE=1: package FFSeraph.app (the launcher, with the game, converter,
# font and SDL libraries inside). Data and saves live in
# ~/Library/Application Support/FFSeraph. Needs Python 3.11+ with Tk,
# Pillow, NumPy and PyInstaller 6.16.0, the FFOracle checkout (FFORACLE_ROOT,
# default ../FFOracle) and `brew install dylibbundler`.
[[ "${BUNDLE:-0}" == 1 ]] || exit 0
python=${PYTHON:-python3}
oracle=${FFORACLE_ROOT:-"$repo/../FFOracle"}
# The checkout was named Python before 2026-12-22.
[[ -d "$oracle" || -n "${FFORACLE_ROOT:-}" || ! -d "$repo/../Python/ffd" ]] || oracle="$repo/../Python"
output=${OUTPUT_DIR:-"$repo/build/macos-app"}
"$python" -c 'import sys, tkinter, PIL, numpy, PyInstaller; sys.exit(not (sys.version_info >= (3, 11) and PyInstaller.__version__ == "6.16.0"))' ||
    { echo "Use Python 3.11 or newer with Tk, Pillow, NumPy, and PyInstaller 6.16.0." >&2; exit 1; }
if [[ "${VENDORED_SDL:-0}" != 1 ]]; then
    command -v dylibbundler >/dev/null 2>&1 || { echo "Run: brew install dylibbundler" >&2; exit 1; }
fi
recipe="$repo/launcher/recipe-source.json"
pin=$("$python" -c 'import json, sys; print(json.load(open(sys.argv[1]))["commit"])' "$recipe")
work=$(mktemp -d "${TMPDIR:-/tmp}/ffseraph-mac-package.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/oracle" "$work/dist"
git -C "$oracle" archive "$pin" ffd data | tar -x -C "$work/oracle"

shared=(--noconfirm --distpath "$work/dist" --workpath "$work/build" --specpath "$work")
"$python" -m PyInstaller "${shared[@]}" --onefile --windowed --name FFSeraph \
    --osx-bundle-identifier org.ffseraph.launcher "$repo/launcher/ffseraph_launcher.py"
"$python" -m PyInstaller "${shared[@]}" --onefile --name FFOracleConverter --paths "$work/oracle" --collect-all PIL \
    --add-data "$recipe:." --add-data "$work/oracle/data:data" \
    --add-data "$work/oracle/ffd/sprites/mappings:ffd/sprites/mappings" "$repo/launcher/asset_converter.py"

app="$work/dist/FFSeraph.app"
macos="$app/Contents/MacOS"
install -m 755 "$binary" "$macos/FFSeraphGame"
install -m 755 "$work/dist/FFOracleConverter" "$macos/FFOracleConverter"
# SDL_GetBasePath() is Contents/Resources inside a bundle: the font goes there.
install -m 644 "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$app/Contents/Resources/"
mkdir -p "$app/Contents/Frameworks"
# SDL2, SDL2_ttf and what they pull in (FreeType, HarfBuzz, ...) move into
# the bundle and the game is pointed at them.
if [[ "${VENDORED_SDL:-0}" == 1 ]]; then
    for lib in SDL2 SDL2_ttf; do
        source=$(find "$build/$lib" -name "lib$lib*.dylib" -type f | head -1)
        name=$(otool -D "$source" | tail -1)
        [[ "$name" == @rpath/* ]] || { echo "Unexpected library id $name"; exit 1; }
        install -m 755 "$source" "$app/Contents/Frameworks/${name##*/}"
    done
    for file in "$macos/FFSeraphGame" "$app"/Contents/Frameworks/*.dylib; do
        for path in "$build/SDL2" "$build/SDL2_ttf"; do
            if otool -l "$file" | grep -F "path $path (" >/dev/null; then
                install_name_tool -delete_rpath "$path" "$file"
            fi
        done
        codesign --force --sign - "$file"
    done
else
    dylibbundler -od -b -x "$macos/FFSeraphGame" -d "$app/Contents/Frameworks" -p "@executable_path/../Frameworks/" >/dev/null
fi
mkdir -p "$app/Contents/Resources/Licenses"
install -m 644 "$repo/LICENSE" "$repo/NOTICE.md" "$app/Contents/Resources/"
for file in stb_image.h stb_vorbis.c; do
    sed -n '/This software is available under 2 licenses/,$p' "$repo/third_party/stb/$file" > "$app/Contents/Resources/Licenses/$file.txt"
done
if [[ "${VENDORED_SDL:-0}" == 1 ]]; then
    cp "$build/deps/SDL2-2.30.11/LICENSE.txt" "$app/Contents/Resources/Licenses/SDL.txt"
    cp "$build/deps/SDL2_ttf-2.24.0/LICENSE.txt" "$app/Contents/Resources/Licenses/SDL_ttf.txt"
    cp "$build/deps/SDL2_ttf-2.24.0/external/freetype/docs/FTL.TXT" "$app/Contents/Resources/Licenses/FreeType.txt"
else
for lib in sdl2 sdl2_ttf freetype harfbuzz; do
    prefix=$(brew --prefix "$lib")
    for notice in "$prefix"/LICENSE* "$prefix"/COPYING*; do
        if [[ -f "$notice" ]]; then cp "$notice" "$app/Contents/Resources/Licenses/$lib-$(basename "$notice")"; fi
    done
done
fi
install -m 644 "$repo/third_party/pixelmplus/LICENSE_E" "$app/Contents/Resources/Licenses/PixelMplus.txt"
install -m 644 "$repo/third_party/pressstart2p/OFL.txt" "$app/Contents/Resources/Licenses/PressStart2P.txt"
install -m 644 "$repo/third_party/fusionpixel/OFL.txt" "$app/Contents/Resources/Licenses/FusionPixel.txt"
install -m 644 "$repo/README.md" "$repo/CHANGELOG.md" "$app/Contents/Resources/"
plutil -insert NSLocalNetworkUsageDescription -string \
    "Find FFSeraph devices on your network when you choose Save Transfer." "$app/Contents/Info.plist"
# Ad-hoc signature: required on Apple silicon, keeps Gatekeeper's checks
# consistent on Intel. Not notarized: first open needs right-click > Open.
mkdir -p "$output"
if [[ -e "$output/FFSeraph.app" ]]; then
    echo "Choose a fresh OUTPUT_DIR for this bundle." >&2
    exit 1
fi
ditto "$app" "$output/FFSeraph.app"
codesign --force --deep --sign - "$output/FFSeraph.app"
codesign --verify --deep --strict --verbose=3 "$output/FFSeraph.app"
echo "Packaged $output/FFSeraph.app"
