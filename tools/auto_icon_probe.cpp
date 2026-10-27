#include "battle_ailment_draw.h"
#include "battle_hud.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {void check(bool value,const char* text){if(!value)throw std::runtime_error(text);}}
int main(int argc,char** argv){try{
    check(argc==3,"Expected retail assets and output report");const auto assets=prepareBattleHudAssets(argv[1]);std::ofstream out(argv[2]);
    out<<"{\"scope\":\"Read-only retail animation adapter inspection. Every key is checked; both facing directions rasterize complete repeated cycles. No live mutation or native GPU parity claim.\",\"cases\":[";bool comma=false;
    for(int sequence:{3,10}){const auto& s=assets.statusAnimation->sequences.at(sequence);int duration=0;unsigned parts=0;
        for(const auto& key:s.keys){check(key.duration>0,"Original status animation duration");duration+=key.duration;
            for(const auto& p:key.parts){check(p.rotation==0&&p.flip>=0&&p.flip<=7,"Every retail status part has an owned rotation/flip");if(p.sprite<0)continue;
                const auto& frame=assets.statusAnimation->frames.at(p.sprite);const int image=assets.statusAnimation->imageReferences.at(frame.texture)[1];
                check(image>=0&&image<4,"Original borrowed status image binding");const auto& pixels=assets.images.at(image).pixels;
                check(frame.x>=0&&frame.y>=0&&frame.width>=0&&frame.height>=0&&frame.x+frame.width<=pixels.width&&frame.y+frame.height<=pixels.height,"All retail status source rectangles are in bounds");++parts;}}
        unsigned rasters=0,pixels=0;const int ticks=std::max(240,duration*2);check(ticks<10000,"Bounded original animation cycle");
        for(unsigned flip=0;flip<2;++flip)for(int tick=0;tick<ticks;++tick){const BattleAilmentAnimation d{sequence,tick,{80,40,0},flip};ImagePixels image{160,96,std::vector<std::uint8_t>(160*96*4)};
            for(const auto& c:battleBasicAilmentSprites(d,assets.statusAnimation))drawBattleBasicAilmentSprite(image,assets.images.at(c.texture-1).pixels,c);
            for(unsigned k=3;k<image.rgba.size();k+=4)pixels+=image.rgba[k]!=0;++rasters;}
        check(pixels>0&&parts>0,"Each retail automatic-status cycle produces pixels");if(comma)out<<',';comma=true;
        out<<"{\"sequence\":"<<sequence<<",\"keys\":"<<s.keys.size()<<",\"parts\":"<<parts<<",\"key_duration_sum\":"<<duration<<",\"ticks_per_facing\":"<<ticks<<",\"rasters\":"<<rasters<<",\"nontransparent_pixels\":"<<pixels<<'}';
        std::cout<<"ICON sequence="<<sequence<<" keys="<<s.keys.size()<<" parts="<<parts<<" rasters="<<rasters<<" pixels="<<pixels<<'\n';
    }out<<"]}\n";check(bool(out),"Write status animation evidence");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
