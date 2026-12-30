#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makePrismTraining(const Tables&);
}
