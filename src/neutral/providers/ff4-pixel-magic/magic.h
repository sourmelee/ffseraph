#pragma once
// Final Fantasy IV, Pixel Remaster: the commands, and the spells known from the start and by level.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf4PixelMagic(const Tables&);
}
