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
//   22  the start's x, y (u16 each), zero (u16)
//   28  the names of the sheets (tilesets/NAME.png), each ended by a zero
//   ..  every layer: width * height tiles (u16: sheet * 256 + tile, 0 nothing)
//   ..  the walls: a byte a square (0 free, 1 blocked)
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
    std::vector<std::uint8_t> walls;                // a square: 0 free, 1 blocked
    int startX=0,startY=0;
    unsigned facing=0;                              // 0 up, 1 down, 2 left, 3 right: the field's own order

    // Throws std::runtime_error with a sentence for the player.
    static ModuleMap read(const std::vector<std::uint8_t>& bytes);
    bool inside(int x,int y) const {return x>=0&&y>=0&&x<width&&y<height;}
    bool blocked(int x,int y) const {return !inside(x,y)||walls[std::size_t(y)*std::size_t(width)+std::size_t(x)]!=0;}
};
// A name a module may give a file: small letters, digits, _ and -, at most 63.
bool validModuleName(const std::string&);
}
