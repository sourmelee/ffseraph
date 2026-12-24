// The shared Gameplay options page (app_gameplay_menu.h). No game data needed.
#include "app_boost_menu.h"
#include "typed_text.h"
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
            "Seen-scene skip    Off","Developer mode    Off","Back"},"labels");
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
            const auto adjust=[&](BoostMenuRow row,int delta){return adjustBoostMenu(a,int(row),delta);};
            check(boostMenuLabels(a).size()==std::size_t(BoostMenuRow::count)&&boostMenuLabels(a,false).size()+1==boostMenuLabels(a).size(),"boost rows");
            check(boostMenuLabels(a)[0]=="EXP    1x"&&boostMenuLabels(a)[4]=="Party takes no damage    Off","boost labels");
            check(adjust(BoostMenuRow::encounters,-1)==BoostMenuEffect::changed&&a.encounters==2,"encounters wrap to Off");
            check(gameplayAssistAmount(a)==2,"assist amount");
            auto& exp=a.boosts.values[StoryBoosts::experience];
            for(int want:{200,400})check(adjust(BoostMenuRow::experience,1)==BoostMenuEffect::changed&&exp==want,"rate steps up");
            check(adjust(BoostMenuRow::experience,1)==BoostMenuEffect::slider&&exp==400,"past 4x opens the bar");
            exp=3700;check(boostMenuLabels(a)[0]=="EXP    37x"&&adjust(BoostMenuRow::experience,-1)==BoostMenuEffect::changed&&exp==400,"left returns to 4x");
            for(int want:{200,100,50,0})check(adjust(BoostMenuRow::experience,-1)==BoostMenuEffect::changed&&exp==want,"rate steps down");
            check(adjust(BoostMenuRow::experience,-1)==BoostMenuEffect::none&&exp==0&&boostRateText(50)=="0.5x","rate stops at 0x");
            check(adjust(BoostMenuRow::reserveShare,0)==BoostMenuEffect::changed&&a.boosts.on(StoryBoosts::reserveShare)&&
                boostRowChanged(a,int(BoostMenuRow::reserveShare)),"a switch");
            check(adjust(BoostMenuRow::giftJobPoints,1)==BoostMenuEffect::none&&adjust(BoostMenuRow::giftJobPoints,0)==BoostMenuEffect::gift&&
                boostOfRow(int(BoostMenuRow::giftJobPoints))==StoryBoosts::giftJobPoints,"a gift needs Confirm");
            check(adjust(BoostMenuRow::back,0)==BoostMenuEffect::back,"boosts back");
            const auto b=parseGameplayPreferences(serializeGameplayPreferences(a));
            check(b.encounters==2&&b.boosts==a.boosts,"assists round trip");
            const auto bad=parseGameplayPreferences("FFSeraph gameplay 1\nencounters=3\ntext=2\nexp=10001\nap=-5\ngil=4x\nboosts=65535\n");
            check(bad.encounters==0&&bad.boosts.original(),"bad assist values are normal");
        }
        {
            TypedText t;const std::string page="Caf\xc3\xa9 ok";const int letters=TypedText::letters(page);
            check(letters==7,"letters, not bytes");
            t.step(1,letters,2,true);check(t.typing()&&t.limit()==2,"speed 3 is two letters a frame");
            int limit=4;check(TypedText::take(page,limit)=="Caf\xc3\xa9"&&limit==0,"a letter is never split");
            check(TypedText::take("more",limit).empty(),"the next line waits");
            for(int i=0;i<3;++i)t.step(1,letters,2,true);check(!t.typing(),"a page completes");
            t.step(2,letters,5,true);check(t.typing(),"the next page types");t.finish();check(!t.typing(),"Confirm completes it");
            t.step(2,letters,5,true);check(!t.typing(),"and it stays complete");
            t.step(3,letters,0,true);check(!t.typing(),"speed 1 is the original");
            t.step(4,letters,5,false);check(!t.typing(),"a page nobody waits on is whole");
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
