#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Provider "ff8-stocks".
std::unique_ptr<Provider> makeFf8Stocks(const Tables&);
}
