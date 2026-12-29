// The look of a module's menus with a pattern (provider `ff8-look` of the slot
// `look`): what ff7-look reads, and a picture laid over the whole window. For
// Final Fantasy VIII the builder cuts frame, hand and pattern from the disc's
// sheet of icons; this code takes any module's table of these columns.
#include "look.h"
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-look";

class Ff8Look final:public Provider {
public:
    explicit Ff8Look(const Tables& t){
        look_=readLook(t,me);
        look_.fill=reads(t,me,"look","fill").text(0);
        if(look_.fill.empty())throw std::runtime_error("The module's table \"look\" is wrong: it names no picture its windows are filled with.");
    }
    const Look* look() const override {return &look_;}
private:
    Look look_;
};
}
std::unique_ptr<Provider> makeFf8Look(const Tables& tables){return std::make_unique<Ff8Look>(tables);}
}
