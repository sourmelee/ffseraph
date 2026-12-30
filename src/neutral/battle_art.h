#pragma once
// The pictures of a battle out of a module's folder (FFSentinel
// docs/modules/format.md): the party from its sheets (figures/), the other
// side from monsters/ by the table `monster_pictures`, the place from
// backdrops/ by the table `backdrops`. A picture that is missing or damaged
// is left out; the screen then draws a plain shape.
#include "battle_page.h"
#include "module.h"
#include <map>
#include <string>
#include <tuple>
#include <utility>

namespace seraph::neutral {
class BattlePictures {
public:
    explicit BattlePictures(const Module& module):module_(module) {} // the module must outlive this
    const ImagePixels* pose(int character,int job,FigureSheet::Cell);
    const ImagePixels* monster(int monster);
    const ImagePixels* ground(int ground);
    BattleArt art(); // as the page asks for them
private:
    ImagePixels read(const char* folder,const std::string& name) const;
    std::string named(std::string_view table,std::string_view column,int number) const;
    const Module& module_;
    std::map<int,ImagePixels> sheets_;                      // by row of `figures`
    std::map<std::tuple<int,int,int>,ImagePixels> cells_;   // figure, row, column
    std::map<int,ImagePixels> monsters_,grounds_;
};
}
