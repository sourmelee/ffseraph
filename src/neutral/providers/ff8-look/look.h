#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Provider "ff8-look".
std::unique_ptr<Provider> makeFf8Look(const Tables&);
}
