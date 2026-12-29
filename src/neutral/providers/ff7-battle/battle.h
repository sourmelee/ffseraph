#pragma once
// How a battle of Final Fantasy VII is worked out.
#include "../../core/battle.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Battle(const Tables&);
}
