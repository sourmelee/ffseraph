#pragma once
// The bag: things by number, so many of each (any game).
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeItems(const Tables&);
}
