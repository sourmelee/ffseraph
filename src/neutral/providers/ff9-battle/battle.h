#pragma once
// The battles of Final Fantasy IX.
#include "../../core/battle.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Battle(const Tables&);
}
