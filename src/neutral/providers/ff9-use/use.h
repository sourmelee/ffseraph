#pragma once
// What items and spells do outside battle in Final Fantasy IX.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFf9Use(const Tables&);
}
