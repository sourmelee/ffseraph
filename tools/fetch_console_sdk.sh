#!/usr/bin/env bash
# Download the pinned open-source SDK for the PS3, PS4, PS Vita or Xbox 360 build.
set -euo pipefail

target=${1:-}
folder=${2:-}
if [[ ! "$target" =~ ^(ps3|ps4|vita|xbox360)$ || -z "$folder" ]]; then
    echo "Usage: bash tools/fetch_console_sdk.sh ps3|ps4|vita|xbox360 DIRECTORY" >&2
    exit 2
fi
mkdir -p "$folder/downloads"
folder=$(cd "$folder" && pwd)

fetch() {
    local url=$1 digest=$2 file="$folder/downloads/${1##*/}"
    if [[ ! -f "$file" ]]; then
        curl -fsSL --retry 3 --max-time 600 "$url" -o "$file.part"
        mv "$file.part" "$file"
    fi
    printf '%s  %s\n' "$digest" "$file" | sha256sum --check --quiet
}

fetch_sdl() {
    fetch https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz \
        5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
    fetch https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.24.0/SDL2_ttf-2.24.0.tar.gz \
        0b2bf1e7b6568adbdbc9bb924643f79d9dedafe061fa1ed687d1d9ac4e453bfd
    tar -xzf "$folder/downloads/SDL2-2.32.10.tar.gz" -C "$folder"
    tar -xzf "$folder/downloads/SDL2_ttf-2.24.0.tar.gz" -C "$folder"
}

