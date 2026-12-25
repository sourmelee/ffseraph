#!/usr/bin/env bash
# Build GCC's C++ library for the PS3 with threads (ports/ps3/threads).
# Usage: PS3DEV=... bash tools/build_ps3_cxx_library.sh GCC_SOURCE DIRECTORY
set -euo pipefail

source=$(cd "$1" && pwd)
mkdir -p "$2"
prefix=$(cd "$2" && pwd)
threads=$(cd "$(dirname -- "${BASH_SOURCE[0]}")/../ports/ps3/threads" && pwd)
: "${PS3DEV:?Set PS3DEV to the PS3 toolchain}"
target=powerpc64-ps3-elf
export PSL1GHT="${PSL1GHT:-$PS3DEV}" # the compiler links with this folder
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"

stamp=$(cat "$threads"/* "${BASH_SOURCE[0]}" | sha256sum | cut -d ' ' -f1)
if [[ -f "$prefix/.built" && $(cat "$prefix/.built") == "$stamp" ]]; then
    exit 0
fi
rm -rf -- "${prefix:?}"/{include,lib,share,bin,build,.built}
mkdir -p "$prefix/bin" "$prefix/build"

# The compiler reports "single". The library asks it which gthr header to use.
for program in gcc g++; do
    cat > "$prefix/bin/$program" <<WRAPPER
#!/usr/bin/env bash
for argument in "\$@"; do
    if [[ "\$argument" == -v ]]; then
        exec $target-$program "\$@" 2> >(sed 's/^Thread model: single/Thread model: posix/' >&2)
    fi
done
exec $target-$program "\$@"
WRAPPER
    chmod +x "$prefix/bin/$program"
done
cp "$threads/gthr-ps3.h" "$source/libgcc/gthr-posix.h"
# The library's own start-up (the text streams, the default memory resource)
# needs locks and memory. PSL1GHT connects those at priorities 103 to 106.
for file in c++98/ios_base_init.h c++17/default_resource.h; do
    sed -i -E 's/init_priority ?\((90|100)\)/init_priority (1001)/' "$source/libstdc++-v3/src/$file"
    grep -q 'init_priority (1001)' "$source/libstdc++-v3/src/$file"
done

cd "$prefix/build"
flags="-O2 -ffunction-sections -fdata-sections -mcpu=cell -U__STRICT_ANSI__ -include $threads/ps3_libc.h"
CC="$prefix/bin/gcc" CXX="$prefix/bin/g++" AR=$target-ar RANLIB=$target-ranlib \
    CFLAGS="$flags" CXXFLAGS="$flags -I$PS3DEV/ppu/include" \
    "$source/libstdc++-v3/configure" --host=$target --target=$target --prefix="$prefix" \
    --disable-shared --disable-multilib --disable-nls --with-newlib --disable-libstdcxx-pch \
    --enable-libstdcxx-time=yes --enable-libstdcxx-filesystem-ts=no \
    --with-gxx-include-dir="$prefix/include/c++"
# These tests need a program that links, which a cross build cannot assume.
for name in HAS_GTHREADS USE_CLOCK_MONOTONIC USE_CLOCK_REALTIME USE_NANOSLEEP; do
    sed -i "s,/\* #undef _GLIBCXX_$name \*/,#define _GLIBCXX_$name 1," config.h
    grep -q "^#define _GLIBCXX_$name 1" config.h
done
grep -q '^#define _GLIBCXX_USE_C99_MATH_TR1 1' config.h
make -j"${BUILD_JOBS:-4}"
make install

$target-g++ -std=gnu++17 -O2 -Wall -Wextra -mcpu=cell -mhard-float -ffunction-sections -fdata-sections \
    -nostdinc++ -isystem "$prefix/include/c++" -isystem "$prefix/include/c++/$target" \
    -include "$threads/ps3_libc.h" -I"$threads" -I"$PS3DEV/ppu/include" \
    -c "$threads/gthr_ps3.cpp" -o "$prefix/build/gthr_ps3.o"
$target-ar rcs "$prefix/lib/libgthr.a" "$prefix/build/gthr_ps3.o"
echo "$stamp" > "$prefix/.built"
