#pragma once
// The clock of a battle of Final Fantasy IX.
#include "../../core/battle.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Atb(const Tables&);
}
