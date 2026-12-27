// Menu motion, long texts, button pictures and rolling lists. No game data.
#include "button_pictures.h"
#include "menu_motion.h"
#include "dialogue_layout.h"
#include "frame_pacing.h"
#include "text_fit.h"
#include <iostream>
#include <set>
#include <stdexcept>
using namespace seraph;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
int main(){try{
    {
        const auto measure=[](const std::string& line,int size){return TypedText::letters(line)*(size==11?5:6);};
        for(int width:{320,400,640,960,1280}){
            const auto page=dialogueLayout(width/2,232,width-16,20,16,"Sol",{"Where is he?","Here."},measure);
            check(page.message==DialogueLayout::Box{width/2-48,178,96,54},"Width follows the longest line and the bottom edge stays put");
            check(page.name==DialogueLayout::Box{page.message[0],150,33,26},"Speaker has a separate upper-left window");
            const auto answer=dialogueLayout(width/2,232,width-16,20,16,"",{"!"},measure);
            check(answer.message[2]==30&&answer.name[2]==0,"A short reply has no vacant name row");
        }
        const auto wrapped=dialogueLayout(100,160,60,20,16,"",{"one two","","123456\xc3\xa9"},measure);
        check(wrapped.lines==std::vector<std::string>{"one","two","","123456","\xc3\xa9"},"Words, authored blanks and whole UTF-8 letters");
        std::vector<std::string> speech{"Elgo:","A sentence."},system{"Level: 42","HP"};
        check(battleSpeaker(speech)=="Elgo"&&speech.size()==1&&battleSpeaker(system).empty(),"Only a dedicated speaker label is extracted");
    }
    {
        using Time=std::chrono::steady_clock::time_point;
        Time next{};
        check(scheduleFrame(Time{},next,true,1)==1&&scheduleFrame(Time{},next,true,1)==0,"No early frame");
        check(scheduleFrame(Time{}+gameTick*7,next,true,1)==7&&next==Time{}+gameTick*8,"Short delays preserve all game ticks");
        const auto suspended=Time{}+gameTick*600;
        check(scheduleFrame(suspended,next,true,1)==8&&next==suspended+gameTick,"Bound resume catch-up");
        check(scheduleFrame(next+gameTick*7,next,true,4)==2,"Fast-forward remains bounded");
        check(scheduleFrame(next+gameTick*7,next,false,1)==1,"Paused input never catches up");
    }
    {   // Long texts: whole letters before the dots, and a scroll that shows every pixel.
        const auto width=[](const std::string& t){int n=0;for(char c:t)n+=(c&0xc0)!=0x80;return n*6;};
        check(ellipsisLength("Yggdrasil: Middle Level",120,width)==19,"Letters before the dots");
        check(ellipsisLength("Assassin Dagger",62,width)==8,"No space before the dots");
        check(ellipsisLength("\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9",20,width)==4,"A letter of two bytes stays whole");
        check(ellipsisLength("Potion",4,width)==0,"No room at all");
        check(textScrollOffset(500,20)==0&&textScrollOffset(textScrollWait+500,20)==15&&textScrollOffset(5000,0)==0,"Scroll");
        int most=0,before=0;
        for(double t=0;t<textScrollWait+20*1000/textScrollRate+textScrollRest-1;t+=8){
            const int at=textScrollOffset(t,20);check(at>=before&&at<=20&&at-before<=1,"The scroll moves pixel by pixel");most=std::max(most,at);before=at;
        }
        check(most==20&&textScrollOffset(textScrollWait+20*1000/textScrollRate+textScrollRest+1,20)==0,"The scroll reaches the end and starts over");
    }
    for(const auto& pace:motionPaces){
        PageFade f;
        f.page(1,0,pace,true,false);check(!f.running(0)&&f.dark(0)==0,"The first page does not fade");
        f.page(2,1000,pace,true,true);check(f.running(1000)&&f.showsBefore(1000)&&f.dark(1000)==0,"The old page fades out first");
        check(f.dark(1000+pace.fadeOut/2)>0.4&&!f.showsBefore(1000+pace.fadeOut)&&f.dark(1000+pace.fadeOut)>0.99,"Black between the pages");
        check(!f.running(1000+pace.fadeOut+pace.fadeIn)&&f.dark(2000)==0,"The new page is clear");
        f.page(3,3000,pace,true,false);check(!f.showsBefore(3000)&&f.dark(3000)==1,"Without a picture of the old page the new one fades in");
        f.page(5,3500,pace,true,false);f.wait(3700);check(f.dark(3700)==1&&f.dark(3700+pace.fadeIn/2)<0.6,"It waits in black for a page that is not there yet");
        f.page(4,4000,pace,false,true);check(!f.running(4000),"Off means off");
        f.page(0,5000,pace,true,true);f.page(4,5000,pace,true,true);check(!f.running(5000),"The game's own scenes are left alone");
        for(double gap:{121.,138.,150.,500.,1000.}){
            WindowMotion slow;const std::array<int,4> box{10,276,620,100};
            slow.beginFrame();slow.opened(1,box,0,pace,true);
            for(int frame=1;frame<=6;++frame){
                slow.beginFrame();
                check(slow.opened(1,box,gap*frame,pace,true)==box,"An uninterrupted slow dialogue opens fully");
            }
            slow.beginFrame();slow.beginFrame();
            check(slow.opened(1,box,gap*6+500,pace,true)[3]==25,"Actual absence allows a fresh opening");
        }
        WindowMotion w;const std::array<int,4> r{10,20,200,80};
        auto now=w.opened(1,r,0,pace,true);check(now[3]>0&&now[3]<r[3]&&now[1]>r[1]&&now[2]==r[2]&&!w.whole(1),"A window opens from its middle line");
        int height=now[3];for(double t=8;t<pace.open+8;t+=8){now=w.opened(1,r,t,pace,true);check(now[3]>=height,"It only grows");height=now[3];}
        check(now==r&&w.whole(1),"It opens fully");
        check(w.opened(1,r,pace.open+60,pace,true)==r,"A short gap does not close it");
        const double seen=pace.open+60;
        const auto held=w.closing(1,seen+30,pace,true);check(held&&*held==r,"It waits before it closes");
        const auto half=w.closing(1,seen+motionHold+pace.close/2,pace,true);check(half&&(*half)[3]<r[3],"It closes");
        check(!w.closing(1,seen+motionHold+pace.close+1,pace,true)&&!w.closing(1,seen+500,pace,true),"It is gone");
        check(w.opened(1,r,seen+900,pace,true)[3]<r[3],"It opens again");
        check(w.opened(2,r,0,pace,false)==r&&!w.closing(2,1,pace,false),"No motion when off");
    }
    {   // A list under a finger.
        ListRoll l;l.hold(0,0);for(int i=1;i<=10;++i)l.move(i*8,i*16,1000);
        check(l.held()&&l.offset()==80,"The list follows the finger");
        l.release(160,20,1000);double at=l.offset();
        for(int t=160;t<3000&&!l.resting();t+=16){l.step(t);check(l.offset()>=at-1e-9,"It does not turn back");at=l.offset();}
        check(l.resting()&&std::fmod(l.offset(),20)==0&&l.offset()>=140&&l.offset()<=240,"It rolls on to a whole row");
        l.hold(100,5000);l.move(107,5100,1000);l.move(107,5400,1000);l.release(5500,20,1000);for(int t=5500;t<7000;t+=16)l.step(t);
        check(l.offset()==100,"A finger that stood still leaves the nearest row");
        l.hold(990,8000);l.move(1200,8016,1000);check(l.offset()==1000,"It ends at the last row");
    }
    {   // Every default binding has a picture of the size of a letter, and none look alike.
        using namespace buttons;
        std::set<std::vector<std::uint32_t>> seen;int pictures=0;
        const auto good=[&](const std::string& t,const std::string& name){
            check(!t.empty()&&any(t),"No picture: "+name);
            for(std::size_t i=0;i<t.size();i+=3){
                const auto c=at(t,i);if(!c){i-=2;continue;}
                const auto p=picture(c);++pictures;
                check(p.width>=9&&p.height==11&&p.rgba.size()==std::size_t(p.width)*11,"Picture size: "+name);
                for(int y=0;y<11;++y)check(!(p.rgba[std::size_t(y)*p.width]&255)&&!(p.rgba[std::size_t(y)*p.width+p.width-1]&255),"Pictures side by side touch: "+name);
            }
        };
        for(const auto& a:controlActions){
            if(a.key)good(key(a.key),"key "+std::to_string(a.key));
            if(a.pad)for(auto f:{Family::xbox,Family::playstation,Family::nintendo})good(pad(a.pad,f),"button "+std::to_string(a.pad));
        }
        for(unsigned bit=4;bit<16;++bit)for(auto f:{Family::xbox,Family::playstation,Family::nintendo}){
            const auto p=picture(padFirst+16*char32_t(f)+bit);check(p.width>0,"Every button has a picture");
            if(bit>=12&&f!=Family::nintendo)check(seen.insert(p.rgba).second,"Two buttons look alike");
        }
        for(auto t:{touchConfirm,touchCancel,touchMenu,touchPause})good(touch(t),"touch button");
        check(pad(desktop::padLeftShoulder|desktop::padStart,Family::xbox).size()==7,"A combination shows both buttons");
        check(pad(desktop::padDpadUp|desktop::padDpadDown,Family::xbox)==text(dpadFirst+3),"One D-pad shows two directions");
        check(key(';').empty()&&key(0).empty()&&pad(0,Family::xbox).empty(),"No picture: the name stays");
        check(!any("Tap / A")&&at(text(keyFirst+'Q'),0)==keyFirst+'Q',"Picture characters");
        std::cout<<pictures<<" button pictures\n";
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
