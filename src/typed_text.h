#pragma once
// Dialogue shown letter by letter, at the Config menu's message speed.
// Presentation only: the game owns whole pages (as the original does), so
// nothing here is saved, recorded or part of a replay.
#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <string>
#include <string_view>

namespace seraph {
// Letters per second for the message speeds 1 to 6. 1 shows whole pages at
// once, as the original does whatever the setting.
inline constexpr std::array<int,6> typedTextRates{0,120,60,40,25,15};

class TypedText {
public:
    // Once per 30 Hz step: the page on screen (0 for none), its letters, and
    // the message speed 0 to 5; `typed` false shows the page at once.
    void step(std::uint64_t page,int letters,int speed,bool typed){
        if(!page){page_=0;letters_=0;shown_=0;return;}
        if(page!=page_){page_=page;shown_=0;}
        letters_=letters;
        const int rate=typedTextRates[std::size_t(std::clamp(speed,0,int(typedTextRates.size())-1))];
        if(!typed||!rate)finish();
        else if(typing())shown_=std::min(letters_*30,shown_+rate);
    }
    bool typing()const{return page_&&shown_<letters_*30;}
    void finish(){shown_=letters_*30;}
    // How many letters to draw; INT_MAX once the page is complete.
    int limit()const{return typing()?shown_/30:INT_MAX;}
    static bool starts(char c){return (static_cast<unsigned char>(c)&0xc0U)!=0x80U;}
    static int letters(std::string_view text){return int(std::count_if(text.begin(),text.end(),starts));}
    // The part of `text` within `limit` letters, which it uses up.
    static std::string take(std::string_view text,int& limit){
        if(limit==INT_MAX)return std::string(text);
        std::size_t end=0;
        for(;end<text.size();++end)if(starts(text[end])){if(limit<=0)break;--limit;}
        return std::string(text.substr(0,end));
    }
private:
    std::uint64_t page_=0;
    int letters_=0,shown_=0; // shown_ in thirtieths of a letter
};
}
