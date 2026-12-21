# Static SDL2, SDL2_ttf and FreeType for the PS4 build. OpenOrbis bundles a
# 2019 development snapshot of SDL2 whose software renderer stops on its first
# frame, so the player links the same SDL release as the other handheld builds.
cmake_minimum_required(VERSION 3.20)
project(FFSeraphPS4Libraries C)
set(SDL_SOURCE "" CACHE PATH "Patched SDL2 2.32.10 source")
set(TTF_SOURCE "" CACHE PATH "SDL2_ttf 2.24.0 release source with its bundled FreeType")

foreach(folder . atomic audio cpuinfo dynapi events file filesystem/dummy haptic haptic/dummy hidapi
    joystick joystick/ps4 libm loadso/dummy locale locale/dummy misc misc/dummy power render render/software
    sensor sensor/dummy stdlib thread thread/pthread timer timer/unix video video/ps4 video/yuv2rgb audio/ps4)
  file(GLOB sources CONFIGURE_DEPENDS "${SDL_SOURCE}/src/${folder}/*.c")
  list(APPEND sdl_sources ${sources})
endforeach()
# Kernel semaphores are the least documented part of the console's threading
# API. SDL's generic version needs only a mutex and a condition variable.
list(REMOVE_ITEM sdl_sources "${SDL_SOURCE}/src/thread/pthread/SDL_syssem.c")
list(APPEND sdl_sources "${SDL_SOURCE}/src/thread/generic/SDL_syssem.c")
add_library(SDL2 STATIC ${sdl_sources})
target_include_directories(SDL2 PUBLIC "${SDL_SOURCE}/include" PRIVATE "${SDL_SOURCE}/src/video/khronos")

# The target triple says FreeBSD but the SDK headers are musl, without sys/endian.h.
target_compile_definitions(SDL2 PUBLIC SDL_BYTEORDER=1234)

foreach(library ZLIB BZIP2 PNG HARFBUZZ BROTLI)
  set(FT_DISABLE_${library} ON CACHE BOOL "" FORCE)
endforeach()
add_subdirectory("${TTF_SOURCE}/external/freetype" freetype EXCLUDE_FROM_ALL)
add_library(SDL2_ttf STATIC "${TTF_SOURCE}/SDL_ttf.c")
target_compile_definitions(SDL2_ttf PRIVATE TTF_USE_HARFBUZZ=0)
target_include_directories(SDL2_ttf PUBLIC "${TTF_SOURCE}")
target_link_libraries(SDL2_ttf PUBLIC SDL2 freetype)
