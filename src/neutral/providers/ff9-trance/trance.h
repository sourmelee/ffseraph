#pragma once
// The gauge of Trance of Final Fantasy IX.
#include "../../core/battle.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Trance(const Tables&);
}
