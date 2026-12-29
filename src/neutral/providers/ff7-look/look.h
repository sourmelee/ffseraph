#pragma once
// A game's own look of the menus, from the module's table `look`.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Look(const Tables&);
}
