#pragma once
#include <chrono>
#include <algorithm>
#include <cstdint>

namespace seraph {
inline constexpr auto gameTick=std::chrono::nanoseconds(1000000000/30);
// Advance the deadline, never game state. Each due tick still runs through
// normal input, script, RNG and audio handling. Retain short overruns without
// moving the 30 Hz clock. Ignore unbounded debt after a suspend or file load.
template<class Time>
int scheduleFrame(Time now,Time& next,bool playing,int speed){
    if(now<next)return 0;
    const auto late=(now-next)/gameTick;
    const int limit=playing?std::max(1,8/std::max(1,speed)):1;
    const int due=1+int(std::min<std::int64_t>(limit-1,late));
    if(late>=limit)next=now+gameTick;
    else next+=gameTick*due;
    return due;
}
}
