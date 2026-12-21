# CMake toolchain for the PS4 homebrew build with the OpenOrbis SDK.
# Set OO_PS4_TOOLCHAIN to the SDK and OO_LLVM_BIN to a Clang and LLD 18 bin folder.
set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_VERSION 12)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(OO_SDK "$ENV{OO_PS4_TOOLCHAIN}")
set(OO_LLVM "$ENV{OO_LLVM_BIN}")
if(NOT EXISTS "${OO_SDK}/link.x" OR NOT EXISTS "${OO_LLVM}/ld.lld")
  message(FATAL_ERROR "Set OO_PS4_TOOLCHAIN and OO_LLVM_BIN for the PS4 build")
endif()

set(CMAKE_C_COMPILER "${OO_LLVM}/clang")
set(CMAKE_CXX_COMPILER "${OO_LLVM}/clang++")
set(CMAKE_AR "${OO_LLVM}/llvm-ar" CACHE FILEPATH "Archiver")
set(CMAKE_RANLIB "${OO_LLVM}/llvm-ranlib" CACHE FILEPATH "Archive indexer")
set(CMAKE_C_COMPILER_TARGET x86_64-pc-freebsd12-elf)
set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-freebsd12-elf)
# The console CPU is AMD Jaguar.
set(oo_flags "-D_GNU_SOURCE -D__PS4__=1 -fPIC -funwind-tables -march=btver2 -mtune=btver2 -isysroot \"${OO_SDK}\"")
set(CMAKE_C_FLAGS_INIT "${oo_flags} -isystem \"${OO_SDK}/include\"")
set(CMAKE_CXX_FLAGS_INIT "${oo_flags} -isystem \"${OO_SDK}/include/c++/v1\" -isystem \"${OO_SDK}/include\"")
set(CMAKE_FIND_ROOT_PATH "${OO_SDK}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

set(CMAKE_CXX_LINK_EXECUTABLE "\"${OO_LLVM}/ld.lld\" -m elf_x86_64 -pie --script \"${OO_SDK}/link.x\" --eh-frame-hdr -L\"${OO_SDK}/lib\" -o <TARGET> \"${OO_SDK}/lib/crt1.o\" <OBJECTS> --start-group <LINK_LIBRARIES> -lc -lkernel -lc++ -lSceUserService -lSceSystemService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule --end-group")
