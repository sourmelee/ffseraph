#pragma once
// Final Fantasy VII: experience, levels and what a level brings.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Levels(const Tables&);
}
