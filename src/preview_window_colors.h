#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace seraph {
using WindowCorners=std::array<std::uint32_t,4>;
enum class WindowPreset {seraph,android,mobile,charcoal,forest,custom};
inline constexpr std::array<const wchar_t*,6> windowPresetNames{
    L"FFSeraph default",L"Android default",L"Mobile default",L"Charcoal",L"Forest",L"Custom"};
inline constexpr std::array<WindowCorners,5> windowPresets{{
    {0x1f396c,0x1f396c,0x0c183a,0x0c183a},
    {0x3f4586,0x3f4586,0x4b4e7a,0x4b4e7a},
    {0x3838a0,0x3838a0,0x101058,0x101058},
    {0x383e48,0x383e48,0x13161d,0x13161d},
    {0x244e43,0x214b37,0x102824,0x0d2419}
}};
inline int windowChannel(std::uint32_t color,unsigned channel) {
    return int((color>>(16-8*channel))&255U);
}
inline std::uint32_t windowGradientColor(const WindowCorners& colors,int x,int y,int extent) {
    if(extent<=0)return colors[0];
    const int weights[]{(extent-x)*(extent-y),x*(extent-y),(extent-x)*y,x*y};
    const int divisor=extent*extent;
    std::uint32_t color=0;
    for(unsigned channel=0;channel<3;++channel){
        int value=divisor/2;
        for(unsigned corner=0;corner<colors.size();++corner)value+=windowChannel(colors[corner],channel)*weights[corner];
        color=(color<<8)|std::uint32_t(value/divisor);
    }
    return color;
}
struct WindowColors {
    std::filesystem::path file;
    WindowPreset preset=WindowPreset::seraph;
    WindowCorners custom=windowPresets[0];
    const WindowCorners& corners()const {return preset==WindowPreset::custom?custom:windowPresets.at(unsigned(preset));}
    void select(int delta){
        const int count=int(windowPresetNames.size());
        preset=WindowPreset((int(preset)+delta+count)%count);
    }
    void setChannel(unsigned corner,unsigned channel,int value){
        const auto current=corners();
        value=std::clamp(value,0,255);
        if(windowChannel(current.at(corner),channel)==value)return;
        custom=current;preset=WindowPreset::custom;
        const auto shift=16-8*channel;
        custom[corner]=(custom[corner]&~(255U<<shift))|(std::uint32_t(value)<<shift);
    }
    bool load(){
        if(file.empty()||!std::filesystem::exists(file))return true;
        std::ifstream in(file);std::string tag;unsigned id;WindowCorners colors{};
        if(!(in>>tag>>id)||tag!="FFSERAPH_WINDOW_COLORS_1"||id>=windowPresetNames.size())return false;
        for(auto& color:colors)if(!(in>>color)||color>0xffffffU)return false;
        if(in>>tag)return false;
        preset=WindowPreset(id);custom=colors;return true;
    }
    bool save()const {
        if(file.empty())return true;
        auto temp=file;temp+=L".tmp";
        std::ofstream out(temp,std::ios::trunc);
        out<<"FFSERAPH_WINDOW_COLORS_1 "<<unsigned(preset);
        for(auto color:custom)out<<' '<<color;
        out<<'\n';out.close();
        return out&&MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
};
inline WindowColors windowColors;
}
