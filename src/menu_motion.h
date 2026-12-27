#pragma once
// Menu motion in the manner of the classic games: pages change through
// black, windows open and close from their middle line, the hand goes from
// row to row at once, and it blinks where a choice waits for another.
// Presentation only: the menus take input at once, and nothing here is
// saved or part of a replay.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>

namespace seraph {
// Milliseconds. The Pixel Remaster style moves faster than the other two.
struct MotionPace {double fadeOut,fadeIn,open,close;};
inline constexpr std::array<MotionPace,3> motionPaces{{{100,133,133,67},{100,133,133,67},{50,83,83,50}}};
inline constexpr double motionPatience=700; // how long a fade waits for its page
inline constexpr double motionHold=70;     // a window this briefly gone was not closed
inline constexpr double handBlink=267,handShown=183; // one blink of a waiting hand

class PageFade {
public:
    // The page about to be drawn, 0 for none; `kept`: a picture of the one
    // before is at hand and fades out first.
    void page(std::uint64_t key,double now,const MotionPace& pace,bool on,bool kept){
        if(key==key_)return;
        const bool fades=on&&key&&key_;
        key_=key;since_=fades?now:-1;asked_=now;kept_=kept;pace_=pace;
        if(!fades)kept_=false;
    }
    bool running(double now)const{return since_>=0&&now-since_<out()+pace_.fadeIn;}
    bool showsBefore(double now)const{return kept_&&running(now)&&now-since_<out();}
    // How black the picture is, 0 to 1.
    double dark(double now)const{
        if(!running(now))return 0;
        const double t=now-since_;
        return t<out()?t/out():1-(t-out())/pace_.fadeIn;
    }
    std::uint64_t key()const{return key_;}
    // The new page is not there yet: the picture stays black for it.
    void wait(double now){if(since_>=0&&now-since_>out()&&now-asked_<motionPatience)since_=now-out();}
private:
    double out()const{return kept_?pace_.fadeOut:0;}
    std::uint64_t key_=0;double since_=-1,asked_=0;bool kept_=false;MotionPace pace_{};
};

class WindowMotion {
public:
    using Rect=std::array<int,4>;
    // Count actual presentations. A slow draw alone never dismisses a window.
    void beginFrame(){++frame_;}
    // A window that is drawn now: what shows of it, all of it once open.
    Rect opened(int id,Rect r,double now,const MotionPace& pace,bool on){
        auto& w=windows_[id];
        if(!on){w={r,1,now,now,frame_};return r;}
        if(w.seen<0||(frame_-w.frame>1&&now-w.seen>motionHold+pace.close))
            w.part=0,w.moved=now-pace.open/4;
        w.frame=frame_;
        w.part=std::min(1.0,w.part+(now-w.moved)/pace.open);
        w.rect=r;w.seen=w.moved=now;
        return part(r,w.part);
    }
    bool whole(int id)const{const auto at=windows_.find(id);return at==windows_.end()||at->second.part>=1;}
    // A window that is not drawn now: what still shows of it as it closes.
    std::optional<Rect> closing(int id,double now,const MotionPace& pace,bool on){
        const auto at=windows_.find(id);
        if(at==windows_.end())return {};
        auto& w=at->second;
        const double gone=now-w.seen-motionHold;
        if(!on||w.part*pace.close<=gone){windows_.erase(at);return {};}
        return part(w.rect,w.part-std::max(0.0,gone)/pace.close);
    }
    void forget(int id){windows_.erase(id);}
    bool running(double now)const{
        return std::any_of(windows_.begin(),windows_.end(),[&](const auto& w){return (w.second.part<1||w.second.seen<now)&&now-w.second.seen<400;});
    }
private:
    std::uint64_t frame_=0;
    struct Window {Rect rect{};double part=0,seen=-1,moved=0;std::uint64_t frame=0;};
    static Rect part(Rect r,double p){
        const int h=std::clamp(int(std::lround(r[3]*p)),std::min(r[3],6),r[3]);
        return {r[0],r[1]+(r[3]-h)/2,r[2],h};
    }
    std::map<int,Window> windows_;
};

// A list a finger moves. It follows the finger, then rolls on and comes to
// rest on a whole row.
class ListRoll {
public:
    static constexpr double rate=0.0052; // slowing, per millisecond
    void hold(double offset,double now){held_=true;offset_=offset;samples_[0]=samples_[1]={now,offset};}
    void move(double offset,double now,double most){
        offset_=std::clamp(offset,0.0,most);
        if(now-samples_[1].time>=40){samples_[0]=samples_[1];samples_[1]={now,offset_};}
    }
    // The finger lets go: where the list will rest.
    void release(double now,double rowHeight,double most){
        const double span=now-samples_[0].time,speed=span>5&&now-samples_[1].time<90?(offset_-samples_[0].offset)/span:0;
        const double last=std::floor(most/rowHeight+0.5);
        target_=std::clamp(std::round((offset_+speed/rate)/rowHeight),0.0,last)*rowHeight;
        from_=offset_;since_=now;held_=false;
    }
    void step(double now){
        if(held_)return;
        offset_=target_-(target_-from_)*std::exp(-(now-since_)*rate);
        if(std::abs(target_-offset_)<0.6)offset_=target_;
    }
    bool held()const{return held_;}
    bool resting()const{return !held_&&offset_==target_;}
    double offset()const{return offset_;}
private:
    struct Sample {double time=0,offset=0;};
    std::array<Sample,2> samples_{};
    double offset_=0,target_=0,from_=0,since_=0;bool held_=false;
};
}
