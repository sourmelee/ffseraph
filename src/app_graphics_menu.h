#pragma once
// Options > Graphics (app shell): the menu look and font, and which Mobile
// asset categories replace the Android textures. Every category starts off, so a fresh install looks like
// Android until the player opts in. "Mobile assets" is the quick switch that
// F1 and the controller combo toggle; it keeps the chosen categories.
//
// The Mobile textures come from the launcher's import, either passed with
// --artwork-overlay or exported beside the game data as FFSeraph-data/mobile.
#include "file_replace.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace seraph {
enum class MobileCategory {characters,monsters,tilesets,battleBackgrounds,battleEffects,fieldEffects,menus,count};
inline constexpr std::size_t mobileCategoryCount=std::size_t(MobileCategory::count);
struct MobileCategoryInfo {const char* label;const char* prefix;const char* key;};
// Prefixes are the texture names the converter writes (fldchr12_3.png ...).
inline constexpr std::array<MobileCategoryInfo,mobileCategoryCount> mobileCategories{{
    {"Characters","fldchr","characters"},
    {"Monsters","mon","monsters"},
    {"Tilesets","mc","tilesets"},
    {"Battle backgrounds","btlbg","battle-backgrounds"},
    {"Battle effects","efcimg","battle-effects"},
    {"Field effects","feimg","field-effects"},
    {"Menus and HUD","sysimg","menus"},
}};
// The category of a texture file name or stem, or count when none applies.
inline MobileCategory mobileCategoryOf(std::string_view name) {
    std::size_t letters=0;
    while(letters<name.size()&&name[letters]>='a'&&name[letters]<='z')++letters;
    const auto prefix=name.substr(0,letters);
    for(std::size_t i=0;i<mobileCategoryCount;++i)
        if(prefix==mobileCategories[i].prefix)return MobileCategory(i);
    return MobileCategory::count;
}
using MobileCategoryMask=unsigned;
inline constexpr MobileCategoryMask allMobileCategories=(1U<<mobileCategoryCount)-1;
inline constexpr MobileCategoryMask mobileCategoryBit(MobileCategory c){return 1U<<unsigned(c);}

struct GraphicsPreferences {
    bool mobile=false;               // quick switch (F1, controller combo)
    MobileCategoryMask categories=0; // chosen categories
    int overlay=0;                   // frame-rate overlay: 0 off, 1 FPS, 2 FPS and timings
    // Two-screen devices (New 3DS, Wii U): the other screen shows the status
    // page, and swapScreens puts the game on the touch screen. The Wii U's
    // GamePad repeats the TV while statusScreen is off.
    // secondSleep blanks the status page after a minute without input.
    bool statusScreen=true,swapScreens=false,secondSleep=true;
    // The menu look (0 FFD, 1 Classic (Advance), 2 Pixel Remaster style; see
    // ui_look.h) and the menu font (0 PixelMplus12, 1 Press Start 2P, 2
    // Fusion Pixel 12, 3 the player's own font file), the same in every look.
    int look=0,font=0;
    bool animations=true; // menu motion: pages fade, windows open and close
    // What the renderer replaces right now.
    MobileCategoryMask active() const {return mobile?categories:0;}
    bool operator==(const GraphicsPreferences& o) const {
        return mobile==o.mobile&&categories==o.categories&&overlay==o.overlay&&
               statusScreen==o.statusScreen&&swapScreens==o.swapScreens&&secondSleep==o.secondSleep&&look==o.look&&font==o.font&&animations==o.animations;
    }
};

