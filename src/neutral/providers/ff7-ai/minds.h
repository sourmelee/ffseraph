#pragma once
// What the monsters of Final Fantasy VII do of themselves.
#include "../../core/battle.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Ai(const Tables&);
}
