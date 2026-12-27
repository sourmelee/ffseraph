// On-screen pad layout and hit testing (touch_pad.h). No game data needed.
#include "touch_pad.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace seraph;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
bool overlap(const PixelRect& a,const PixelRect& b){
    return a.x<b.x+b.width&&b.x<a.x+a.width&&a.y<b.y+b.height&&b.y<a.y+a.height;
}
}
int main(){
    try{
        for(const auto& [w,h]:std::vector<std::pair<int,int>>{{640,480},{1280,720},{2400,1080},{1920,1080},{960,544},{854,480}}){
            const auto l=touchPadLayout(w,h);
            const std::string size=std::to_string(w)+"x"+std::to_string(h);
            check(l.cell>=40&&l.cell%4==0,size+": cells are whole multiples of 4 px and at least 40 px");
            const std::vector<PixelRect> parts{l.dpad,l.confirm,l.cancel,l.menu,l.pause};
            for(const auto& r:parts)check(r.x>=0&&r.y>=0&&r.x+r.width<=w&&r.y+r.height<=h,size+": controls stay on screen");
            for(std::size_t i=0;i<parts.size();++i)for(std::size_t j=i+1;j<parts.size();++j)
                check(!overlap(parts[i],parts[j]),size+": controls do not overlap");
            const int cx=l.dpad.x+l.dpad.width/2,cy=l.dpad.y+l.dpad.height/2,c=l.cell;
            check(touchHit(l,cx,cy)==TouchControl::none,size+": the D-pad centre is a dead zone");
            check(touchHit(l,cx,cy-c)==TouchControl::up&&touchHit(l,cx,cy+c)==TouchControl::down&&
                touchHit(l,cx-c,cy)==TouchControl::left&&touchHit(l,cx+c,cy)==TouchControl::right,size+": D-pad directions");
            check(touchHit(l,cx+c,cy-c+2)==TouchControl::right,size+": a corner takes the dominant axis");
            check(touchHit(l,l.confirm.x+1,l.confirm.y+1)==TouchControl::confirm&&touchHit(l,l.cancel.x+1,l.cancel.y+1)==TouchControl::cancel&&
                touchHit(l,l.menu.x+1,l.menu.y+1)==TouchControl::menu&&touchHit(l,l.pause.x+1,l.pause.y+1)==TouchControl::pause,size+": buttons");
            check(touchHit(l,w/2,h/2)==TouchControl::none,size+": the middle of the screen is free");
        }
        // A 20:9 phone in landscape with the 2x game picture centred: the pad
        // fits in the side bars and covers nothing (A26 screenshot, 15 December).
        {
            const PixelRect game{530,156,1280,768};
            const auto l=touchPadLayout(2340,1080,game);
            check(touchPadBeside(l,game),"2340x1080: the pad sits beside the game");
            for(const auto& r:{l.dpad,l.confirm,l.cancel,l.menu,l.pause})
                check(!overlap(r,game)&&r.x>=0&&r.x+r.width<=2340&&r.y>=0&&r.y+r.height<=1080,"2340x1080: no control covers the game");
            check(l.cell%4==0&&l.cell>=40&&l.cell<=1080/9,"2340x1080: smaller whole-pixel cells in the bars");
            check(l.pause.x+l.pause.width<=game.x&&l.pause.y<game.y,"2340x1080: II sits in the top-left bar");
            // The A26 window (2244 wide after the camera cutout) also fits.
            const PixelRect cut{482,156,1280,768};
            check(touchPadBeside(touchPadLayout(2244,1080,cut),cut),"2244x1080: the pad sits beside the game");
            // Narrow bars (a 1920-wide picture on 2244): full-size pad over the picture.
            const PixelRect wide{162,0,1920,1080};
            const auto over=touchPadLayout(2244,1080,wide);
            check(!touchPadBeside(over,wide)&&over.cell==1080/7/4*4,"2244x1080 with 162 px bars: full-size pad over the game");
            const auto narrow=touchPadLayout(1280,768,{0,0,1280,768});
            check(!touchPadBeside(narrow,{0,0,1280,768}),"Without bars the pad falls back to the corners");
            check(narrow.pause.x<640&&narrow.pause.y<384,"Over the game, II takes the top-left corner (the minimap keeps the top-right)");
        }
        for(int width:{320,400}){
            for(int top:{135,158,165}){
                const auto pad=aboveDialogue(touchPadLayout(width,240),top);
                for(auto r:{pad.dpad,pad.confirm,pad.cancel,pad.menu,pad.pause})
                    check(r.y>=0&&r.y+r.height<top,"Dialogue stays clear of landscape controls");
                check(touchHit(pad,pad.pause.x+1,pad.pause.y+1)==TouchControl::pause&&
                    touchHit(pad,pad.confirm.x+1,pad.confirm.y+1)==TouchControl::confirm&&
                    touchHit(pad,pad.cancel.x+1,pad.cancel.y+1)==TouchControl::cancel,
                    "Raised controls still accept touches");
            }
        }
        std::cout<<"touch_pad_tests passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"touch_pad_tests failed: "<<error.what()<<'\n';return 1;}
}