enum class GraphicsMenuRow {look,font,animations,mobile,first,last=first+int(mobileCategoryCount)-1,all,overlay,statusScreen,swapScreens,secondSleep,back,count};
inline constexpr std::array<const char*,3> menuLookLabels{"FFD","Classic (Advance)","Pixel Remaster style"};
inline constexpr int menuLookCount=int(menuLookLabels.size());
// twoScreens: the device has a second screen (New 3DS). fonts: the names of
// the fonts this install has, in GraphicsPreferences::font order.
inline std::vector<std::string> graphicsMenuLabels(const GraphicsPreferences& p,bool available,bool twoScreens=false,
    const std::vector<std::string>& fonts={"PixelMplus12"}) {
    const auto on=[](bool value){return std::string(value?"On":"Off");};
    std::vector<std::string> rows{std::string("Menu look    ")+menuLookLabels[std::size_t(std::clamp(p.look,0,menuLookCount-1))],
        "Font    "+(fonts.empty()?std::string("PixelMplus12"):fonts[std::size_t(std::clamp(p.font,0,int(fonts.size())-1))]),
        "Menu animations    "+on(p.animations),
        "Mobile assets    "+(available?on(p.mobile):std::string("Not found"))};
    for(std::size_t i=0;i<mobileCategoryCount;++i)
        rows.push_back(std::string(mobileCategories[i].label)+"    "+on(p.categories&(1U<<i)));
    rows.push_back(p.categories==allMobileCategories?"Turn all off":"Turn all on");
    rows.push_back("Frame rate    "+std::string(p.overlay==0?"Hidden":p.overlay==1?"FPS":"FPS and timings"));
    const std::string only="Two-screen devices";
    rows.push_back("Second screen    "+(twoScreens?on(p.statusScreen):only));
    rows.push_back("Swap screens    "+(twoScreens?on(p.swapScreens):only));
    rows.push_back("Second screen sleep    "+(twoScreens?std::string(p.secondSleep?"After 1 minute":"Never"):only));
    rows.push_back("Back");
    return rows;
}
inline const char* graphicsMenuHint(int row,bool available) {
    if(GraphicsMenuRow(row)==GraphicsMenuRow::look)return "Window frames, colours and menu layouts. Window colors still apply.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::font)return "The menu and dialogue font. Add your own as font.ttf beside your saves.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::animations)return "Pages fade and windows open and close, as in the classics.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::overlay)return "Shows frames per second and the time each frame takes.";
#ifdef __WIIU__
    if(GraphicsMenuRow(row)==GraphicsMenuRow::statusScreen)return "Status, party menu, shops and battle commands on the GamePad. Off: it repeats the TV.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::swapScreens)return "Plays on the GamePad; the status page moves to the TV.";
#endif
    if(GraphicsMenuRow(row)==GraphicsMenuRow::statusScreen)return "Status page, party menu, shops and battle commands on the touch screen.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::swapScreens)return "Plays on the touch screen; the status page moves to the other screen.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::secondSleep)return "Turns the status page off after a minute without input; any button wakes it.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::back)return "Any mix of categories works. Missing textures stay Android.";
    if(!available)return "Export with Mobile assets in the launcher to use them here.";
    if(GraphicsMenuRow(row)==GraphicsMenuRow::mobile)return "Switches between Android and your Mobile choices (F1).";
    if(row>=int(GraphicsMenuRow::first)&&row<=int(GraphicsMenuRow::last))return "Uses the Mobile textures of this kind.";
    return "Any mix of categories works. Missing textures stay Android.";
}
// Returns false for Back; the frontend closes the page. fonts: how many
// fonts this install has.
inline bool adjustGraphicsMenu(GraphicsPreferences& p,int row,int delta,int fonts=1) {
    const auto r=GraphicsMenuRow(row);
    const int step=delta<0?-1:1;
    if(r==GraphicsMenuRow::look){p.look=((p.look+step)%menuLookCount+menuLookCount)%menuLookCount;return true;}
    if(r==GraphicsMenuRow::font){fonts=std::max(1,fonts);p.font=((std::clamp(p.font,0,fonts-1)+step)%fonts+fonts)%fonts;return true;}
    if(r==GraphicsMenuRow::animations){p.animations=!p.animations;return true;}
    if(r==GraphicsMenuRow::mobile){
        p.mobile=!p.mobile;
        if(p.mobile&&!p.categories)p.categories=allMobileCategories;
        return true;
    }
    if(row>=int(GraphicsMenuRow::first)&&row<=int(GraphicsMenuRow::last)){
        p.categories^=1U<<unsigned(row-int(GraphicsMenuRow::first));
        p.mobile=p.categories!=0;
        return true;
    }
    if(r==GraphicsMenuRow::overlay){p.overlay=((p.overlay+(delta<0?-1:1))%3+3)%3;return true;}
    if(r==GraphicsMenuRow::statusScreen){p.statusScreen=!p.statusScreen;return true;}
    if(r==GraphicsMenuRow::swapScreens){p.swapScreens=!p.swapScreens;return true;}
    if(r==GraphicsMenuRow::secondSleep){p.secondSleep=!p.secondSleep;return true;}
    if(r==GraphicsMenuRow::all){
        p.categories=p.categories==allMobileCategories?0:allMobileCategories;
        p.mobile=p.categories!=0;
        return true;
    }
    return false;
}
// The quick switch. With nothing chosen yet it turns every category on.
inline void toggleMobileAssets(GraphicsPreferences& p) {
    p.mobile=!p.mobile;
    if(p.mobile&&!p.categories)p.categories=allMobileCategories;
}

