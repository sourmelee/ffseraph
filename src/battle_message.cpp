#include "battle_message.h"
#include <algorithm>

namespace seraph {
std::int32_t battleTopMessageDuration(const BattleState& b,std::int32_t duration) {
    if(duration<=0) return duration;
    const auto product=std::uint32_t(b.view().i32(0x7de4))*std::uint32_t(duration);
    const auto signedProduct=product<=INT32_MAX?std::int64_t(product):std::int64_t(product)-0x100000000LL;
    // The source's negative +15 then arithmetic >>4 is signed /16 toward0.
    return std::int32_t(std::max<std::int64_t>(1,signedProduct/16));
}
void startBattleTopMessage(BattleState& b,std::string_view text,std::int32_t duration) {
    const auto nul=text.find('\0');const auto count=nul==std::string_view::npos?text.size():nul;
    if(count>=256) throw Unsupported("StartTopMessage text exceeds the original256-byte C-string owner");
    const auto timer=battleTopMessageDuration(b,duration);auto v=b.view();
    v.put8(0x7c6c,1);
    for(std::size_t i=0;i<count;++i) v.put8(0x7c6d+i,std::uint8_t(text[i]));
    v.put8(0x7c6d+count,0);v.put32(0x7d70,std::uint32_t(timer));v.put32(0x7d74,UINT32_MAX);
}
std::optional<std::string> battleTopMessageText(const BattleState& b) {
    const auto v=b.view();if(!v.u8(0x7c6c)) return {};
    std::string text;
    for(unsigned i=0;i<256;++i) {
        const auto byte=v.u8(0x7c6d+i);if(!byte) return text;
        text.push_back(char(byte));
    }
    throw Unsupported("Active battle top message lacks its original bounded NUL terminator");
}
void execBattleTopMessageTimer(BattleState& b,bool touchUp,const std::function<void(int)>& reserveSE) {
    auto v=b.view();if(!v.u8(0x7c6c)) return;
    const int timer=v.i32(0x7d70);if(timer==-1 || timer==0) return;
    if(timer==-2) {
        if(!touchUp) return;
        if(!reserveSE) throw Unsupported("Battle top-message touch dismissal requires original sound reservation");
        reserveSE(1);v.put8(0x7c6c,0);
    } else if(timer<-2) v.put32(0x7d70,v.u32(0x7d70)+1U);
    else {
        v.put32(0x7d70,v.u32(0x7d70)-1U);
        if(timer==1) v.put8(0x7c6c,0);
    }
}
}
