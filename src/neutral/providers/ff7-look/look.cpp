// The look of a module's menus (provider `ff7-look` of the slot `look`): the
// one row of the module's table `look`, and the table `menu_sounds`, which says
// what is heard when something happens in a menu. For Final Fantasy VII the builder
// cuts the frame and the hand from the disc's sheet of the window and reads
// the window's four colours from the main program; this code knows none of
// that and takes any module's table of these columns.
#include "look.h"
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-look";

class Ff7Look final:public Provider {
public:
    explicit Ff7Look(const Tables& t){
        const auto wrong=[](const std::string& what){throw std::runtime_error("The module's table \"look\" is wrong: "+what+".");};
        if(t.table("look").rows!=1)wrong("a module has one look, one row");
        const auto text=[&](const char* column){return reads(t,me,"look",column).text(0);};
        const auto ink=[&](const char* column){
            const auto& c=reads(t,me,"look",column);
            if(c.listSize(0)!=3)wrong(std::string(column)+" is not red, green and blue");
            return Ink{std::uint8_t(c.listValue(0,0)),std::uint8_t(c.listValue(0,1)),std::uint8_t(c.listValue(0,2))};
        };
        look_.name=text("name");look_.frame=text("frame");look_.hand=text("hand");
        look_.corner=int(reads(t,me,"look","corner").number(0));look_.inset=int(reads(t,me,"look","inset").number(0));
        if(look_.frame.empty()||look_.hand.empty())wrong("it names no picture for the frame or the hand");
        if(look_.corner<1||look_.inset>look_.corner)wrong("the filling begins outside the frame's corner");
        const auto& corners=reads(t,me,"look","corners");
        if(corners.listSize(0)!=12)wrong("corners are not four colours");
        for(std::size_t k=0;k<12;++k)look_.corners[k/3][k%3]=std::uint8_t(corners.listValue(0,k));
        look_.ink=ink("ink");look_.heading=ink("ink_heading");look_.dim=ink("ink_dim");
        if(reads(t,me,"look","ink_shadow").listSize(0)!=0)look_.shadow=ink("ink_shadow");
        const auto& event=reads(t,me,"menu_sounds","event");
        const auto& sound=reads(t,me,"menu_sounds","sound");
        for(std::size_t row=0;row<t.table("menu_sounds").rows;++row)look_.sounds.emplace_back(event.text(row),sound.text(row));
    }
    const Look* look() const override {return &look_;}
private:
    Look look_;
};
}
std::unique_ptr<Provider> makeFf7Look(const Tables& tables){return std::make_unique<Ff7Look>(tables);}
}
