#include "provider.h"
#include <stdexcept>

namespace seraph::neutral {
Look readLook(const Tables& t,std::string_view provider){
    Look look;
    const auto wrong=[](const std::string& what){throw std::runtime_error("The module's table \"look\" is wrong: "+what+".");};
    if(t.table("look").rows!=1)wrong("a module has one look, one row");
    const auto text=[&](const char* column){return reads(t,provider,"look",column).text(0);};
    const auto ink=[&](const char* column){
        const auto& c=reads(t,provider,"look",column);
        if(c.listSize(0)!=3)wrong(std::string(column)+" is not red, green and blue");
        return Ink{std::uint8_t(c.listValue(0,0)),std::uint8_t(c.listValue(0,1)),std::uint8_t(c.listValue(0,2))};
    };
    look.name=text("name");look.frame=text("frame");look.hand=text("hand");
    look.corner=int(reads(t,provider,"look","corner").number(0));look.inset=int(reads(t,provider,"look","inset").number(0));
    if(look.frame.empty()||look.hand.empty())wrong("it names no picture for the frame or the hand");
    if(look.corner<1||look.inset>look.corner)wrong("the filling begins outside the frame's corner");
    const auto& corners=reads(t,provider,"look","corners");
    if(corners.listSize(0)!=12)wrong("corners are not four colours");
    for(std::size_t k=0;k<12;++k)look.corners[k/3][k%3]=std::uint8_t(corners.listValue(0,k));
    look.ink=ink("ink");look.heading=ink("ink_heading");look.dim=ink("ink_dim");
    if(reads(t,provider,"look","ink_shadow").listSize(0)!=0)look.shadow=ink("ink_shadow");
    const auto& event=reads(t,provider,"menu_sounds","event");
    const auto& sound=reads(t,provider,"menu_sounds","sound");
    for(std::size_t row=0;row<t.table("menu_sounds").rows;++row)look.sounds.emplace_back(event.text(row),sound.text(row));
    return look;
}
}
