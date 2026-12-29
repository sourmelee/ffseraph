#pragma once
// Final Fantasy IV, Pixel Remaster: experience, levels and what a level brings.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf4PixelLevels(const Tables&);
}
