#pragma once
// What the shops of Final Fantasy IX sell, pay and make out of other things.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Shops(const Tables&);
}
