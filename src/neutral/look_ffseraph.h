#pragma once
// FFSeraph's three looks draw their windows themselves; the hand that points
// is the game's own (docs/MODULES.md, rule 3). A module that brings no hand
// gets the one of Final Fantasy Dimensions where the player has it imported.
#include "../image_assets.h"
#include <filesystem>

namespace seraph::neutral {
// The hand from an imported Dimensions (the folder with boot_data.dat);
// empty when it is not there. This file's source is the one place of the
// neutral core that opens a file of the base game: sysimg0_0.png.
ImagePixels dimensionsHand(const std::filesystem::path& data);
}
