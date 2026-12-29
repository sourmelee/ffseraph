#pragma once
// The provider `ffd-jobs` of the slot `abilities`: Final Fantasy Dimensions'
// jobs, written for the neutral core. Nothing of the sealed core is used.
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFfdJobs(const Tables&);
}
