#pragma once
// What is worn in Final Fantasy IX.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Equipment(const Tables&);
}
