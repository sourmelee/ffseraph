// The look of a module's menus (provider `ff7-look` of the slot `look`): the
// one row of the module's table `look`, and the table `menu_sounds`, which says
// what is heard when something happens in a menu. For Final Fantasy VII the builder
// cuts the frame and the hand from the disc's sheet of the window and reads
// the window's four colours from the main program; this code knows none of
// that and takes any module's table of these columns.
#include "look.h"

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-look";

class Ff7Look final:public Provider {
public:
    explicit Ff7Look(const Tables& t){
        look_=readLook(t,me);
    }
    const Look* look() const override {return &look_;}
private:
    Look look_;
};
}
std::unique_ptr<Provider> makeFf7Look(const Tables& tables){return std::make_unique<Ff7Look>(tables);}
}
