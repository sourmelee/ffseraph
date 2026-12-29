#pragma once
// Final Fantasy VIII: refining, and what else the guardians have learned for the party.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf8Refine(const Tables&);
}
