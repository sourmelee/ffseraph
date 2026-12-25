#pragma once
#include <algorithm>
#include <string>

namespace seraph {
// UTF-8 (msd text) to UTF-16 for the Windows text path. ASCII maps one to one, so every string the
// layout admitted before UTF-8 support converts exactly as the old byte widening did. A byte that
// does not start a well-formed sequence is widened as itself.
inline std::wstring utf8ToWide(const std::string& text) {
    std::wstring out;out.reserve(text.size());
    for(std::size_t i=0;i<text.size();) {
        const unsigned char c=static_cast<unsigned char>(text[i]);
        std::size_t n=c<0x80?1:c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:0;
        unsigned long cp=n==1?c:n==2?c&0x1fU:n==3?c&0x0fU:c&0x07U;
        bool ok=n>0&&i+n<=text.size();
        for(std::size_t k=1;ok&&k<n;++k) {
            const unsigned char t=static_cast<unsigned char>(text[i+k]);
            if((t&0xc0)!=0x80)ok=false;else cp=(cp<<6)|(t&0x3fU);
        }
        if(!ok) {out.push_back(wchar_t(c));++i;continue;}
        if(cp>=0x10000) {cp-=0x10000;out.push_back(wchar_t(0xd800+(cp>>10)));out.push_back(wchar_t(0xdc00+(cp&0x3ff)));}
        else out.push_back(wchar_t(cp));
        i+=n;
    }
    return out;
}
// What a line draws. A line break (10) or bell (7) has no glyph in the original's DrawString (FFOracle
// text_layout.md section 2), and the word wrap gives an empty line as a line break alone.
inline bool undrawn(char c) {return c=='\n'||c=='\a';}
inline std::string drawnText(std::string text) {
    text.erase(std::remove_if(text.begin(),text.end(),undrawn),text.end());
    return text;
}
}
