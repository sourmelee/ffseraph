#pragma once
#include "preview_window_colors.h"
#include <array>
#include <string_view>

namespace seraph {
// The menu look: window frames and colours, default font and layouts.
// `ffd` is FFD's own look, `advance` follows the GBA Advance ports and
// `remaster` the Pixel Remasters. The frames are FFSeraph's own drawings.
enum class UiLook {ffd,advance,remaster};
inline constexpr std::array<std::string_view,3> uiLookNames{"FFD","Classic (Advance)","Pixel Remaster style"};
inline constexpr std::array<std::string_view,3> uiLookKeys{"ffd","advance","remaster"};
inline UiLook uiLook=UiLook::ffd;
// Each look's own window colours. A player's preset or custom colours win;
// the FFSeraph default preset stands for "the look's own".
inline const WindowCorners& uiLookCorners(){
    static constexpr WindowCorners advance{0x4c6ee0,0x4466d8,0x1a2a8c,0x162480},remaster{0x1a2452,0x1a2452,0x0b1030,0x0b1030};
    if(windowColors.preset==WindowPreset::seraph){
        if(uiLook==UiLook::advance)return advance;
        if(uiLook==UiLook::remaster)return remaster;
    }
    return windowColors.corners();
}
}
