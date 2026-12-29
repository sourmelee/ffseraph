// Magic points (provider `mp`, door `mp`): a spell can be cast when there are
// as many as it costs, and what is left never falls below nothing. How many a
// character has at most is a value of the ruleset's growth, not of this.
//
// Equal to FFSentinel's tools/module_vectors.py (mp) on the vectors.
#include "mp.h"
#include <algorithm>

namespace seraph::neutral {
namespace {
class Mp final:public Provider,public PointsDoor {
public:
    const PointsDoor* points() const override {return this;}
    bool enough(const Character& c,int cost) const override {return c.mp>=cost;}
    void pay(Character& c,int cost) const override {c.mp=std::max(0,c.mp-cost);}
};
}
std::unique_ptr<Provider> makeMp(const Tables&){return std::make_unique<Mp>();}
}