inline std::string serializeGraphicsPreferences(const GraphicsPreferences& p) {
    std::string out="FFSeraph graphics 1\nmobile="+std::string(p.mobile?"1":"0")+"\noverlay="+std::to_string(p.overlay)+
        "\nstatus-screen="+(p.statusScreen?"1":"0")+"\nswap-screens="+(p.swapScreens?"1":"0")+
        "\nsecond-sleep="+(p.secondSleep?"1":"0")+"\nlook="+std::to_string(p.look)+"\ntypeface="+std::to_string(p.font)+"\nanimations="+(p.animations?"1":"0")+"\n";
    for(std::size_t i=0;i<mobileCategoryCount;++i)
        out+=std::string("mobile-")+mobileCategories[i].key+"="+((p.categories>>i)&1U?"1":"0")+"\n";
    return out;
}
// Unknown keys and bad values fall back to the defaults.
inline GraphicsPreferences parseGraphicsPreferences(const std::string& text) {
    GraphicsPreferences p;
    std::istringstream in(text);std::string line;
    if(!std::getline(in,line)||line.rfind("FFSeraph graphics ",0)!=0)return p;
    while(std::getline(in,line)) {
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        const auto equals=line.find('=');if(equals==std::string::npos)continue;
        const auto key=line.substr(0,equals),value=line.substr(equals+1);
        if(key=="overlay"&&(value=="0"||value=="1"||value=="2")){p.overlay=value[0]-'0';continue;}
        if(key=="look"&&value.size()==1&&value[0]>='0'&&value[0]<='2'){p.look=value[0]-'0';continue;}
        if(key=="typeface"&&value.size()==1&&value[0]>='0'&&value[0]<='3'){p.font=value[0]-'0';continue;}
        // Until 0.3.7: 0 PixelMplus12, 1 Press Start 2P, 2 the player's own.
        if(key=="font"&&value.size()==1&&value[0]>='0'&&value[0]<='2'){p.font=value[0]=='2'?3:value[0]-'0';continue;}
        if(value!="0"&&value!="1")continue;
        if(key=="mobile")p.mobile=value=="1";
        else if(key=="animations")p.animations=value=="1";
        else if(key=="status-screen")p.statusScreen=value=="1";
        else if(key=="swap-screens")p.swapScreens=value=="1";
        else if(key=="second-sleep")p.secondSleep=value=="1";
        else for(std::size_t i=0;i<mobileCategoryCount;++i)
            if(key==std::string("mobile-")+mobileCategories[i].key){
                if(value=="1")p.categories|=1U<<i;else p.categories&=~(1U<<i);
            }
    }
    if(!p.categories)p.mobile=false;
    return p;
}
inline GraphicsPreferences loadGraphicsPreferences(const std::filesystem::path& file) {
    std::ifstream in(file,std::ios::binary);if(!in)return {};
    std::string text((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    if(text.size()>4096)return {};
    return parseGraphicsPreferences(text);
}
// Throws when the file cannot be written; callers report it.
inline void saveGraphicsPreferences(const std::filesystem::path& file,const GraphicsPreferences& p) {
    replaceFileContents(file,serializeGraphicsPreferences(p),ReplaceOptions{},"Graphics options");
}
}
