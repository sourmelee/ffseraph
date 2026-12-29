#pragma once
// Who acts when in a battle of Final Fantasy VII.
#include "../../core/battle.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Atb(const Tables&);
}
