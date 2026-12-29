// The looks of a module's menus whose windows are filled with a pattern
// (provider `ff9-look` of the slot `look`): the rows of the module's table
// `look`, the first of them the one a game begins with, and the table
// `menu_sounds`. For Final Fantasy IX the builder has the game's own routines
// paint its grey and its blue window and cuts frame and pattern from them;
// this code knows none of that and takes any module's table of these columns.
#include "look.h"

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-look";

class Ff9Look final:public Provider {
public:
    explicit Ff9Look(const Tables& t){
        const auto one=[&](std::size_t row){auto look=readLook(t,me,row);look.fill=reads(t,me,"look","fill").text(row);return look;};
        look_=one(0);
        for(std::size_t row=1;row<t.table("look").rows;++row)look_.others.push_back(one(row));
    }
    const Look* look() const override {return &look_;}
private:
    Look look_;
};
}
std::unique_ptr<Provider> makeFf9Look(const Tables& tables){return std::make_unique<Ff9Look>(tables);}
}
