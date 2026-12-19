// The shared title rows (app_title_menu.h) that Windows and Linux show, and
// their agreement with the TitleMenu row count both frontends navigate with.
// No game data needed.
#include "app_title_menu.h"
#include "title_menu.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
}

int main() {
    try {
        const TitleState first{};
        check(playerTitleRows(first,false)==std::vector<TitleRow>{TitleRow::newGame,TitleRow::loadGame,TitleRow::more},
            "First launch must keep settings off the main list");
        check(playerTitleRows(first,true)==std::vector<TitleRow>{TitleRow::options,TitleRow::quit,TitleRow::back},
            "More offered a missing recovery");
        check(titleLabels(first)==std::vector<std::string>{"New Game","Load Game","Options","Quit"},"A first start shows only what can work");
        TitleState full{true,true,false,true,true};
        check(titleLabels(full)==std::vector<std::string>{"New Game","Load Game","Options","Resume","Quick Save unavailable",
            "Resume Field Recovery","Load State","Quit"},"Windows order with every row");
        full.quickSaveValid=true;
        check(titleLabel(TitleRow::quickSave,full)=="Continue Quick Save","A compatible Quick Save continues");
        for(int bits=0;bits<8;++bits){
            const TitleState windows{bool(bits&1),bool(bits&2),true,bool(bits&4),true};
            TitleMenu menu;menu.hasGame=windows.hasGame;menu.hasQuickSave=windows.hasQuickSave;menu.hasRecovery=windows.hasRecovery;
            check(int(titleRows(windows).size())==menu.rows(),"Windows navigation and its rows agree");
            auto shared=windows;shared.replayStates=false;
            const auto main=playerTitleRows(shared,false),extra=playerTitleRows(shared,true);
            check(main.back()==TitleRow::more&&extra.back()==TitleRow::back,"Title groups must link both ways");
            check((main.front()==TitleRow::resume)==shared.hasGame,"Resume belongs first when available");
            check(std::count(main.begin(),main.end(),TitleRow::quickSave)==int(shared.hasQuickSave),"Quick Save visibility");
            check(std::count(extra.begin(),extra.end(),TitleRow::recovery)==int(shared.hasRecovery),"Recovery visibility");
            const auto rows=titleRows(shared);
            check(std::find(rows.begin(),rows.end(),TitleRow::loadState)==rows.end(),"Replay States stay off the shared Linux title");
            check(rows.size()+1==titleRows(windows).size()&&rows.back()==TitleRow::quit,"Only Load State differs");
        }
        std::cout<<"app_title_menu_tests passed\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"app_title_menu_tests failed: "<<error.what()<<'\n';
        return 1;
    }
}
