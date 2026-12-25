# Static SDL2, SDL2_ttf and FreeType for the Xbox 360 build. xsdk has a port of
# SDL 3 only, so the player links the same SDL 2 release as the other consoles,
# with drivers of its own.
cmake_minimum_required(VERSION 3.25)
project(FFSeraphXbox360Libraries C)
set(SDL_SOURCE "" CACHE PATH "Patched SDL2 2.32.10 source")
set(TTF_SOURCE "" CACHE PATH "SDL2_ttf 2.24.0 release source with its bundled FreeType")

foreach(folder . atomic audio audio/xbox360 cpuinfo dynapi events file filesystem/dummy haptic haptic/dummy hidapi
    joystick joystick/xbox360 libm loadso/dummy locale locale/dummy misc misc/dummy power render render/software
    render/xbox360 sensor sensor/dummy stdlib thread thread/pthread timer timer/unix video video/xbox360 video/yuv2rgb)
  file(GLOB sources CONFIGURE_DEPENDS "${SDL_SOURCE}/src/${folder}/*.c")
  list(APPEND sdl_sources ${sources})
endforeach()
add_library(SDL2 STATIC ${sdl_sources})
target_include_directories(SDL2 PUBLIC "${SDL_SOURCE}/include" PRIVATE "${SDL_SOURCE}/src/video/khronos")
target_compile_definitions(SDL2 PUBLIC SDL_BYTEORDER=4321)

# GLSL to Xenos programs, as one header.
set(shader_folder "${SDL_SOURCE}/src/render/xbox360")
set(shaders "${shader_folder}/xbox360_vertex.vert" "${shader_folder}/xbox360_color.frag" "${shader_folder}/xbox360_texture.frag")
set(header "${CMAKE_CURRENT_BINARY_DIR}/shaders/xbox360_shaders.h")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/shaders")
add_custom_command(OUTPUT "${header}"
  COMMAND python3 "${XSDK_ROOT}/tools/build_shaders.py" --output "${header}" ${shaders}
  DEPENDS ${shaders} VERBATIM)
target_sources(SDL2 PRIVATE "${header}")
target_include_directories(SDL2 PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/shaders")

foreach(library ZLIB BZIP2 PNG HARFBUZZ BROTLI)
  set(FT_DISABLE_${library} ON CACHE BOOL "" FORCE)
endforeach()
add_subdirectory("${TTF_SOURCE}/external/freetype" freetype EXCLUDE_FROM_ALL)
add_library(SDL2_ttf STATIC "${TTF_SOURCE}/SDL_ttf.c")
target_compile_definitions(SDL2_ttf PRIVATE TTF_USE_HARFBUZZ=0)
target_include_directories(SDL2_ttf PUBLIC "${TTF_SOURCE}")
target_link_libraries(SDL2_ttf PUBLIC SDL2 freetype)
