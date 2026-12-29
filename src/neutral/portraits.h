#pragma once
// The picture of a character on a page of the menu, as Dimensions' own menu
// has it: the figure as it waits in battle, looking left; on its knees with
// an eighth of its HP or less, lying with none. From the character's sheet
// (figures/, core/figure.h). Only who has no sheet is shown by a face (the
// column `face` of the table `characters`), where that fits. Always dot for
// dot: a picture that is too large for its place is not shown there, never
// made smaller.
#include "../image_assets.h"
#include "module.h"
#include "pages.h"
#include <map>
#include <optional>

namespace seraph::neutral {
class Portraits {
public:
    explicit Portraits(const Module& module):module_(module) {} // the module must outlive this
    // The picture of that row of `characters`, or nullptr when there is none or it is larger.
    const ImagePixels* of(int character,int mostWidth,int mostHeight,Condition=Condition::well);
private:
    struct Pictures {ImagePixels waits,kneels,lies,face;};
    const Module& module_;
    std::map<int,Pictures> read_;
};
// A picture without the clear dots around it; empty when every dot is clear.
ImagePixels trimmed(const ImagePixels&,int x,int y,int width,int height);
}
