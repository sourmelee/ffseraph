#include "battle_message.h"
#include "battle_main.h"
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit battle top-message boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(73);for(auto& word:b.words) word=random();return b;
}
void expectedText(BattleState& b,const std::string& text,int timer) {
    auto v=b.view();v.put8(0x7c6c,1);
    for(std::size_t i=0;i<text.size();++i) v.put8(0x7c6d+i,std::uint8_t(text[i]));
    v.put8(0x7c6d+text.size(),0);v.put32(0x7d70,std::uint32_t(timer));v.put32(0x7d74,UINT32_MAX);
}
void durations() {
    const std::array<std::array<int,3>,13> cases{{
        {32,30,60},{32,40,80},{1,1,1},{1,32,2},{17,2,2},{0,30,1},
        {-16,30,1},{INT32_MAX,2,1},{INT32_MAX,INT32_MAX,1},
        {0x40000008,4,2},{INT32_MIN,2,1},{INT32_MAX,1,134217727},{-1073741816,4,2}
    }};
    for(const auto& row:cases) {
        auto b=image();b.view().put32(0x7de4,std::uint32_t(row[0]));const auto before=b.words;
        require(battleTopMessageDuration(b,row[1])==row[2],"Positive message scale did not wrap signed32 multiplication, divide toward0 and clamp1");
        require(b.words==before,"Message-duration calculation mutated the BattleClass image");
    }
    for(int unit:{INT32_MIN,-32,0,32,INT32_MAX}) for(int duration:{INT32_MIN,-3,-2,-1,0}) {
        auto b=image();b.view().put32(0x7de4,std::uint32_t(unit));
        require(battleTopMessageDuration(b,duration)==duration,"Nonpositive StartTopMessage operands must retain their exact wait kind");
    }
}
void textOwner() {
    auto b=image();b.view().put32(0x7de4,32);auto expected=b;
    const std::string sneak="Sneak attack!";expectedText(expected,sneak,60);
    startBattleTopMessage(b,sneak,30);
    require(b.words==expected.words && battleTopMessageText(b)==sneak,
        "StartTopMessage must use its real active/text/timer/icon owner and preserve all unused bytes");
    const std::string full(255,'X');expectedText(expected,full,-1);
    startBattleTopMessage(b,full,-1);
    require(b.words==expected.words && battleTopMessageText(b)==full && !b.view().u8(0x7d6c),
        "Exactly255 text bytes plus final NUL must fit the original256-byte owner");
    expectedText(expected,"A",0);startBattleTopMessage(b,"A",0);
    require(b.words==expected.words && b.view().u8(0x7c6f)=='X' && battleTopMessageText(b)=="A",
        "Shorter message must preserve trailing bytes rather than clear the whole text owner");
    const auto retained=b.words;
    unsupported([&] {startBattleTopMessage(b,std::string(256,'Y'),30);});
    require(b.words==retained,"Oversized text partly installed or silently truncated a message");
    const std::string embedded("Sol\0ignored",11);expectedText(expected,"Sol",-2);
    startBattleTopMessage(b,embedded,-2);
    require(b.words==expected.words && battleTopMessageText(b)=="Sol","C-string copy must stop at the first embedded NUL");
    std::string nulAtLimit(800,'Z');nulAtLimit[255]='\0';expectedText(expected,std::string(255,'Z'),-3);
    startBattleTopMessage(b,nulAtLimit,-3);
    require(b.words==expected.words,"Bytes following the first bounded C-string NUL must not affect the copy");
    expectedText(expected,"",2);startBattleTopMessage(b,"",1);
    require(b.words==expected.words && battleTopMessageText(b)==std::string{},"Empty message retains an active bounded empty string");
    for(unsigned i=0;i<256;++i) b.view().put8(0x7c6d+i,'Q');const auto malformed=b.words;
    unsupported([&] {battleTopMessageText(b);});require(b.words==malformed,"Malformed read-only text query altered state");
    b.view().put8(0x7c6c,0);require(!battleTopMessageText(b),"Inactive old text must not be reconstructed as a visible message");
}
void timerBranches() {
    for(unsigned active:{0U,2U}) for(int timer:{INT32_MIN,-3,-2,-1,0,1,2,60,INT32_MAX}) {
        auto b=image();auto v=b.view();v.put8(0x7c6c,active);v.put32(0x7d70,std::uint32_t(timer));
        auto expected=b;
        if(active && timer<-2) expected.view().put32(0x7d70,std::uint32_t(timer)+1U);
        if(active && timer>0) {
            expected.view().put32(0x7d70,std::uint32_t(timer)-1U);
            if(timer==1) expected.view().put8(0x7c6c,0);
        }
        execBattleTopMessageTimer(b);
        require(b.words==expected.words,"Active-gated inline timer branch changed text/icon/wait or used the wrong signed transition");
    }
    auto b=image();startBattleTopMessage(b,"Touch wait",-2);const auto before=b.words;
    unsupported([&] {execBattleTopMessageTimer(b,true);});
    require(b.words==before,"Unwired touch-dismissal sound acknowledged or partially dismissed a message");
    unsigned sounds=0;auto expected=b;expected.view().put8(0x7c6c,0);
    execBattleTopMessageTimer(b,true,[&](int id) {
        require(id==1 && b.view().u8(0x7c6c)==1 && b.view().i32(0x7d70)==-2,
            "Touch dismissal must reserve SE1 before clearing the active byte");++sounds;
    });
    require(sounds==1 && b.words==expected.words,"Touch wait must clear only active byte while retaining timer/text/marker/wait flags");
    execBattleTopMessageTimer(b,true,[&](int) {++sounds;});require(sounds==1,"Inactive message replay must not reserve sound again");
    b.view().put32(0x7de4,32);startBattleTopMessage(b,"Sneak attack!",30);expected=b;
    expected.view().put32(0x7d70,59);execBattleTopMessageTimer(b);
    require(b.words==expected.words && b.view().i32(0x7d70)==59,"Live startup message must scale30 to60 and decrement to59 on its installation frame");
}
void waitProtocol() {
    BattleState b;auto v=b.view();v.put32(0x7de4,32);v.put32(0x7df4,0x100);
    startBattleTopMessage(b,"Sneak attack!",30);execBattleTopMessageTimer(b);
    require(v.i32(0x7d70)==59 && v.u8(0x7c6c) && v.u32(0x7df4)==0x100,
        "Message presentation must retain the scheduler wait bit on its installation frame");
    for(int remaining=59;remaining>0;--remaining) {
        require(v.i32(0x7d70)==remaining && pollBattleMainWait(b,{},{}),"Top-message wait must hold before that frame's countdown");
        execBattleTopMessageTimer(b);
        require(v.i32(0x7d70)==remaining-1 && v.u8(0x7c6c)==unsigned(remaining>1) && v.u32(0x7df4)==0x100,
            "Countdown must hide at zero while leaving wait consumption to the next gate");
    }
    require(!pollBattleMainWait(b,{},{}) && !v.u32(0x7df4),"First frame following timer completion must release phase1's scheduler wait");
    startBattleTopMessage(b,"Permanent",-1);v.put32(0x7df4,0x100);
    require(!pollBattleMainWait(b,{},{}) && !v.u32(0x7df4) && v.u8(0x7c6c),"Permanent message must release the wait while staying visible");
    startBattleTopMessage(b,"Zero",0);v.put32(0x7df4,0x100);
    require(pollBattleMainWait(b,{},{}),"Active zero-timer message retains the original waiting quirk");
    execBattleTopMessageTimer(b);require(v.u8(0x7c6c) && !v.i32(0x7d70),"Zero timer must not silently dismiss an active message");
    startBattleTopMessage(b,"Delayed touch",-3);v.put32(0x7df4,0x100);
    require(pollBattleMainWait(b,{},{}),"Negative timed touch wait must hold");
    execBattleTopMessageTimer(b);require(v.i32(0x7d70)==-2 && pollBattleMainWait(b,{},{}),"Negative delay must count up to the touch-wait sentinel");
    execBattleTopMessageTimer(b,true,[](int) {});
    require(!pollBattleMainWait(b,{},{}) && !v.u32(0x7df4),"Touched message must release the wait on the following gate");
}
}
int main() {
    try {
        durations();textOwner();timerBranches();waitProtocol();
        std::cout<<"4 grouped source/top-message/text/timer/wait contracts, 0 failures; no new ARM vectors\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
