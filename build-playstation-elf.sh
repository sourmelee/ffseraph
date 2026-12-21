#!/usr/bin/env bash
# Cross-compile the unsigned FFSeraph player with locally installed SDKs.
set -euo pipefail

target=${1:-}
case "$target" in
    ps4|vita) ;;
    *) echo "Usage: bash build-playstation-elf.sh ps4|vita" >&2; exit 2 ;;
esac
repo=${SERAPH_SOURCE_DIR:-"$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"}
work=${BUILD_DIR:-"$repo/build/$target-elf"}
jobs=${BUILD_JOBS:-3}
mkdir -p "$work"
work=$(cd "$work" && pwd)
player=${PLAYER_BUILD_DIR:-"$work/player"}
options=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DSERAPH_FORCE_NO_FLOCK=ON
    -DSERAPH_ORACLE_TESTS=OFF -DSERAPH_SDL_FRONTEND=ON -DSERAPH_PLAYER_UPDATE=OFF)

if [[ "$target" == ps4 ]]; then
    : "${OO_PS4_TOOLCHAIN:?Set the OpenOrbis SDK directory}"
    : "${OO_LLVM_BIN:?Set the directory containing Clang and LLD}"
    : "${OO_SDL_TTF_SRC:?Set the SDL_ttf 2.0.15 source directory}"
    : "${OO_FREETYPE_SRC:?Set the FreeType 2.13.3 source directory}"
    export OO_PS4_TOOLCHAIN OO_LLVM_BIN OO_SDL_TTF_SRC
    export OO_TEXT_BUILD="$work/text"
    mkdir -p "$OO_TEXT_BUILD"
    for path in "$OO_PS4_TOOLCHAIN/link.x" "$OO_PS4_TOOLCHAIN/lib/libSDL2.a" \
                "$OO_SDL_TTF_SRC/SDL_ttf.c" "$OO_FREETYPE_SRC/CMakeLists.txt"; do
        [[ -f "$path" ]] || { echo "Missing dependency: $path" >&2; exit 1; }
    done
    cmake -S "$OO_FREETYPE_SRC" -B "$OO_TEXT_BUILD/freetype" -G Ninja \
        -DCMAKE_SYSTEM_NAME=FreeBSD -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
        "-DCMAKE_C_COMPILER=$OO_LLVM_BIN/clang" -DCMAKE_C_COMPILER_TARGET=x86_64-pc-freebsd12-elf \
        "-DCMAKE_C_FLAGS=-D_GNU_SOURCE -fPIC -isysroot \"$OO_PS4_TOOLCHAIN\" -isystem \"$OO_PS4_TOOLCHAIN/include\"" \
        -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON \
        -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON
    cmake --build "$OO_TEXT_BUILD/freetype" --parallel "$jobs" --target freetype
    "$OO_LLVM_BIN/clang" --target=x86_64-pc-freebsd12-elf -D_GNU_SOURCE -fPIC -funwind-tables -O2 \
        -isysroot "$OO_PS4_TOOLCHAIN" -isystem "$OO_PS4_TOOLCHAIN/include" \
        -I"$OO_PS4_TOOLCHAIN/include/SDL2" -I"$OO_SDL_TTF_SRC" \
        -I"$OO_FREETYPE_SRC/include" -I"$OO_TEXT_BUILD/freetype/include" \
        -c "$OO_SDL_TTF_SRC/SDL_ttf.c" -o "$OO_TEXT_BUILD/SDL_ttf.o"
    ar rcs "$OO_TEXT_BUILD/libSDL2_ttf.a" "$OO_TEXT_BUILD/SDL_ttf.o"
    cat > "$work/toolchain.cmake" <<'CMAKE'
set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_VERSION 12)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER "$ENV{OO_LLVM_BIN}/clang")
set(CMAKE_C_COMPILER_TARGET x86_64-pc-freebsd12-elf)
set(CMAKE_CXX_COMPILER "$ENV{OO_LLVM_BIN}/clang++")
set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-freebsd12-elf)
set(CMAKE_CXX_FLAGS_INIT "-D_GNU_SOURCE -fPIC -funwind-tables -isysroot \"$ENV{OO_PS4_TOOLCHAIN}\" -isystem \"$ENV{OO_PS4_TOOLCHAIN}/include\" -isystem \"$ENV{OO_PS4_TOOLCHAIN}/include/c++/v1\"")
CMAKE
    cat > "$work/sdk.cmake" <<'CMAKE'
set(oo "$ENV{OO_PS4_TOOLCHAIN}")
set(text "$ENV{OO_TEXT_BUILD}")
add_library(SDL2::SDL2 STATIC IMPORTED)
set_target_properties(SDL2::SDL2 PROPERTIES
    IMPORTED_LOCATION "${oo}/lib/libSDL2.a"
    INTERFACE_INCLUDE_DIRECTORIES "${oo}/include/SDL2")
add_library(SDL2_ttf::SDL2_ttf STATIC IMPORTED)
set_target_properties(SDL2_ttf::SDL2_ttf PROPERTIES
    IMPORTED_LOCATION "${text}/libSDL2_ttf.a"
    INTERFACE_INCLUDE_DIRECTORIES "$ENV{OO_SDL_TTF_SRC}"
    INTERFACE_LINK_LIBRARIES "${text}/freetype/libfreetype.a")
set(CMAKE_CXX_LINK_EXECUTABLE "\"$ENV{OO_LLVM_BIN}/ld.lld\" -m elf_x86_64 -pie --script \"${oo}/link.x\" --eh-frame-hdr -L\"${oo}/lib\" -o <TARGET> \"${oo}/lib/crt1.o\" <OBJECTS> --start-group <LINK_LIBRARIES> -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule --end-group")
CMAKE
    options+=("-DCMAKE_TOOLCHAIN_FILE=$work/toolchain.cmake" "-DCMAKE_PROJECT_INCLUDE=$work/sdk.cmake" -DSERAPH_OPENORBIS=ON)
else
    : "${VITASDK:?Set the VitaSDK directory}"
    export VITASDK PATH="$VITASDK/bin:$PATH"
    export PKG_CONFIG_LIBDIR="$VITASDK/arm-vita-eabi/lib/pkgconfig:$VITASDK/arm-vita-eabi/share/pkgconfig"
    unset PKG_CONFIG_SYSROOT_DIR
    options+=("-DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake" -DPKG_CONFIG_ARGN=--static)
fi

cmake -S "$repo" -B "$player" "${options[@]}"
cmake --build "$player" --parallel "$jobs" --target ffseraph_desktop
install -m 644 "$player/ffseraph_desktop" "$work/FFSeraph.elf"
if [[ "$target" == vita ]]; then
    vita-elf-create "$work/FFSeraph.elf" "$work/FFSeraph.velf"
fi
printf 'Unsigned development image in %s\n' "$work"
