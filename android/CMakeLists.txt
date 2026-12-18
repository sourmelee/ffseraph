# Android build of the SDL game (G7). Builds SDL2 and SDL2_ttf from their
# pinned release sources, then the FFSeraph tree with SERAPH_SDL_FRONTEND,
# which becomes libmain.so for SDL's Java activity. Driven by
# build-android.sh; see docs/ANDROID_BUILD.md.
cmake_minimum_required(VERSION 3.16)
project(FFSeraphAndroid C CXX)
set(SDL2_SOURCE_DIR "" CACHE PATH "SDL2 release source folder")
set(SDL2_TTF_SOURCE_DIR "" CACHE PATH "SDL2_ttf release source folder (with external/)")
if(NOT EXISTS "${SDL2_SOURCE_DIR}/CMakeLists.txt" OR NOT EXISTS "${SDL2_TTF_SOURCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "Set SDL2_SOURCE_DIR and SDL2_TTF_SOURCE_DIR (build-android.sh does this).")
endif()
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory("${SDL2_SOURCE_DIR}" SDL2)
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2TTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
set(SDL2TTF_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDL2TTF_INSTALL OFF CACHE BOOL "" FORCE)
# SDL2_ttf 2.24.0 bundles FreeType with a pre-3.5 policy declaration.
# Limit the CMake 4 compatibility floor to the vendored dependency tree.
if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0 AND NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
  set(SERAPH_TTF_POLICY_OVERRIDE ON)
endif()
add_subdirectory("${SDL2_TTF_SOURCE_DIR}" SDL2_ttf)
if(SERAPH_TTF_POLICY_OVERRIDE)
  unset(CMAKE_POLICY_VERSION_MINIMUM)
  unset(SERAPH_TTF_POLICY_OVERRIDE)
endif()
# SDL2 and SDL2_ttf are shared libraries the activity loads; the game's own
# libraries link statically into libmain.so.
set(BUILD_SHARED_LIBS OFF)
set(SERAPH_SDL_FRONTEND ON CACHE BOOL "" FORCE)
set(SERAPH_ORACLE_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/.." ffseraph)
