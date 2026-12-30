#pragma once
// Final Fantasy IX: the battles that come to whoever walks.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Encounters(const Tables&);
}
