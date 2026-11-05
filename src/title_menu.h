#pragma once
#include <algorithm>
namespace seraph {
inline constexpr int normalSaveSlots=3,debugSaveSlot=3,totalSaveSlots=4;
constexpr bool saveSlotAcceptsProfile(int slot,bool debug){return slot>=0&&slot<totalSaveSlots&&((slot==debugSaveSlot)==debug);}

enum class FrontPage {game,title,pause,load,save,overwrite,options,loading};
// The same controller drives keyboard, mouse and the presentation tests.
struct TitleMenu {
    FrontPage page=FrontPage::title,back=FrontPage::title;
    FrontPage optionsParent=FrontPage::title;
    int optionsRow=0;
    bool hasGame=false;
    bool hasQuickSave=false;
    int row=0,slot=0;
    int rows()const {
        switch(page){case FrontPage::title:return (hasGame?5:4)+int(hasQuickSave);case FrontPage::pause:return 6;
        case FrontPage::load:case FrontPage::save:return totalSaveSlots+1;
        case FrontPage::options:return 4;
        case FrontPage::overwrite:return 2;default:return 0;}
    }
    void move(int delta){const int n=rows();if(n)row=(row+delta+n)%n;}
    void open(FrontPage p){page=p;row=0;}
    bool playing()const{return page==FrontPage::game;}
};
}
