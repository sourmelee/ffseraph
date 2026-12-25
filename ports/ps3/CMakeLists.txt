# Static SDL2, SDL2_ttf and FreeType for the PS3 build. PSL1GHT's own ports of
# SDL have no blending or clipping in their renderer, so the player links the
# same SDL release as the other consoles, with drivers of its own.
cmake_minimum_required(VERSION 3.20)
project(FFSeraphPS3Libraries C ASM)
set(SDL_SOURCE "" CACHE PATH "Patched SDL2 2.32.10 source")
set(TTF_SOURCE "" CACHE PATH "SDL2_ttf 2.24.0 release source with its bundled FreeType")

foreach(folder . atomic audio audio/ps3 cpuinfo dynapi events file filesystem/dummy haptic haptic/dummy hidapi
    joystick joystick/ps3 libm loadso/dummy locale locale/dummy misc misc/dummy power render render/ps3 render/software
    sensor sensor/dummy stdlib thread thread/ps3 timer timer/unix video video/ps3 video/yuv2rgb)
  file(GLOB sources CONFIGURE_DEPENDS "${SDL_SOURCE}/src/${folder}/*.c")
  list(APPEND sdl_sources ${sources})
endforeach()
list(APPEND sdl_sources "${SDL_SOURCE}/src/thread/generic/SDL_syssem.c" "${SDL_SOURCE}/src/thread/generic/SDL_systls.c")

# PSL1GHT's shader compiler, then the bytes as an assembler file.
foreach(shader vertex color texture)
  if(shader STREQUAL "vertex")
    set(source "${SDL_SOURCE}/src/render/ps3/ps3_vertex.vcg")
    set(profile rsx_vp)
    set(binary "${CMAKE_CURRENT_BINARY_DIR}/ps3_vertex.vpo")
  else()
    set(source "${SDL_SOURCE}/src/render/ps3/ps3_${shader}.fcg")
    set(profile rsx_fp)
    set(binary "${CMAKE_CURRENT_BINARY_DIR}/ps3_${shader}.fpo")
  endif()
  add_custom_command(OUTPUT "${binary}.s"
    COMMAND "${PS3DEV}/bin/rsx-cgc" -quiet -profile ${profile} -bin -o "${binary}" "${source}"
    COMMAND "${PS3DEV}/bin/bin2s" -a 64 "${binary}" > "${binary}.s"
    DEPENDS "${source}" VERBATIM)
  set_source_files_properties("${binary}.s" PROPERTIES LANGUAGE ASM)
  list(APPEND sdl_sources "${binary}.s")
endforeach()
add_library(SDL2 STATIC ${sdl_sources} "${CMAKE_CURRENT_SOURCE_DIR}/math/ps3_math.c")
target_include_directories(SDL2 PUBLIC "${SDL_SOURCE}/include"
  PRIVATE "${SDL_SOURCE}/src/video/khronos" "${CMAKE_CURRENT_SOURCE_DIR}/threads")
target_compile_definitions(SDL2 PUBLIC SDL_BYTEORDER=4321)

foreach(library ZLIB BZIP2 PNG HARFBUZZ BROTLI)
  set(FT_DISABLE_${library} ON CACHE BOOL "" FORCE)
endforeach()
add_subdirectory("${TTF_SOURCE}/external/freetype" freetype EXCLUDE_FROM_ALL)
add_library(SDL2_ttf STATIC "${TTF_SOURCE}/SDL_ttf.c")
target_compile_definitions(SDL2_ttf PRIVATE TTF_USE_HARFBUZZ=0)
target_include_directories(SDL2_ttf PUBLIC "${TTF_SOURCE}")
target_link_libraries(SDL2_ttf PUBLIC SDL2 freetype)
