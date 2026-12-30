#pragma once
// The provider `ffd-equipment` of the slot `equipment`: what a character of
// Final Fantasy Dimensions wears, written for the neutral core. Nothing of the
// sealed core is used.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFfdEquipment(const Tables&);
}
