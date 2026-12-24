#pragma once
#include <algorithm>
namespace seraph {
inline constexpr int normalSaveSlots=30,debugSaveSlot=normalSaveSlots,totalSaveSlots=normalSaveSlots+1;
inline constexpr int saveRowsPerPage=5,gameFileRowsPerPage=3;
constexpr bool saveSlotAcceptsProfile(int slot,bool debug){return slot>=0&&slot<totalSaveSlots&&((slot==debugSaveSlot)==debug);}

enum class FrontPage {game,title,pause,load,save,overwrite,options,loading,display,controls,debug,debugScenario,storyInspector,stopHistory,battleInspector,retryBookmarks,checkpointCompare,windowColors,partyConfig,gameplay,saveTransfer,graphics,gameData};
// The same controller drives keyboard, mouse and the presentation tests.
struct TitleMenu {
    FrontPage page=FrontPage::title,back=FrontPage::title;
    FrontPage optionsParent=FrontPage::title;
    int optionsRow=0;
    bool hasGame=false;
    bool hasQuickSave=false;
    bool hasRecovery=false,hasDebugReturn=false,hasParkedScenario=false;
    bool replayStates=true; // Windows title's Load State row (Developer mode only)
    int row=0,slot=0;
    int rows()const {
        switch(page){case FrontPage::title:return (hasGame?5:4)+int(replayStates)+int(hasQuickSave)+int(hasRecovery);case FrontPage::pause:return 6+int(hasRecovery);
        case FrontPage::load:case FrontPage::save:return totalSaveSlots+1;
        case FrontPage::options:return 10; // Soundtrack, Volume, Sound, Display, Controls, Window Colors, Gameplay, Graphics, Game data, Back
        case FrontPage::partyConfig:return 4;
        case FrontPage::windowColors:return 6; // Preset, Corner, R, G, B, Back
        case FrontPage::display:return 19; // Screen fit and Zoom, then the advanced rows and Back
        case FrontPage::gameplay:return 7; // Speed, Resume, Encounters, Text speed, Seen-scene skip, Developer mode, Back
        case FrontPage::debug:return 14+int(hasDebugReturn||hasParkedScenario);
        case FrontPage::debugScenario:return 19;
        case FrontPage::storyInspector:return 2;
        case FrontPage::stopHistory:return 5;
        case FrontPage::battleInspector:return 4;
        case FrontPage::retryBookmarks:return 4;
        case FrontPage::checkpointCompare:return 5;
        case FrontPage::overwrite:return 2;default:return 0;}
    }
    void move(int delta){const int n=rows();if(n)row=(row+delta+n)%n;}
    bool slotList()const{return page==FrontPage::save || page==FrontPage::load;}
    int firstSaveRow(int pageSize=saveRowsPerPage)const{return row/pageSize*pageSize;}
    int lastSavePage(int pageSize=saveRowsPerPage)const{return totalSaveSlots/pageSize;}
    void moveSavePage(int delta,int pageSize=saveRowsPerPage){
        row=std::clamp(firstSaveRow(pageSize)/pageSize+delta,0,lastSavePage(pageSize))*pageSize;
    }
    void open(FrontPage p){page=p;row=0;}
    bool playing()const{return page==FrontPage::game;}
};
}
