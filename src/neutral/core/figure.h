#pragma once
// A figure of a module: its sheet (figures/NAME.png) and its walk, from a row
// of the module's table `figures`.
//
// Every sheet is laid out as Final Fantasy Dimensions lays out its members'
// own (docs/MODULES.md; FFSentinel docs/modules/format.md): 256 x 512 dots,
// cells of 48 x 48 every 50 dots from 1, 1, five a row; the figure stands on
// the middle of its cell's lower edge. Rows 0 to 2 are the walk: down, up,
// left, and right is left turned over; column 0 stands, 1 and 2 are the two
// steps. Rows 3 to 5 are the battle, looking left. Who does not fit a cell has
// the same sheet with every measure twice as large (512 x 1024, cells of 96):
// the figure is as large as it was, its cell only has more room. `walk` names the columns
// shown in turn while the figure walks, each for `ticks` steps of the game
// (30 a second); Dimensions' own walk is 1, 0, 2, 0, four steps each.
#include "tables.h"
#include <string>
#include <vector>

namespace seraph::neutral {
struct FigureSheet {
    static constexpr int width=256,height=512,cell=48,pitch=50,first=1,walkColumns=5,cells=50; // a character's walk has three; a thing with more pictures uses the rest of the row
    // The lower object of a figure: what a map's marks call its lower part are this many rows at its feet.
    static constexpr int lowerPart=16;
    // 1 or 2 by the size of the picture; 0: no sheet of a figure.
    static constexpr int times(int w,int h) {return w==width&&h==height?1:w==2*width&&h==2*height?2:0;}
    struct Cell {
        int row=0,column=0;
        bool mirrored=false;
        int x(int times=1) const {return times*(first+pitch*column);}
        int y(int times=1) const {return times*(first+pitch*row);}
    };
    // A direction of the field: 0 up, 1 down, 2 left, 3 right.
    static Cell walking(unsigned facing,int column) {return {facing==0?1:facing==1?0:2,column,facing==3};}
    // A cell by its number, five a row.
    static constexpr Cell numbered(int cell,bool mirrored) {return {cell/walkColumns,cell%walkColumns,mirrored};}
    // Of the battle, by the number of Dimensions' own animation: 0 waits, 3 is weak, 9 has fallen.
    static constexpr Cell waits() {return {3,0,false};}
    static constexpr Cell kneels() {return {3,4,false};}
    static constexpr Cell lies() {return {5,0,false};}
};
struct Figure {
    std::string name;
    int ticks=1;
    std::vector<int> walk;
    // The column of the sheet to draw after `walked` steps of walking.
    int column(bool walking,int walked) const {return walking?walk[std::size_t(walked/ticks)%walk.size()]:0;}
};
// Throws with a sentence that names the table, the column or the row at fault.
Figure figureOf(const Tables&,std::size_t row);
// Which figure a row of the table `characters` has: the one its row of the table `outfits` names for that job, where the
// module has such a table and such a row, else its own (column `figure`). `job`: a row of the jobs' table, -1 none.
std::size_t figureRowOf(const Tables&,std::size_t character,int job=-1);
Figure figureOfCharacter(const Tables&,std::size_t character,int job=-1);
}
