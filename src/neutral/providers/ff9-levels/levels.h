#pragma once
// Final Fantasy IX: levels and what they bring.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Levels(const Tables&);
}
