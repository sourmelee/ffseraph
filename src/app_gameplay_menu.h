#pragma once
// Shared Gameplay options page (app shell). Player conveniences that are off
// by default; the original-exact behaviour is what you get untouched. See
// docs/PORTABILITY_DECISIONS.md.
//
// Game speed runs extra 30 Hz simulation steps per displayed frame. Every
// step still records its input, so journals, suspends and replays stay exact
// and saves need no marker: the game itself is unchanged, only how fast it
// is shown. Music keeps its normal tempo.
//
// Resume on launch opens the newest usable save at startup: a game file, the
// Quick Save or the automatic map-entry/idle checkpoint (the field recovery
// that both desktop frontends already write). Debug saves are never resumed.
//
// Encounters (Normal / Half / Off) and Text speed (Normal / Fast / Instant)
// DO change the game, so they are assists: the frontend applies them through
// a recorded StoryInput::Kind::assists (exact in journals and suspends), the
// runtime marks the session as assisted for good, saves carry the required
// ASST chunk, and legacy Replay States refuse such sessions.
#include "file_replace.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace seraph {
struct GameplayPreferences {
    int gameSpeed=1; // simulation steps per displayed frame: 1, 2 or 4
    bool resumeOnLaunch=false;
    int encounters=0; // assist: 0 normal, 1 half, 2 off
    int textSpeed=0;  // assist: 0 normal, 1 fast, 2 instant
    bool sceneSkip=false; // "Seen scene >>" fast-forward offered (owner: never on by default)
    bool developer=false; // Developer mode: debug tools, Replay States, technical stop pages
};
// StoryInput::Kind::assists amount for these preferences.
inline int gameplayAssistAmount(const GameplayPreferences& p){return p.encounters|(p.textSpeed<<4);}
inline constexpr std::array<int,3> gameplaySpeeds{1,2,4};

enum class GameplayMenuRow {gameSpeed,resumeOnLaunch,encounters,textSpeed,sceneSkip,developer,back,count};

inline int stepGameSpeed(int speed,int delta) {
    int index=0;
    for(int i=0;i<int(gameplaySpeeds.size());++i)if(gameplaySpeeds[i]==speed)index=i;
    const int n=int(gameplaySpeeds.size());
    return gameplaySpeeds[std::size_t(((index+delta)%n+n)%n)];
}
inline bool validGameSpeed(int speed) {
    for(const int value:gameplaySpeeds)if(value==speed)return true;
    return false;
}

inline std::vector<std::string> gameplayMenuLabels(const GameplayPreferences& p) {
    return {"Game speed    "+std::to_string(p.gameSpeed)+"x",
        "Resume on launch    "+std::string(p.resumeOnLaunch?"On":"Off"),
        "Encounters    "+std::string(p.encounters==0?"Normal":p.encounters==1?"Half":"Off"),
        "Text speed    "+std::string(p.textSpeed==0?"Normal":p.textSpeed==1?"Fast":"Instant"),
        "Seen-scene skip    "+std::string(p.sceneSkip?"On":"Off"),
        "Developer mode    "+std::string(p.developer?"On":"Off"),"Back"};
}
// Footer line for the selected row.
inline const char* gameplayMenuHint(int row) {
    switch(GameplayMenuRow(row)) {
    case GameplayMenuRow::gameSpeed:return "Changes only how fast the game is shown.";
    case GameplayMenuRow::resumeOnLaunch:return "Opens your newest save or checkpoint at startup.";
    case GameplayMenuRow::encounters:case GameplayMenuRow::textSpeed:return "Assist: changes the game; saves are marked Assisted.";
    case GameplayMenuRow::sceneSkip:return "Offers fast-forward through scenes you have already seen.";
    case GameplayMenuRow::developer:return "Shows debug tools and technical details.";
    default:return "Everything here is off by default.";
    }
}
// Returns false for Back; the frontend closes the page.
inline bool adjustGameplayMenu(GameplayPreferences& p,int row,int delta) {
    switch(GameplayMenuRow(row)) {
    case GameplayMenuRow::gameSpeed:p.gameSpeed=stepGameSpeed(p.gameSpeed,delta);return true;
    case GameplayMenuRow::resumeOnLaunch:p.resumeOnLaunch=!p.resumeOnLaunch;return true;
    case GameplayMenuRow::encounters:p.encounters=((p.encounters+delta)%3+3)%3;return true;
    case GameplayMenuRow::textSpeed:p.textSpeed=((p.textSpeed+delta)%3+3)%3;return true;
    case GameplayMenuRow::sceneSkip:p.sceneSkip=!p.sceneSkip;return true;
    case GameplayMenuRow::developer:p.developer=!p.developer;return true;
    default:return false;
    }
}

inline std::string serializeGameplayPreferences(const GameplayPreferences& p) {
    return "FFSeraph gameplay 1\nspeed="+std::to_string(p.gameSpeed)+"\nresume="+(p.resumeOnLaunch?"1":"0")+
        "\nencounters="+std::to_string(p.encounters)+"\ntext="+std::to_string(p.textSpeed)+
        "\nskip="+(p.sceneSkip?"1":"0")+"\ndeveloper="+(p.developer?"1":"0")+"\n";
}
// Unknown keys and bad values fall back to the defaults.
inline GameplayPreferences parseGameplayPreferences(const std::string& text) {
    GameplayPreferences p;
    std::istringstream in(text);std::string line;
    if(!std::getline(in,line)||line.rfind("FFSeraph gameplay ",0)!=0)return p;
    while(std::getline(in,line)) {
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        const auto equals=line.find('=');if(equals==std::string::npos)continue;
        const auto key=line.substr(0,equals),value=line.substr(equals+1);
        if(key=="speed"&&value.size()==1&&value[0]>='0'&&value[0]<='9'&&validGameSpeed(value[0]-'0'))p.gameSpeed=value[0]-'0';
        else if(key=="resume"&&(value=="0"||value=="1"))p.resumeOnLaunch=value=="1";
        else if(key=="encounters"&&(value=="0"||value=="1"||value=="2"))p.encounters=value[0]-'0';
        else if(key=="text"&&(value=="0"||value=="1"||value=="2"))p.textSpeed=value[0]-'0';
        else if(key=="skip"&&(value=="0"||value=="1"))p.sceneSkip=value=="1";
        else if(key=="developer"&&(value=="0"||value=="1"))p.developer=value=="1";
    }
    return p;
}
inline GameplayPreferences loadGameplayPreferences(const std::filesystem::path& file) {
    std::ifstream in(file,std::ios::binary);if(!in)return {};
    std::string text((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    if(text.size()>4096)return {};
    return parseGameplayPreferences(text);
}
// Throws when the file cannot be written; callers report it.
inline void saveGameplayPreferences(const std::filesystem::path& file,const GameplayPreferences& p) {
    replaceFileContents(file,serializeGameplayPreferences(p),ReplaceOptions{},"Gameplay options");
}
}
