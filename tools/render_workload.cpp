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
    const seraph::ImagePixels white{1,1,{255,255,255,255}};
    measure("battle_tint",[&](auto& frame,int i){
        seraph::BattleDrawCommand tint{-1,-1,0,0,{0,0,1,1},{0,0,640,384},0xbb361800U|unsigned(64+i)};
        seraph::drawBattleRectangle(frame,white,tint);
    });
    measure("scaled_actor",[&](auto& frame,int i){
        seraph::BattleDrawCommand actor{19,5,0,0,{0,0,300,280},{0,0,300,280},0xff52173eU};
        actor.transform=std::array<float,6>{1.2f,0,0,1.3f,float(i),7};
        seraph::drawBattleRectangle(frame,background,actor);
    });
    measure("scaled_effect",[&](auto& frame,int i){
        seraph::drawAffineEffectSprite(frame,background,{2,0,0,2,double(i),0},{0,0,256,160},0,0x90ad56a9U,0xffffffffU,2);
    });
    measure("rotated_effect",[&](auto& frame,int i){
        seraph::drawAffineEffectSprite(frame,background,{1.7,.825,-.825,1.7,155.,double(i)-90},
            {0,0,256,160},0,0x90ad56a9U,0xffffffffU,2);
    });
}
