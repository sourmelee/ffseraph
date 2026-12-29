#pragma once
// The picture of a character on a page of the menu, from the module's own
// files: its face (faces/, the column `face` of the table `characters`)
// where it has one that fits, else its walking figure standing and looking
// at the player. Always dot for dot: a picture that is too large for its
// place is not shown there, never made smaller.
#include "../image_assets.h"
#include "module.h"
#include <map>
#include <optional>

namespace seraph::neutral {
class Portraits {
public:
    explicit Portraits(const Module& module):module_(module) {} // the module must outlive this
    // The best picture of that row of `characters` that is no larger, or nullptr.
    const ImagePixels* of(int character,int mostWidth,int mostHeight);
private:
    struct Pictures {ImagePixels face,figure;};
    const Module& module_;
    std::map<int,Pictures> read_;
};
// A picture without the clear dots around it; empty when every dot is clear.
ImagePixels trimmed(const ImagePixels&,int x,int y,int width,int height);
}
