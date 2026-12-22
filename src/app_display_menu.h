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
    screenFit,zoom,presentation,aspect,windowSize,fullscreen,battleZoom,battleZoomLevel,keepCombatants,
    fieldZoom,fieldZoomLevel,expandedField,uiLayout,uiScale,fractionalUi,safeMargin,
    fieldPerspective,battleLayout,back,count
};
enum class DisplayMenuEffect {none,fullscreen,windowSize,back};

inline std::string screenFitLabel(ScreenFit fit) {
    switch(fit){case ScreenFit::expanded:return "Expanded";case ScreenFit::pixelPerfect:return "Pixel-perfect";
    case ScreenFit::pixelCrop:return "Pixel-perfect crop";case ScreenFit::custom:return "Custom (advanced rows)";default:return "Automatic";}
}
// One line under the Display list for the Screen fit and Zoom rows.
inline const char* displayMenuHint(int row,const PresentationSettings& p) {
    if(row==int(DisplayMenuRow::screenFit))switch(p.fit){
        case ScreenFit::automatic:return "Expanded on handhelds, pixel-perfect crop on TVs and PCs.";
        case ScreenFit::expanded:return "Fills the screen and shows more of the map.";
        case ScreenFit::pixelPerfect:return "Whole-number zoom with the full 640x384 picture, centred.";
        case ScreenFit::pixelCrop:return "Whole-number zoom; hides up to 10% of an edge, following the hero.";
        default:return "The rows below choose zoom, aspect and layout by hand.";
    }
    if(row==int(DisplayMenuRow::zoom))return "Auto picks the largest zoom that fits. Field and battle scenes only.";
    if(row>int(DisplayMenuRow::zoom)&&row<int(DisplayMenuRow::back)&&row!=int(DisplayMenuRow::windowSize)&&row!=int(DisplayMenuRow::fullscreen))
        return "Advanced: changing this sets Screen fit to Custom.";
    return "";
}
// automaticFit names what Automatic means on this screen.
inline std::vector<std::string> displayMenuLabels(const PresentationSettings& p,bool fullscreen,bool expanded,
                                                  ScreenFit automaticFit=ScreenFit::expanded,int automaticZoom=0) {
    const auto on=[](bool value){return std::string(value?"On":"Off");};
    const std::string window=p.windowWidth?std::to_string(p.windowWidth)+" x "+std::to_string(p.windowHeight):"Current";
    const std::string battleLevel=p.battleZoom==BattleZoomMode::fractional?presentationFractionText(p.battleFraction)+"x":std::to_string(p.battleScale)+"x";
    const std::string fieldLevel=p.fieldZoom==FieldZoomMode::fractional?presentationFractionText(p.fieldFraction)+"x":std::to_string(p.fieldScale)+"x";
    const std::string aspect=p.aspect==AspectPreset::automatic?"Auto (window)":p.aspect==AspectPreset::original5x3?"5:3 (Original)":aspectName(p);
    const std::string battleZoom=p.battleZoom==BattleZoomMode::autoCover?"Auto Cover":p.battleZoom==BattleZoomMode::autoFit?"Auto Fit":
        p.battleZoom==BattleZoomMode::manual?"Manual":"Fractional";
    const std::string fieldZoom=p.fieldZoom==FieldZoomMode::automatic?"Auto":p.fieldZoom==FieldZoomMode::manual?"Manual":"Fractional";
    const std::string fit=p.fit==ScreenFit::automatic?"Automatic ("+screenFitLabel(automaticFit)+")":screenFitLabel(p.fit);
    const std::string zoom=p.fitZoom?std::to_string(p.fitZoom)+"x":
        automaticZoom>0?"Auto ("+std::to_string(automaticZoom)+"x)":"Auto";
    return {"Screen fit    "+fit,"Zoom    "+std::string(p.fit==ScreenFit::custom?"Advanced rows":zoom),
        "Presentation    "+std::string(p.mode==PresentationMode::adaptive?"Adaptive":"Original"),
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
    const auto r=DisplayMenuRow(row);
    // The rows below Screen fit and Zoom are advanced: using one makes the
    // fit Custom, so it stays as chosen.
    if(r!=DisplayMenuRow::screenFit&&r!=DisplayMenuRow::zoom&&r!=DisplayMenuRow::windowSize&&
       r!=DisplayMenuRow::fullscreen&&r!=DisplayMenuRow::back&&r<DisplayMenuRow::count)p.fit=ScreenFit::custom;
    switch(r) {
    case DisplayMenuRow::screenFit:{
        constexpr ScreenFit order[]{ScreenFit::automatic,ScreenFit::expanded,ScreenFit::pixelPerfect,ScreenFit::pixelCrop,ScreenFit::custom};
        int index=0;for(int i=0;i<5;++i)if(order[i]==p.fit)index=i;
        p.fit=order[((index+delta)%5+5)%5];
        break;
    }
    case DisplayMenuRow::zoom:
        if(p.fit==ScreenFit::custom)p.fit=ScreenFit::automatic;
        p.fitZoom=((p.fitZoom+delta)%9+9)%9; // Auto, 1x to 8x
        break;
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
