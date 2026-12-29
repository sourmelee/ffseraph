#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Provider "ff8-use".
std::unique_ptr<Provider> makeFf8Use(const Tables&);
}
