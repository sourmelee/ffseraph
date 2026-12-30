// Final Fantasy IX: the gauge of Trance.
//
// It is kept in a byte. A blow of a monster lets it grow by anything below
// the spirit, with High Tide by all of it; when it is full, Trance comes. A
// deed in Trance takes (300 - level) / spirit x 10 of it, half for one of two
// spells in a turn. Read in the battle program (800B81C4, 800B2988); equal to
// FFSentinel tools/ff9_flow.py (rage, acted).
#include "trance.h"
#include <algorithm>

namespace seraph::neutral {
namespace {
class Ff9Trance final:public Provider,public TranceDoor {
public:
    const TranceDoor* trance() const override {return this;}
    int full() const override {return 255;}
    int struck(int gauge,int spirit,bool most,const std::function<int(int)>& below) const override {
        return std::min(full(),gauge+(most?spirit:below(std::max(1,spirit))));
    }
    int costs(int level,int spirit,bool half) const override {
        const int n=(300-level)/std::max(1,spirit)*10&0xFF;
        return half?n>>1:n;
    }
};
}
std::unique_ptr<Provider> makeFf9Trance(const Tables&){return std::make_unique<Ff9Trance>();}
}
