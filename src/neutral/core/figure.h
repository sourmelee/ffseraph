#pragma once
// A walking figure of a module's field: its sheet (figures/NAME.png) and how
// the sheet is laid out, from a row of the module's table `figures`.
//
// A sheet has four rows of cells in the field's own order of directions (up,
// down, left, right). Column 0 stands; `walk` names the columns shown in turn
// while the figure walks, each for `ticks` steps of the game (30 a second).
// The foot is the place of a cell that stands on the middle of the lower edge
// of the figure's square.
#include "tables.h"
#include <string>
#include <vector>

namespace seraph::neutral {
struct Figure {
    std::string name;
    int cellWidth=0,cellHeight=0,footX=0,footY=0,ticks=1;
    std::vector<int> walk;
    // The column of the sheet to draw after `walked` steps of walking.
    int column(bool walking,int walked) const {return walking?walk[std::size_t(walked/ticks)%walk.size()]:0;}
};
// Throws with a sentence that names the table, the column or the row at fault.
Figure figureOf(const Tables&,std::size_t row);
// The figure of a row of the table `characters` (its column `figure`).
Figure figureOfCharacter(const Tables&,std::size_t character);
}
