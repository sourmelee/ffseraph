#pragma once
// Shared Display menu (app shell, milestone G2). One list of rows and one
// adjustment rule for every frontend, so platforms cannot drift apart.
// Frontends draw the labels and apply the returned effect (full screen,
// window size) with their own window system.
#include "presentation.h"
#include <algorithm>
#include <string>
#include <vector>

namespace seraph {
enum class DisplayMenuRow {
    presentation,aspect,windowSize,fullscreen,battleZoom,battleZoomLevel,keepCombatants,
    fieldZoom,fieldZoomLevel,expandedField,uiLayout,uiScale,fractionalUi,safeMargin,
    fieldPerspective,battleLayout,back,count
};
enum class DisplayMenuEffect {none,fullscreen,windowSize,back};

inline std::vector<std::string> displayMenuLabels(const PresentationSettings& p,bool fullscreen,bool expanded) {
    const auto on=[](bool value){return std::string(value?"On":"Off");};
    const std::string window=p.windowWidth?std::to_string(p.windowWidth)+" x "+std::to_string(p.windowHeight):"Current";
    const std::string battleLevel=p.battleZoom==BattleZoomMode::fractional?presentationFractionText(p.battleFraction)+"x":std::to_string(p.battleScale)+"x";
    const std::string fieldLevel=p.fieldZoom==FieldZoomMode::fractional?presentationFractionText(p.fieldFraction)+"x":std::to_string(p.fieldScale)+"x";
    const std::string aspect=p.aspect==AspectPreset::automatic?"Auto (window)":p.aspect==AspectPreset::original5x3?"5:3 (Original)":aspectName(p);
    const std::string battleZoom=p.battleZoom==BattleZoomMode::autoCover?"Auto Cover":p.battleZoom==BattleZoomMode::autoFit?"Auto Fit":
        p.battleZoom==BattleZoomMode::manual?"Manual":"Fractional";
    const std::string fieldZoom=p.fieldZoom==FieldZoomMode::automatic?"Auto":p.fieldZoom==FieldZoomMode::manual?"Manual":"Fractional";
    return {"Presentation    "+std::string(p.mode==PresentationMode::adaptive?"Adaptive":"Original"),
        "Aspect ratio    "+aspect,"Window size    "+window,"Full screen    "+on(fullscreen),
        "Battle zoom    "+battleZoom,"Battle zoom level    "+battleLevel,"Keep combatants visible    "+on(p.battleVisibilitySafe),
        "Field zoom    "+fieldZoom,"Field zoom level    "+fieldLevel,"Expanded field view    "+on(expanded),
        "UI layout    "+std::string(p.uiLayout==UiLayoutMode::adaptive?"Adaptive":"Original"),
        "UI scale    "+std::to_string(p.uiScalePercent)+"%","Fractional UI    "+on(p.uiFractional),
        "Safe margin    "+std::to_string(p.safeMargin)+" px","Experimental field perspective    "+on(p.fieldPerspective),
        "Battle layout    "+std::string(p.classicBattleLayout?"Classic":"Adaptive"),"Back"};
}

// Applies one left/right (delta -1/+1) or confirm (+1) on a row.
inline DisplayMenuEffect adjustDisplayMenu(PresentationSettings& p,bool& fullscreen,bool& expanded,int row,int delta) {
    auto effect=DisplayMenuEffect::none;
    switch(DisplayMenuRow(row)) {
    case DisplayMenuRow::presentation:p.mode=p.mode==PresentationMode::adaptive?PresentationMode::original:PresentationMode::adaptive;break;
    case DisplayMenuRow::aspect:cycleAspect(p,delta);break;
    case DisplayMenuRow::windowSize:cycleWindowPreset(p,delta);effect=DisplayMenuEffect::windowSize;break;
    case DisplayMenuRow::fullscreen:fullscreen=!fullscreen;effect=DisplayMenuEffect::fullscreen;break;
    case DisplayMenuRow::battleZoom:cycleBattleZoomMode(p,delta);break;
    case DisplayMenuRow::battleZoomLevel:
        if(p.battleZoom==BattleZoomMode::fractional)p.battleFraction+=delta*presentationFractionStep;
        else{p.battleZoom=BattleZoomMode::manual;p.battleScale+=delta;}
        break;
    case DisplayMenuRow::keepCombatants:p.battleVisibilitySafe=!p.battleVisibilitySafe;break;
    case DisplayMenuRow::fieldZoom:cycleFieldZoomMode(p,delta);break;
    case DisplayMenuRow::fieldZoomLevel:
        if(p.fieldZoom==FieldZoomMode::fractional)p.fieldFraction+=delta*presentationFractionStep;
        else{p.fieldZoom=FieldZoomMode::manual;p.fieldScale+=delta;}
        break;
    case DisplayMenuRow::expandedField:expanded=!expanded;break;
    case DisplayMenuRow::uiLayout:p.uiLayout=p.uiLayout==UiLayoutMode::adaptive?UiLayoutMode::original:UiLayoutMode::adaptive;break;
    case DisplayMenuRow::uiScale:stepUiScale(p,delta);break;
    case DisplayMenuRow::fractionalUi:p.uiFractional=!p.uiFractional;break;
    case DisplayMenuRow::safeMargin:p.safeMargin=std::clamp(p.safeMargin+delta*8,0,presentationMaxSafeMargin);break;
    case DisplayMenuRow::fieldPerspective:p.fieldPerspective=!p.fieldPerspective;break;
    case DisplayMenuRow::battleLayout:p.classicBattleLayout=!p.classicBattleLayout;break;
    default:return DisplayMenuEffect::back;
    }
    p.sanitize();
    return effect;
}
}
