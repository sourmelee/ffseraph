#pragma once
// The Boosts page (Options and Config): the player's opt-in helpers. The
// chosen settings live with the Gameplay preferences; the frontend applies
// them to the running game as recorded inputs (story_boosts.h).
#include "app_gameplay_menu.h"

namespace seraph {
enum class BoostMenuRow {experience,ability,gil,encounters,noDamage,freeMagic,fullGauge,oneHit,healAfter,saveAnywhere,reserveShare,
    giftRestore,giftItems,giftGil,giftJobs,giftJobPoints,back,count};
inline constexpr std::array<int,5> boostRates{0,50,100,200,400}; // percent
inline constexpr int boostSliderMost=100; // times

inline bool boostRateRow(int row){return row>=0&&row<=int(BoostMenuRow::gil);}
// The setting or gift of a row, or -1.
inline int boostOfRow(int row){
    if(boostRateRow(row))return row;
    if(row>=int(BoostMenuRow::noDamage)&&row<=int(BoostMenuRow::reserveShare))return StoryBoosts::noDamage+row-int(BoostMenuRow::noDamage);
    if(row>=int(BoostMenuRow::giftRestore)&&row<=int(BoostMenuRow::giftJobPoints))return StoryBoosts::giftRestore+row-int(BoostMenuRow::giftRestore);
    return -1;
}
inline std::string boostRateText(int percent){
    std::string t=std::to_string(percent/100);
    if(percent%100){auto part=std::to_string(100+percent%100).substr(1);while(part.back()=='0')part.pop_back();t+="."+part;}
    return t+"x";
}
inline const char* boostMenuLabel(int row){
    static constexpr std::array<const char*,std::size_t(BoostMenuRow::count)> labels{"EXP","AP","Gil","Random battles",
        "Party takes no damage","Magic costs no MP","ATB always full","One-hit kills","Full heal after battle","Save anywhere",
        "Reserves gain EXP and AP","Restore the party","99 of each usable item","Maximum gil","Unlock every job","99 JP for each member","Back"};
    return row>=0&&row<int(labels.size())?labels[std::size_t(row)]:"";
}
// "Label    value", like the other option pages.
inline std::vector<std::string> boostMenuLabels(const GameplayPreferences& p,bool back=true){
    std::vector<std::string> rows;
    for(int row=0;row<int(BoostMenuRow::count)-int(!back);++row){
        std::string text=boostMenuLabel(row);const int id=boostOfRow(row);
        if(boostRateRow(row))text+="    "+boostRateText(p.boosts.values[std::size_t(id)]);
        else if(row==int(BoostMenuRow::encounters))text+=p.encounters==0?"    Normal":p.encounters==1?"    Half":"    Off";
        else if(id>=0&&id<StoryBoosts::settingCount)text+=p.boosts.values[std::size_t(id)]?"    On":"    Off";
        rows.push_back(text);
    }
    return rows;
}
inline bool boostRowChanged(const GameplayPreferences& p,int row){
    if(row==int(BoostMenuRow::encounters))return p.encounters!=0;
    const int id=boostOfRow(row);
    return id>=0&&id<StoryBoosts::settingCount&&p.boosts.values[std::size_t(id)]!=StoryBoosts{}.values[std::size_t(id)];
}
inline const char* boostMenuHint(int row){
    switch(BoostMenuRow(row)){
    case BoostMenuRow::experience:return "Experience from battles. Push right past 4x for up to 100x.";
    case BoostMenuRow::ability:return "Ability points from battles. Push right past 4x for up to 100x.";
    case BoostMenuRow::gil:return "Gil from battles. Push right past 4x for up to 100x.";
    case BoostMenuRow::encounters:return "How often random battles start.";
    case BoostMenuRow::noDamage:return "Attacks and poison cannot lower the party's HP. Instant death and other status effects still work.";
    case BoostMenuRow::freeMagic:return "Spells and skills can be used without spending MP.";
    case BoostMenuRow::fullGauge:return "Party members can act as soon as their last action ends.";
    case BoostMenuRow::oneHit:return "Any damage defeats an enemy. This can skip what a boss does or says as its HP falls.";
    case BoostMenuRow::healAfter:return "HP, MP and status are restored after each battle won.";
    case BoostMenuRow::saveAnywhere:return "Save from the party menu on any map. Tents and cottages still need a save point.";
    case BoostMenuRow::reserveShare:return "Members who sit out a battle gain what the fighters gain.";
    case BoostMenuRow::giftRestore:return "Once, now: full HP and MP, no status effects, nobody fallen.";
    case BoostMenuRow::giftItems:return "Once, now: fills the bag with medicine, tents and throwing weapons.";
    case BoostMenuRow::giftGil:return "Once, now: 99,999,999 gil.";
    case BoostMenuRow::giftJobs:return "Once, now: every job of both parties can be chosen.";
    case BoostMenuRow::giftJobPoints:return "Once, now: job points to raise job levels with.";
    default:return "Everything here is off by default. Using any of it marks the save as Assisted.";
    }
}
enum class BoostMenuEffect {none,changed,slider,gift,back};
// Left and Right change a setting; Confirm (delta 0) steps it forward, asks
// for a gift or goes back. A rate pushed past its last step asks for the bar.
inline BoostMenuEffect adjustBoostMenu(GameplayPreferences& p,int row,int delta){
    const int id=boostOfRow(row);
    if(row==int(BoostMenuRow::encounters)){p.encounters=(p.encounters+(delta<0?2:1))%3;return BoostMenuEffect::changed;}
    if(boostRateRow(row)){
        auto& rate=p.boosts.values[std::size_t(id)];
        if(delta>=0){
            for(int step:boostRates)if(step>rate){rate=step;return BoostMenuEffect::changed;}
            return BoostMenuEffect::slider;
        }
        for(auto step=boostRates.rbegin();step!=boostRates.rend();++step)if(*step<rate){rate=*step;return BoostMenuEffect::changed;}
        return BoostMenuEffect::none;
    }
    if(id>=0&&id<StoryBoosts::settingCount){auto& on=p.boosts.values[std::size_t(id)];on=!on;return BoostMenuEffect::changed;}
    if(delta)return BoostMenuEffect::none;
    return id>=0?BoostMenuEffect::gift:BoostMenuEffect::back;
}
}
