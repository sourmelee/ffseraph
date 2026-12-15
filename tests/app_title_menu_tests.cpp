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
