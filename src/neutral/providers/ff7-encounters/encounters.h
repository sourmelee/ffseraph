#pragma once
// Final Fantasy VII: the battles that come to whoever walks.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf7Encounters(const Tables&);
}
