#pragma once
// What the monsters of Final Fantasy IX do of themselves.
#include "../../core/battle.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Ai(const Tables&);
}
