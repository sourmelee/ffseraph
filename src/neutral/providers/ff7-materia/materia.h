#pragma once
// Final Fantasy VII: Materia in the slots of weapon and armour.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Materia(const Tables&);
}
