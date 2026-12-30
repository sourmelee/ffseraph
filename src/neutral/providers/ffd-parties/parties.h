#pragma once
// The provider `ffd-parties` of the slot `resources`: the parties and bags of
// Final Fantasy Dimensions, written for the neutral core. Nothing of the
// sealed core is used.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFfdParties(const Tables&);
}
