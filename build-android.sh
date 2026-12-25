#!/usr/bin/env bash
# Build an FFSeraph APK for Android (G7) without Gradle: the NDK builds SDL2,
# SDL2_ttf and the game (libmain.so); javac and d8 compile SDL's Java
# activity; aapt2, zipalign and apksigner package and sign it.
# See docs/ANDROID_BUILD.md.
#
#   ANDROID_NDK=... ANDROID_SDK=... bash build-android.sh
#
# ANDROID_SDK needs platforms/android-34 and build-tools/34.0.0. The APK holds
# no game data: players copy FFSeraph-data (the launcher's "Export for
# device...") to Android/data/org.ffseraph.game/files/.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
ndk=${ANDROID_NDK:?Set ANDROID_NDK to an NDK r27 folder}
sdk=${ANDROID_SDK:?Set ANDROID_SDK to a folder with platforms/android-34 and build-tools/34.0.0}
abis=${ANDROID_ABIS:-arm64-v8a armeabi-v7a}
work=${WORK_DIR:-"$repo/build/android"}
jobs=${BUILD_JOBS:-4}
min_api=24
platform="$sdk/platforms/android-34/android.jar"
tools="$sdk/build-tools/34.0.0"
sdl_version=2.30.11
sdl_hash=8b8d4aef2038533da814965220f88f77d60dfa0f32685f80ead65e501337da7f
ttf_version=2.24.0
ttf_hash=0b2bf1e7b6568adbdbc9bb924643f79d9dedafe061fa1ed687d1d9ac4e453bfd
[[ -f "$platform" && -x "$tools/aapt2" ]] || { echo "ANDROID_SDK lacks android-34 or build-tools 34.0.0." >&2; exit 1; }
command -v javac >/dev/null || { echo "Install a JDK (17 or newer)." >&2; exit 1; }

mkdir -p -- "$work/sources"
work=$(cd -- "$work" && pwd)
fetch() { # name url sha256
    local file="$work/sources/$1"
    if [[ ! -f "$file" ]]; then curl -sSL --retry 3 -o "$file.part" "$2"; mv -f -- "$file.part" "$file"; fi
    echo "$3  $file" | sha256sum -c --quiet -
}
fetch "SDL2-$sdl_version.tar.gz" "https://github.com/libsdl-org/SDL/releases/download/release-$sdl_version/SDL2-$sdl_version.tar.gz" "$sdl_hash"
fetch "SDL2_ttf-$ttf_version.tar.gz" "https://github.com/libsdl-org/SDL_ttf/releases/download/release-$ttf_version/SDL2_ttf-$ttf_version.tar.gz" "$ttf_hash"
for archive in "SDL2-$sdl_version" "SDL2_ttf-$ttf_version"; do
    [[ -d "$work/sources/$archive" ]] || tar -xzf "$work/sources/$archive.tar.gz" -C "$work/sources"
done
sdl="$work/sources/SDL2-$sdl_version"

stage="$work/stage"
rm -rf -- "$stage"
mkdir -p -- "$stage/assets" "$stage/classes" "$stage/dex"
for abi in $abis; do
    build="$work/build-$abi"
    cmake -S "$repo/android" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="$abi" -DANDROID_PLATFORM="android-$min_api" -DANDROID_STL=c++_static \
        -DSDL2_SOURCE_DIR="$sdl" -DSDL2_TTF_SOURCE_DIR="$work/sources/SDL2_ttf-$ttf_version"
    cmake --build "$build" --target ffseraph_desktop SDL2 SDL2_ttf --parallel "$jobs"
    mkdir -p -- "$stage/apk/lib/$abi"
    for library in libSDL2.so libSDL2_ttf.so libmain.so; do
        found=$(find "$build" -name "$library" -type f | head -n 1)
        [[ -n "$found" ]] || { echo "No $library for $abi." >&2; exit 1; }
        "$ndk"/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip --strip-unneeded -o "$stage/apk/lib/$abi/$library" "$found"
    done
done

# SDL's Java activity plus FFSeraph's subclass.
mapfile -t java < <(find "$sdl/android-project/app/src/main/java" "$repo/android/java" -name '*.java')
javac -nowarn -encoding UTF-8 -source 1.8 -target 1.8 -bootclasspath "$platform:$tools/core-lambda-stubs.jar" -classpath "$platform" -d "$stage/classes" "${java[@]}" 2> >(grep -v "warning: \[options\]" >&2)
mapfile -t classes < <(find "$stage/classes" -name '*.class')
"$tools/d8" --release --min-api "$min_api" --lib "$platform" --output "$stage/dex" "${classes[@]}"

cp -- "$repo/third_party/pixelmplus/PixelMplus12-Regular.ttf" "$repo/third_party/pressstart2p/PressStart2P-Regular.ttf" "$repo/third_party/fusionpixel/FusionPixel12-Subset.ttf" "$stage/assets/"
mkdir -p "$stage/assets/licenses"
cp "$repo/LICENSE" "$repo/NOTICE.md" "$repo/third_party/pixelmplus/LICENSE_E" "$stage/assets/licenses/"
cp "$repo/third_party/pressstart2p/OFL.txt" "$stage/assets/licenses/PressStart2P-OFL.txt"
cp "$repo/third_party/fusionpixel/OFL.txt" "$stage/assets/licenses/FusionPixel-OFL.txt"
cp "$work/sources/SDL2-$sdl_version/LICENSE.txt" "$stage/assets/licenses/SDL.txt"
cp "$work/sources/SDL2_ttf-$ttf_version/LICENSE.txt" "$stage/assets/licenses/SDL_ttf.txt"
for file in stb_image.h stb_vorbis.c; do
    sed -n '/This software is available under 2 licenses/,$p' "$repo/third_party/stb/$file" > "$stage/assets/licenses/$file.txt"
done
"$tools/aapt2" link -o "$stage/base.apk" -I "$platform" --manifest "$repo/android/AndroidManifest.xml" \
    -A "$stage/assets" --min-sdk-version "$min_api" --target-sdk-version 34
cp -- "$stage/dex/classes.dex" "$stage/apk/"
(cd "$stage/apk" && python3 -c "
import sys,zipfile,os
with zipfile.ZipFile(sys.argv[1],'a',zipfile.ZIP_DEFLATED) as z:
    for root,_,files in os.walk('.'):
        for f in sorted(files):
            p=os.path.join(root,f)[2:]
            z.write(p,p)
" "$stage/base.apk")
"$tools/zipalign" -p -f 4 "$stage/base.apk" "$stage/aligned.apk"

# Signing: a local key kept outside the repository. ANDROID_KEYSTORE
# overrides it; the default is a per-machine debug key, fine for sideloading.
keystore=${ANDROID_KEYSTORE:-"$work/ffseraph-debug.keystore"}
if [[ ! -f "$keystore" ]]; then
    keytool -genkeypair -keystore "$keystore" -storepass android -keypass android -alias ffseraph \
        -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=FFSeraph debug" >/dev/null 2>&1
fi
"$tools/apksigner" sign --ks "$keystore" --ks-pass pass:"${ANDROID_KEYSTORE_PASS:-android}" \
    --ks-key-alias "${ANDROID_KEY_ALIAS:-ffseraph}" --out "$work/FFSeraph.apk" "$stage/aligned.apk"
"$tools/apksigner" verify "$work/FFSeraph.apk"
echo "Built $work/FFSeraph.apk"
