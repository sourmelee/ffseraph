#include "provider.h"
#include <stdexcept>

namespace seraph::neutral {
Look readLook(const Tables& t,std::string_view provider,std::size_t row){
    Look look;
    const auto wrong=[](const std::string& what){throw std::runtime_error("The module's table \"look\" is wrong: "+what+".");};
    if(row>=t.table("look").rows)wrong("it has no row "+std::to_string(row+1));
    const auto text=[&](const char* column){return reads(t,provider,"look",column).text(row);};
    const auto ink=[&](const char* column){
        const auto& c=reads(t,provider,"look",column);
        if(c.listSize(row)!=3)wrong(std::string(column)+" is not red, green and blue");
        return Ink{std::uint8_t(c.listValue(row,0)),std::uint8_t(c.listValue(row,1)),std::uint8_t(c.listValue(row,2))};
    };
    look.name=text("name");look.frame=text("frame");look.hand=text("hand");
    look.corner=int(reads(t,provider,"look","corner").number(row));look.inset=int(reads(t,provider,"look","inset").number(row));
    if(look.frame.empty()||look.hand.empty())wrong("it names no picture for the frame or the hand");
    if(look.corner<1||look.inset>look.corner)wrong("the filling begins outside the frame's corner");
    const auto& corners=reads(t,provider,"look","corners");
    if(corners.listSize(row)!=12)wrong("corners are not four colours");
    for(std::size_t k=0;k<12;++k)look.corners[k/3][k%3]=std::uint8_t(corners.listValue(row,k));
    look.ink=ink("ink");look.heading=ink("ink_heading");look.dim=ink("ink_dim");
    if(reads(t,provider,"look","ink_shadow").listSize(row)!=0)look.shadow=ink("ink_shadow");
    const auto& event=reads(t,provider,"menu_sounds","event");
    const auto& sound=reads(t,provider,"menu_sounds","sound");
    for(std::size_t k=0;k<t.table("menu_sounds").rows;++k)look.sounds.emplace_back(event.text(k),sound.text(k));
    return look;
}
}
