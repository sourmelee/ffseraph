#pragma once
// Final Fantasy VIII: the junk shop, where weapons are made into others.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf8Remodel(const Tables&);
}
