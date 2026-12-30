#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
// Final Fantasy Dimensions: what items and spells do outside battle (door
// `uses`, docs/MODULES.md).
std::unique_ptr<Provider> makeFfdUse(const Tables&);
}
