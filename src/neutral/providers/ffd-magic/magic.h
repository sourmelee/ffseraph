#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Final Fantasy Dimensions: the lists of spells a character has, one for each
// command of magic (docs/MODULES.md).
std::unique_ptr<Provider> makeFfdMagic(const Tables&);
}
