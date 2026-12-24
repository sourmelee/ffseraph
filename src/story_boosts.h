#pragma once
// Player boosts (Config and Options, Boosts): FFSeraph's own opt-in helpers.
// They change the game, so each change is a recorded StoryInput::Kind::boost
// (exact in journals and suspends), marks the session as Assisted for good
// and travels in the save's ASST chunk. Everything here off is original play.
#include <array>
#include <cstdint>

namespace seraph {
struct StoryBoosts {
    // Rates in percent. The original keeps such scales at GameClass +0x169d4
    // (EXP), +0x169d8 (gil) and +0x169dc (AP) and never changes them from 100.
    static constexpr int maxRate=10000;
    enum Id {experience,ability,gil,noDamage,freeMagic,fullGauge,oneHit,healAfter,saveAnywhere,reserveShare,settingCount,
        // One-time gifts: an input with no lasting setting.
        giftRestore=16,giftItems,giftGil,giftJobs,giftJobPoints,giftEnd};
    std::array<int,settingCount> values{100,100,100};
    int rate(Id id)const{return values[std::size_t(id)];}
    bool on(Id id)const{return values[std::size_t(id)]!=0;}
    static bool valid(int id,int value){
        if(id>=giftRestore&&id<giftEnd)return value==1;
        return id>=0&&id<settingCount&&value>=0&&value<=(id<=gil?maxRate:1);
    }
    bool original()const{return values==StoryBoosts{}.values;}
    unsigned flags()const{unsigned out=0;for(int i=noDamage;i<settingCount;++i)if(values[std::size_t(i)])out|=1U<<(i-noDamage);return out;}
    void setFlags(unsigned bits){for(int i=noDamage;i<settingCount;++i)values[std::size_t(i)]=int((bits>>(i-noDamage))&1U);}
    static constexpr unsigned knownFlags=(1U<<(settingCount-noDamage))-1U;
    // The recorded input: setting or gift, and its value.
    static int input(int id,int value){return (id<<16)|value;}
    friend bool operator==(const StoryBoosts& a,const StoryBoosts& b){return a.values==b.values;}
    friend bool operator!=(const StoryBoosts& a,const StoryBoosts& b){return !(a==b);}
};
}
