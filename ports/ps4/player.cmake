# Included by the player's project() call. Provides the SDL targets that the
# main CMakeLists.txt looks for before it searches for installed packages.
add_library(SDL2::SDL2 STATIC IMPORTED)
set_target_properties(SDL2::SDL2 PROPERTIES
  IMPORTED_LOCATION "${PS4_LIBRARIES}/libSDL2.a"
  INTERFACE_COMPILE_DEFINITIONS SDL_BYTEORDER=1234
  INTERFACE_INCLUDE_DIRECTORIES "${PS4_SDL}/include")
add_library(SDL2_ttf::SDL2_ttf STATIC IMPORTED)
set_target_properties(SDL2_ttf::SDL2_ttf PROPERTIES
  IMPORTED_LOCATION "${PS4_LIBRARIES}/libSDL2_ttf.a"
  INTERFACE_INCLUDE_DIRECTORIES "${PS4_TTF}"
  INTERFACE_LINK_LIBRARIES "${PS4_LIBRARIES}/freetype/libfreetype.a")
