#pragma once
// Final Fantasy IV, Pixel Remaster: what is worn, and the numbers of battle that follow.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf4PixelEquipment(const Tables&);
}
