# Included by the player's project() call. Provides the SDL targets that the
# main CMakeLists.txt looks for before it searches for installed packages.
add_library(SDL2::SDL2 STATIC IMPORTED)
set_target_properties(SDL2::SDL2 PROPERTIES
  IMPORTED_LOCATION "${XBOX360_LIBRARIES}/libSDL2.a"
  INTERFACE_COMPILE_DEFINITIONS SDL_BYTEORDER=4321
  INTERFACE_INCLUDE_DIRECTORIES "${XBOX360_SDL}/include")
add_library(SDL2_ttf::SDL2_ttf STATIC IMPORTED)
set_target_properties(SDL2_ttf::SDL2_ttf PROPERTIES
  IMPORTED_LOCATION "${XBOX360_LIBRARIES}/libSDL2_ttf.a"
  INTERFACE_INCLUDE_DIRECTORIES "${XBOX360_TTF}"
  INTERFACE_LINK_LIBRARIES "${XBOX360_LIBRARIES}/freetype/libfreetype.a")
