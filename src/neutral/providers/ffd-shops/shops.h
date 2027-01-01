#pragma once
#include "../../core/provider.h"
#include <memory>

namespace seraph::neutral {
std::unique_ptr<Provider> makeFfdShops(const Tables&);
namespace ffd {
// What a shop pays for one thing, -1 when it takes none: half the price, or 1 gil, as the thing's record says (bits 3 and 4).
// Equal, case for case, to the original program (FFOracle tests/fixtures/shop_oracle_vectors.json, by its tools/ffd_module_vectors.py).
constexpr long long shopPays(int price,unsigned flags) {return flags&8U?-1:flags&16U?1:price/2;}
}
}
