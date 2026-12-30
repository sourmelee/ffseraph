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
//       2 the layers on top are light: their colours are added, 4 a part about
//       the edges, 8 a part with more levels, 16 a part about what lies behind,
//       32 a part about tiles that move)
//   28  the names of the sheets (tilesets/NAME.png), each ended by a zero
//   ..  every layer: width * height tiles (u16: sheet * 256 + tile, 0 nothing)
//   ..  the walls: a byte a square. 0 free; 1 blocked; 2 open whatever the
//       sides of the squares say; 16 + sides: only these sides of the square
//       are open (1 up, 2 down, 4 left, 8 right; all four is 0, free)
//   ..  with flag 1 a byte a square: 1 the upper part of a figure standing
//       there lies before the layers over the figures, 2 its lower part, 3
//       both; never before the layers on top
//   ..  with flag 4: the tile beyond the edges (u16, 0 nothing), u8: 1 one walks
//       round from side to side, 2 from top to bottom, 4 the view does not stop
//       at the edges; zero (u8); then for every layer u8: 1 and 2 as before, the
//       layer is drawn again beyond its edge; its pace across and down (u8
//       each: sixteenths of the map's); zero (u8)
//   ..  with flag 8: how many levels there are beside the first (u8), then for
//       three of them how one walks round on it (u8: 0 as on the map, else 1 more
//       than the 1 and 2 of above); the lifts of the first (a byte a square: 0 none, n + 1 leads to
//       level n); then for every further level its walls, who lies in front (all
//       zero: nobody) and its lifts, a byte a square each
//   ..  with flag 16: the colour behind everything (u8 each: red, green, blue),
//       pictures of what lies there one after the other (u8, 0: only the colour),
//       steps of the game each is seen (u16), how far it drifts by itself across
//       and down in a step (s8 each, dots), its pace across and down (u8 each, as
//       a layer's), zero (u16); then its name (backdrops/NAME.png, the pictures one
//       below the other), ended by a zero
//   ..  with flag 32: how many tiles move (u16), zero (u16), then for each the tile
//       (u16, each larger than the one before), its pictures (u8: it and the tiles
//       after it), u8: 0 they come round, 1 they go back and forth; steps of the
//       game each is seen (u16), zero (u16)
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace seraph::neutral {
struct ModuleMap {
    // One level: its walls, who lies in front there (or empty), and where one is lifted to another (0 no, n + 1 to level n; or empty).
    struct Level {std::vector<std::uint8_t> walls,fronts,lifts;unsigned round=0;}; // round: as the map's, on this level
    struct Edge {unsigned round=0;int paceX=16,paceY=16;}; // of a layer
    struct Behind {std::uint8_t red=0,green=0,blue=0;int pictures=0,ticks=1,driftX=0,driftY=0;Edge edge;std::string name;};
    struct Moving {std::uint16_t tile=0;int pictures=2,ticks=1;bool back=false;
        // The tile that is seen in its place after so many steps of the game.
        std::uint16_t after(unsigned steps) const {
            const auto n=steps/unsigned(ticks),m=unsigned(pictures)-1;
            const auto i=n%(back?2*m:m+1);
            return std::uint16_t(tile+(i>m?2*m-i:i));
        }};
    int width=0,height=0,dots=32;
    std::vector<std::string> sheets;               // names; a tile's high byte is a place in this list
    std::vector<std::vector<std::uint16_t>> layers; // drawn in this order
    unsigned under=1;                               // this many layers are drawn under the figures
    unsigned top=0;                                 // this many layers, the last ones, lie on top of everything
    bool light=false;                               // and are added as light
    std::vector<Level> levels{Level{}};             // the first is the one a figure begins on
    unsigned round=0;                               // one walks round: 1 from side to side, 2 from top to bottom; also that of the first level
    bool freeView=false;                            // the view does not stop at the edges
    std::uint16_t beyond=0;                         // the tile beyond the edges, under everything; 0 nothing
    std::vector<Edge> edges;                        // of every layer
    Behind behind;                                  // black without a picture
    std::vector<Moving> moving;
    int startX=0,startY=0;
    unsigned facing=0;                              // 0 up, 1 down, 2 left, 3 right: the field's own order

    // Throws std::runtime_error with a sentence for the player.
    static ModuleMap read(const std::vector<std::uint8_t>& bytes);
    bool inside(int x,int y) const {return x>=0&&y>=0&&x<width&&y<height;}
    std::size_t at(int x,int y) const {return std::size_t(y)*std::size_t(width)+std::size_t(x);}
    std::uint8_t mark(int x,int y,int level=0) const {return levels[std::size_t(level)].walls[at(x,y)];}
    bool blocked(int x,int y,int level=0) const {return !inside(x,y)||mark(x,y,level)==wallBlocked;}
    // The parts of a figure on this square that lie before the layers over the figures: 1 upper, 2 lower.
    unsigned front(int x,int y,int level=0) const {const auto& f=levels[std::size_t(level)].fronts;return f.empty()||!inside(x,y)?0u:unsigned(f[at(x,y)]);}
    // The sides of a square that are open, a bit a direction of the field (up, down, left, right).
    unsigned sides(int x,int y,int level=0) const {const auto m=mark(x,y,level);return m>=wallSides?unsigned(m-wallSides):15u;}
    // The level one is on after a step to this square of `level`.
    int lifted(int x,int y,int level) const {const auto& l=levels[std::size_t(level)].lifts;return l.empty()||!inside(x,y)||!l[at(x,y)]?level:int(l[at(x,y)])-1;}
    // A level this map has: the one asked for, or the nearest.
    int on(int level) const {return level<0?0:level<int(levels.size())?level:int(levels.size())-1;}
    // The square `by` steps on in a direction of the field on a level; where one does not walk round it may lie outside.
    struct Square {int x=0,y=0;bool operator==(const Square& o) const {return x==o.x&&y==o.y;}};
    Square next(int x,int y,unsigned direction,int level=0,int by=1) const {
        constexpr int stepX[]{0,0,-1,1},stepY[]{-1,1,0,0};
        x+=stepX[direction]*by;y+=stepY[direction]*by;
        const auto around=levels[std::size_t(on(level))].round;
        if(around&1)x=(x%width+width)%width;
        if(around&2)y=(y%height+height)%height;
        return {x,y};
    }
    static constexpr std::uint8_t wallFree=0,wallBlocked=1,wallOpen=2,wallSides=16;
};
// A name a module may give a file: small letters, digits, _ and -, at most 63.
bool validModuleName(const std::string&);
}
