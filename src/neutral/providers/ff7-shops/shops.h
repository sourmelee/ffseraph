#pragma once
// What the shops of Final Fantasy VII sell and what they pay.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Shops(const Tables&);
}
