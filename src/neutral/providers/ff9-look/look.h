#pragma once
// A module's looks of the menus with a pattern in the windows.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Look(const Tables&);
}
