#pragma once
// Text that is wider than its place. A row the cursor is not on ends in an
// ellipsis; the chosen row waits, scrolls to its end, waits, and starts over,
// so every name can be read in full. Presentation only.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

namespace seraph {
inline constexpr double textScrollWait=1000,textScrollRest=1200; // milliseconds before and after
inline constexpr double textScrollRate=30;                      // font pixels a second
// How far the text has moved, in font pixels, `ms` after its row was chosen;
// `over`: how much of it does not fit.
inline int textScrollOffset(double ms,int over){
    if(over<=0||ms<=textScrollWait)return 0;
    const double run=over*1000.0/textScrollRate;
    ms=std::fmod(ms,textScrollWait+run+textScrollRest);
    return ms<=textScrollWait?0:std::min(over,int(std::floor((ms-textScrollWait)*textScrollRate/1000)));
}
// The three dots of the ellipsis, one font pixel each with one between.
inline constexpr int ellipsisWidth=6;
// Bytes of `text` that fit in `room` beside the ellipsis; whole letters, and
// no space before the dots. width(prefix) measures in the unit of `room`.
template<class Width> std::size_t ellipsisLength(const std::string& text,int room,const Width& width){
    std::size_t kept=0;
    for(std::size_t i=0;i<text.size();){
        do ++i;while(i<text.size()&&(static_cast<unsigned char>(text[i])&0xc0U)==0x80U);
        if(width(text.substr(0,i))+ellipsisWidth>room)break;
        kept=i;
    }
    while(kept&&text[kept-1]==' ')--kept;
    return kept;
}
}
