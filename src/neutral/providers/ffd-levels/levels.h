#pragma once
// The provider `ffd-levels` of the slot `growth`: Final Fantasy Dimensions'
// levels, written for the neutral core. Nothing of the sealed core is used.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFfdLevels(const Tables&);
}
