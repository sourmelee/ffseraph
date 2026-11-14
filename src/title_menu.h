#pragma once
#include <algorithm>
namespace seraph {
inline constexpr int normalSaveSlots=30,debugSaveSlot=normalSaveSlots,totalSaveSlots=normalSaveSlots+1;
inline constexpr int saveRowsPerPage=5;
constexpr bool saveSlotAcceptsProfile(int slot,bool debug){return slot>=0&&slot<totalSaveSlots&&((slot==debugSaveSlot)==debug);}

enum class FrontPage {game,title,pause,load,save,overwrite,options,loading,display,controls,debug,debugScenario};
// The same controller drives keyboard, mouse and the presentation tests.
struct TitleMenu {
    FrontPage page=FrontPage::title,back=FrontPage::title;
    FrontPage optionsParent=FrontPage::title;
    int optionsRow=0;
    bool hasGame=false;
    bool hasQuickSave=false;
    bool hasRecovery=false,hasDebugReturn=false,hasParkedScenario=false;
    int row=0,slot=0;
    int rows()const {
        switch(page){case FrontPage::title:return (hasGame?6:5)+int(hasQuickSave)+int(hasRecovery);case FrontPage::pause:return 6+int(hasRecovery);
        case FrontPage::load:case FrontPage::save:return totalSaveSlots+1;
        case FrontPage::options:return 6; // Soundtrack, Volume, Sound, Display, Controls, Back
        case FrontPage::display:return 16;
        case FrontPage::debug:return 6+int(hasDebugReturn||hasParkedScenario);
        case FrontPage::debugScenario:return 19;
        case FrontPage::overwrite:return 2;default:return 0;}
    }
    void move(int delta){const int n=rows();if(n)row=(row+delta+n)%n;}
    bool slotList()const{return page==FrontPage::save || page==FrontPage::load;}
    int firstSaveRow()const{return row/saveRowsPerPage*saveRowsPerPage;}
    int lastSavePage()const{return (totalSaveSlots/saveRowsPerPage);}
    void moveSavePage(int delta){
        row=std::clamp(firstSaveRow()/saveRowsPerPage+delta,0,lastSavePage())*saveRowsPerPage;
    }
    void open(FrontPage p){page=p;row=0;}
    bool playing()const{return page==FrontPage::game;}
};
}
