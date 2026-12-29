#pragma once
// Magic points: what a spell costs is there or not, and is paid (any game).
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeMp(const Tables&);
}