# One commit of a public repository, checked by its own hash.
fetch_commit() {
    local url=$1 commit=$2 directory=$3
    shift 3
    if [[ ! -d "$directory/.git" ]]; then
        git init -q "$directory"
        git -C "$directory" remote add origin "$url"
        if (($#)); then
            git -C "$directory" sparse-checkout set "$@"
        fi
    fi
    git -C "$directory" fetch -q --depth 1 --filter=blob:none origin "$commit"
    git -C "$directory" -c advice.detachedHead=false checkout -q "$commit"
}

if [[ "$target" == ps3 ]]; then
    # The compilers, then PSL1GHT, which has the system's libraries and tools.
    fetch https://github.com/ps3dev/ps3toolchain/releases/download/nightly-2026-10-11/ps3dev-linux-X64.tar.gz \
        66afbfc725221d3a6f02f219a6ce47ee793ff6b0890f176a9d10d2c89c91dda5
    [[ -d "$folder/ps3dev" ]] || tar -xzf "$folder/downloads/ps3dev-linux-X64.tar.gz" -C "$folder"
    export PS3DEV="$folder/ps3dev" PSL1GHT="$folder/ps3dev"
    export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$PATH"
    log="$folder/build.log"
    fetch_commit https://github.com/ps3dev/PSL1GHT fc79855b81b7f6bd53a6211707837c59f92d2fd2 "$folder/PSL1GHT"
    if [[ ! -f "$PS3DEV/ppu/lib/librsx.a" ]]; then
        (cd "$folder/PSL1GHT" && make install-ctrl && make && make install) > "$log" 2>&1 || { tail -n 40 "$log" >&2; exit 1; }
    fi
    cp "$folder/PSL1GHT/LICENSE" "$PS3DEV/PSL1GHT-LICENSE.txt"
    # GCC 13.2.0, for a C++ library with threads.
    fetch_commit https://github.com/gcc-mirror/gcc c891d8dc23e1a46ad9f3e757d09e57b500d40044 "$folder/gcc" \
        config contrib include libgcc libiberty libstdc++-v3 gcc/ginclude
    bash "$(dirname -- "${BASH_SOURCE[0]}")/build_ps3_cxx_library.sh" "$folder/gcc" "$folder/cxx" > "$log" 2>&1 ||
        { tail -n 40 "$log" >&2; exit 1; }
    fetch_sdl
    cat <<NOTE
export PS3DEV='$PS3DEV'
export PS3_CXX_LIBRARY='$folder/cxx'
export PS3_SDL_SOURCE='$folder/SDL2-2.32.10'
export PS3_TTF_SOURCE='$folder/SDL2_ttf-2.24.0'
NOTE
elif [[ "$target" == xbox360 ]]; then
    # xsdk brings a script that builds GCC, binutils and newlib from pinned
    # releases, checked by SHA-256, and patches them for the console.
    xsdk=9e6de98f6b5d737bce0fecd2864edae94bdd2637
    log="$folder/build.log"
    fetch_commit https://github.com/xenosworks/xsdk "$xsdk" "$folder/xsdk"
    if [[ ! -f "$folder/toolchain/.xsdk-$xsdk" ]]; then
        rm -rf -- "$folder/toolchain" "$folder/toolchain-build"
        PREFIX="$folder/toolchain" WORK="$folder/toolchain-build" JOBS="${BUILD_JOBS:-$(nproc)}" \
            bash "$folder/xsdk/tools/toolchain/build.sh" > "$log" 2>&1 || { tail -n 40 "$log" >&2; exit 1; }
        rm -rf -- "$folder/toolchain-build"
        touch "$folder/toolchain/.xsdk-$xsdk"
    fi
    make -C "$folder/xsdk" -j"${BUILD_JOBS:-$(nproc)}" TOOLCHAIN="$folder/toolchain/bin/powerpc-xsdk-elf-" \
        build/libxsdk.a build/host/libxsc.so > "$log" 2>&1 || { tail -n 40 "$log" >&2; exit 1; }
    fetch_sdl
    cat <<NOTE
export XSDK_FOLDER='$folder/xsdk'
export XSDK_TOOLCHAIN='$folder/toolchain'
export XBOX360_SDL_SOURCE='$folder/SDL2-2.32.10'
export XBOX360_TTF_SOURCE='$folder/SDL2_ttf-2.24.0'
NOTE
elif [[ "$target" == ps4 ]]; then
    fetch https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz \
        3c7cd5bb593ca74fa1c13fd59f3938dc0fc07985167f7275063019e63abe4526
    # OpenOrbis's package builder is a .NET Core program that needs OpenSSL 1.1.
    fetch https://conda.anaconda.org/conda-forge/linux-64/openssl-1.1.1w-hd590300_0.conda \
        4fe19885c77f0758084feb54954bd1977dfeeab7134fba0a1d9c0cfff821d6bd
    tar -xzf "$folder/downloads/toolchain-llvm-18.tar.gz" -C "$folder"
    fetch_sdl
    mkdir -p "$folder/openssl"
    unzip -oq "$folder/downloads/openssl-1.1.1w-hd590300_0.conda" 'pkg-*.tar.zst' -d "$folder/openssl"
    zstd -dcq "$folder"/openssl/pkg-*.tar.zst | tar -x -C "$folder/openssl"
    cat <<NOTE
export OO_PS4_TOOLCHAIN='$folder/OpenOrbis/PS4Toolchain'
export PS4_SDL_SOURCE='$folder/SDL2-2.32.10'
export PS4_TTF_SOURCE='$folder/SDL2_ttf-2.24.0'
export PS4_OPENSSL_LIB='$folder/openssl/lib'
NOTE
else
    # The VitaSDK 2026.08 series: one compiler snapshot and its package set.
    fetch https://github.com/vitasdk/autobuilds/releases/download/sdk-snapshot-20260825.611.1/vitasdk-x86_64-linux-gnu-2026-08-25_12-51-16.tar.bz2 \
        ff0e1aa1d968222a98836fcb90ed2cd3e6f5b53074e94d69f8057c718b607a06
    mkdir -p "$folder/vitasdk"
    tar -xjf "$folder/downloads/vitasdk-x86_64-linux-gnu-2026-08-25_12-51-16.tar.bz2" -C "$folder/vitasdk" --strip-components=1
    packages=https://github.com/vitasdk/vitasdk-autobuild/releases/download/packages-2026.08-snapshot-20260825.19.1
    while read -r digest name; do
        fetch "$packages/$name" "$digest"
        tar -xJf "$folder/downloads/$name" -C "$folder/vitasdk" --exclude='.*'
    done <<'PACKAGES'
81072eb7487878d1cfede1122997644892a3f750a3e7da676d80d729f4e635d0 bzip2-1.0.8-1-vita.pkg.tar.xz
f7dd4534e13bec5bb63611185f0e7269be180e9bb1a51bbb9483066093485756 freetype-2.14.3-1-vita.pkg.tar.xz
ad8fe59fdc42e62af21bff9c1a88f7cefdd0717e18a2cba2fc7e904321efccbf harfbuzz-14.3.1-1-vita.pkg.tar.xz
45fd9c670fe91303b74481249dfbd6eef11f382eee094b3f72d6e97342c3ba5a libpng-1.6.58-1-vita.pkg.tar.xz
53199dac0bfec090dd9eb9a8f438b8ee5641cedac269cc7518872f318ab748ee sdl2-2.32.8-1-vita.pkg.tar.xz
74a6f32965d97d8903993f97095530f5832dff1c419e8df951c428652a434e5a sdl2_ttf-2.24.0-1-vita.pkg.tar.xz
e5b601fe333edb3781c0821c8ea168448d0edb0195362fb391d60e2c0e5d423c zlib-1.3.2-2-vita.pkg.tar.xz
PACKAGES
    echo "export VITASDK='$folder/vitasdk'"
fi
