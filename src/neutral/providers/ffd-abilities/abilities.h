#pragma once
// The provider `ffd-abilities` of the slot `abilities`: Final Fantasy
// Dimensions' abilities in cells, written for the neutral core. Nothing of the
// sealed core is used.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFfdAbilities(const Tables&);
}
