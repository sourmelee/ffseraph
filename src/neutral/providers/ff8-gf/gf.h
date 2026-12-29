#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Provider "ff8-gf".
std::unique_ptr<Provider> makeFf8Gf(const Tables&);
}
