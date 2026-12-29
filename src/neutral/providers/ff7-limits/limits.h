#pragma once
// The limit breaks of Final Fantasy VII: the gauge, its levels, how a break is learned.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Limits(const Tables&);
}
