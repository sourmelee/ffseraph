#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Provider "ff8-junction".
std::unique_ptr<Provider> makeFf8Junction(const Tables&);
}
