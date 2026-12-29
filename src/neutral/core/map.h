#pragma once
// A map of a game module as packed (format module/1, maps/NAME.map), written
// by FFSentinel tools/module_check.py --pack-maps from maps/NAME.json.
//
// Little-endian; one part after the other, each filled up to a multiple of 4
// with zeros; the reader lands exactly on the size the head declares.
//
//   0   "FFMP", version 1 (u16), zero (u16), size of the file (u32)
//   12  width, height in squares (u16 each), dots a square (u16: 16 or 32)
//   18  layers (u8), layers under the figures (u8), sheets (u8),
//       facing at the start (u8: 0 up, 1 down, 2 left, 3 right)
//   22  the start's x, y (u16 each), layers on top of everything (u8: the last
//       ones), flags (u8: 1 the marks of who lies in front follow the walls,
//       2 the layers on top are light: their colours are added)
//   28  the names of the sheets (tilesets/NAME.png), each ended by a zero
//   ..  every layer: width * height tiles (u16: sheet * 256 + tile, 0 nothing)
//   ..  the walls: a byte a square. 0 free; 1 blocked; 2 open whatever the
//       sides of the squares say; 16 + sides: only these sides of the square
//       are open (1 up, 2 down, 4 left, 8 right; all four is 0, free)
//   ..  with flag 1 a byte a square: 1 the upper part of a figure standing
//       there lies before the layers over the figures, 2 its lower part, 3
//       both; never before the layers on top
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace seraph::neutral {
struct ModuleMap {
    int width=0,height=0,dots=32;
    std::vector<std::string> sheets;               // names; a tile's high byte is a place in this list
    std::vector<std::vector<std::uint16_t>> layers; // drawn in this order
    unsigned under=1;                               // this many layers are drawn under the figures
    unsigned top=0;                                 // this many layers, the last ones, lie on top of everything
    bool light=false;                               // and are added as light
    std::vector<std::uint8_t> walls;                // a square's mark, as packed (above)
    std::vector<std::uint8_t> fronts;               // who lies in front, a byte a square, or empty
    int startX=0,startY=0;
    unsigned facing=0;                              // 0 up, 1 down, 2 left, 3 right: the field's own order

    // Throws std::runtime_error with a sentence for the player.
    static ModuleMap read(const std::vector<std::uint8_t>& bytes);
    bool inside(int x,int y) const {return x>=0&&y>=0&&x<width&&y<height;}
    std::uint8_t mark(int x,int y) const {return walls[std::size_t(y)*std::size_t(width)+std::size_t(x)];}
    bool blocked(int x,int y) const {return !inside(x,y)||mark(x,y)==wallBlocked;}
    // The parts of a figure on this square that lie before the layers over the figures: 1 upper, 2 lower.
    unsigned front(int x,int y) const {return fronts.empty()||!inside(x,y)?0u:unsigned(fronts[std::size_t(y)*std::size_t(width)+std::size_t(x)]);}
    // The sides of a square that are open, a bit a direction of the field (up, down, left, right).
    unsigned sides(int x,int y) const {const auto m=mark(x,y);return m>=wallSides?unsigned(m-wallSides):15u;}
    static constexpr std::uint8_t wallFree=0,wallBlocked=1,wallOpen=2,wallSides=16;
};
// A name a module may give a file: small letters, digits, _ and -, at most 63.
bool validModuleName(const std::string&);
}
