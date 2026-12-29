#pragma once
// Final Fantasy VII: weapon, armour and accessory, and the Materia slots of
// weapon and armour.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Equipment(const Tables&);
}
