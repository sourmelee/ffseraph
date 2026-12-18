// The shared Gameplay options page (app_gameplay_menu.h). No game data needed.
#include "app_gameplay_menu.h"
#include "desktop_preferences.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
}

int main(int argc,char** argv) {
    try {
        check(argc==2,"usage: seraph_app_gameplay_menu_tests WORK_DIR");
        GameplayPreferences p;
        check(p.gameSpeed==1,"normal speed is the default");
        check(!p.resumeOnLaunch,"resume on launch is off by default");
        check(gameplayMenuLabels(p)==std::vector<std::string>{"Game speed    1x","Resume on launch    Off",
            "Encounters    Normal","Text speed    Normal","Seen-scene skip    Off","Developer mode    Off","Back"},"labels");
        check(!p.sceneSkip&&!p.developer,"Seen-scene skip and Developer mode are off by default (owner)");
        check(gameplayAssistAmount(p)==0,"no assists by default");
        check(adjustGameplayMenu(p,int(GameplayMenuRow::resumeOnLaunch),-1)&&p.resumeOnLaunch,"resume toggles");
        check(adjustGameplayMenu(p,0,1)&&p.gameSpeed==2,"right steps to 2x");
        check(adjustGameplayMenu(p,0,1)&&p.gameSpeed==4,"right steps to 4x");
        check(adjustGameplayMenu(p,0,1)&&p.gameSpeed==1,"right wraps to 1x");
        check(adjustGameplayMenu(p,0,-1)&&p.gameSpeed==4,"left wraps to 4x");
        check(!adjustGameplayMenu(p,int(GameplayMenuRow::back),1),"Back closes the page");

        check(parseGameplayPreferences(serializeGameplayPreferences(p)).gameSpeed==4&&
            parseGameplayPreferences(serializeGameplayPreferences(p)).resumeOnLaunch,"round trip");
        check(!parseGameplayPreferences("FFSeraph gameplay 1\nresume=yes\n").resumeOnLaunch,"bad resume value is off");
        {
            GameplayPreferences t;
            check(adjustGameplayMenu(t,int(GameplayMenuRow::sceneSkip),1)&&t.sceneSkip,"Seen-scene skip toggles");
            check(adjustGameplayMenu(t,int(GameplayMenuRow::developer),1)&&t.developer,"Developer mode toggles");
            const auto back=parseGameplayPreferences(serializeGameplayPreferences(t));
            check(back.sceneSkip&&back.developer,"Seen-scene skip and Developer mode round trip");
            check(!parseGameplayPreferences("FFSeraph gameplay 1\nspeed=2\n").developer,"Older files keep Developer mode off");
        }
        {
            GameplayPreferences a;
            check(adjustGameplayMenu(a,int(GameplayMenuRow::encounters),-1)&&a.encounters==2,"encounters wrap to Off");
            check(adjustGameplayMenu(a,int(GameplayMenuRow::textSpeed),1)&&a.textSpeed==1,"text speed steps to Fast");
            check(gameplayAssistAmount(a)==(2|(1<<4)),"assist amount packs encounters and text");
            const auto b=parseGameplayPreferences(serializeGameplayPreferences(a));
            check(b.encounters==2&&b.textSpeed==1,"assists round trip");
            check(parseGameplayPreferences("FFSeraph gameplay 1\nencounters=3\ntext=9\n").encounters==0&&
                parseGameplayPreferences("FFSeraph gameplay 1\nencounters=3\ntext=9\n").textSpeed==0,"bad assist values are normal");
        }
        check(parseGameplayPreferences("FFSeraph gameplay 1\r\nspeed=2\r\n").gameSpeed==2,"CRLF files");
        for(const char* bad:{"","speed=2\n","FFSeraph gameplay 1\nspeed=3\n","FFSeraph gameplay 1\nspeed=22\n",
            "FFSeraph gameplay 1\nspeed=-1\n"})
            check(parseGameplayPreferences(bad).gameSpeed==1,std::string("bad file falls back to normal speed: ")+bad);
        check(parseGameplayPreferences("FFSeraph gameplay 2\nspeed=4\nfuture=1\n").gameSpeed==4,"unknown keys are ignored");

        const auto file=std::filesystem::path(argv[1])/"gameplay-options-test.txt";
        std::filesystem::remove(file);
        check(loadGameplayPreferences(file).gameSpeed==1,"missing file gives defaults");
        const auto legacy=file.parent_path()/"legacy-gameplay-test.cfg";
        saveGameplayPreferences(legacy,p);
        const auto source=[&]{return desktopPreferenceSource(file,"legacy-gameplay-test.cfg");};
        check(source()==legacy&&loadGameplayPreferences(source()).gameSpeed==4,"legacy preferences ignored");
        saveGameplayPreferences(file,p);
        check(source()==file&&std::filesystem::exists(legacy),"current preference must win without deleting legacy");
        std::filesystem::remove(legacy);
        check(loadGameplayPreferences(file).gameSpeed==4&&loadGameplayPreferences(file).resumeOnLaunch,"saved preferences load");
        std::filesystem::remove(file);
        std::cout<<"app gameplay menu OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
