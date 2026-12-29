#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Provider "ff8-weapons".
std::unique_ptr<Provider> makeFf8Weapons(const Tables&);
}
