#include "battle_render.h"
#include "field_effect_player.h"
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>

namespace {
using namespace seraph;

template<class Draw>
void measure(const char* name,Draw draw){
    constexpr int frames=120;
    const ImagePixels initial{640,384,std::vector<std::uint8_t>(640*384*4,114)};
    auto warm=initial;
    draw(warm,0);

    auto frame=initial;
    const auto start=std::chrono::steady_clock::now();
    for(int i=0;i<frames;++i)draw(frame,i);
    const auto elapsed=std::chrono::steady_clock::now()-start;

    std::uint64_t fingerprint=14695981039346656037ULL;
    for(auto byte:frame.rgba)fingerprint=(fingerprint^byte)*1099511628211ULL;
    std::cout<<name<<','<<frames<<','<<std::fixed<<std::setprecision(3)
        <<std::chrono::duration<double,std::milli>(elapsed).count()/frames
        <<','<<std::hex<<fingerprint<<std::dec<<'\n';
}
}

int main(){
    seraph::ImagePixels background{650,398,std::vector<std::uint8_t>(650*398*4)};
    for(std::size_t i=0;i<background.rgba.size();++i)
        background.rgba[i]=i%4==3?255:std::uint8_t(i/350+i/4);

    std::cout<<"workload,frames,ms_per_frame,pixel_fingerprint\n";
    measure("battle_background",[&](auto& frame,int i){
        const auto command=seraph::battleBackgroundDraw(background.width,background.height,i%11?2:1,5,{});
        seraph::drawBattleRectangle(frame,background,command);
    });
    measure("field_vignette",[](auto& frame,int){
        seraph::drawFieldVignette(frame,0,0,0x00000000,0x000000bf);
    });
}
