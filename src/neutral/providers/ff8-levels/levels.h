#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Provider "ff8-levels".
std::unique_ptr<Provider> makeFf8Levels(const Tables&);
}
