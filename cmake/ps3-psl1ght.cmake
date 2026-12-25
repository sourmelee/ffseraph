# CMake toolchain for PS3 homebrew: ps3toolchain, PSL1GHT and the C++ library
# with threads that tools/fetch_console_sdk.sh ps3 builds.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR powerpc64)
set(PS3 TRUE)
foreach(needed PS3DEV PS3_CXX_LIBRARY)
  if(NOT DEFINED ENV{${needed}})
    message(FATAL_ERROR "Run: eval \"$(bash tools/fetch_console_sdk.sh ps3 build/sdk-ps3)\"")
  endif()
endforeach()
set(PS3DEV "$ENV{PS3DEV}")
set(PS3_CXX_LIBRARY "$ENV{PS3_CXX_LIBRARY}")
set(CMAKE_C_COMPILER "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-gcc")
set(CMAKE_CXX_COMPILER "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-g++")
set(CMAKE_AR "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-ar")
set(CMAKE_RANLIB "${PS3DEV}/ppu/bin/powerpc64-ps3-elf-ranlib")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_EXECUTABLE_SUFFIX .elf)
set(ps3_libc "-include ${CMAKE_CURRENT_LIST_DIR}/../ports/ps3/threads/ps3_libc.h")
set(ps3_flags "-mcpu=cell -mhard-float -fmodulo-sched -ffunction-sections -fdata-sections -D__PS3__ -I${PS3DEV}/ppu/include")
set(CMAKE_C_FLAGS_INIT "${ps3_libc} ${ps3_flags}")
# One table of addresses (TOC) holds 64 KiB. The linker would split a larger one,
# but a C++ exception that crosses the parts leaves the wrong one in use. So each
# C++ file takes one entry, and the linker must not split (--no-multi-toc).
set(CMAKE_CXX_FLAGS_INIT "-mminimal-toc -nostdinc++ -isystem ${PS3_CXX_LIBRARY}/include/c++ -isystem ${PS3_CXX_LIBRARY}/include/c++/powerpc64-ps3-elf -isystem ${PS3_CXX_LIBRARY}/include/c++/backward ${ps3_libc} ${ps3_flags}")
set(CMAKE_FIND_ROOT_PATH "${PS3DEV}/portlibs/ppu")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
# FindThreads: std::thread needs nothing beyond the C++ library.
set(CMAKE_HAVE_LIBC_PTHREAD TRUE CACHE INTERNAL "")
# GCC's own -lstdc++ has no threads. The SDK's stubs, newlib and the C++ library
# need each other, so they are searched as one group.
set(CMAKE_CXX_LINK_EXECUTABLE "<CMAKE_CXX_COMPILER> -nostdlib++ <FLAGS> <CMAKE_CXX_LINK_FLAGS> <LINK_FLAGS> <OBJECTS> ${CMAKE_CURRENT_LIST_DIR}/../ports/ps3/threads/thread_storage.ld -o <TARGET> -L${PS3_CXX_LIBRARY}/lib -L${PS3DEV}/ppu/lib -Wl,--gc-sections -Wl,--no-multi-toc -Wl,--start-group <LINK_LIBRARIES> -lgthr -lstdc++ -lsupc++ -lrsx -lgcm_sys -lio -laudio -lnet -lsysutil -lsysmodule -llv2dbg -lm -lrt -llv2 -lc -Wl,--end-group")
