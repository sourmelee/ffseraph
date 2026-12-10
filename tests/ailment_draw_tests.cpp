#include "battle_ailment_draw.h"
#include "battle_hud.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
float number(std::uint32_t n){float f;std::memcpy(&f,&n,4);return f;}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
}
int main(int argc,char** argv){try{
    check(argc==3,"Expected native draw fixture and assets");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_AILMENT_DRAW_ARM_V1","Native basic status draw header");
    unsigned profiles=0,draws=0;std::optional<BattleAilmentAnimation> actual;bool compared=true;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;
        if(tag=='C'){check(compared,"All earlier draw requests compared");unsigned i,slot,clock,present,status,hidden,visible,busy,enabled,active,sequence,flip,n;std::array<unsigned,4> p;
            row>>i>>slot>>clock>>present>>status>>hidden>>visible>>busy>>enabled>>active>>sequence;for(auto& x:p)row>>x;row>>flip>>n;
            BattleState b;auto a=b.actor(slot);b.view().put32(0,clock);a.put8(0,present);a.put32(4,slot);a.put32(0xb4,status);a.put8(0xb9,hidden);a.put8(0x504,busy);a.put8(0x505,enabled);a.put8(0x834,active);a.put32(0x838,sequence);const auto before=b.words;
            actual=battleBasicAilmentDraw(b,slot,visible,{number(p[0]),number(p[1])},{number(p[2]),number(p[3])},flip);
            check(b.words==before&&unsigned(bool(actual))==n,"Read-only native status cardinality profile"+std::to_string(i));compared=!actual;++profiles;
        }else if(tag=='D'){std::array<unsigned,7> expected;for(auto& x:expected)row>>x;check(actual&&!compared,"Ordered native animation draw request");
            const std::array<unsigned,7> result{unsigned(actual->sequence),unsigned(actual->tick),bits(actual->position[0]),bits(actual->position[1]),bits(actual->position[2]),actual->flip,actual->color};
            check(result==expected,"Complete original animation sequence/tick/position/flip/color");compared=true;++draws;
        }else throw std::runtime_error("Unknown ailment draw row");check(bool(row),"Truncated draw fixture");
    }
    check(profiles==192&&compared,"Complete basic status draw matrix");const auto assets=prepareBattleHudAssets(argv[2]);unsigned rasters=0,pixels=0,cursePixels=0;
    std::array<std::array<bool,2>,11> reflected{};
    for(int sequence:{0,1,6,8,9})for(int tick=0;tick<240;++tick){BattleAilmentAnimation d{sequence,tick,{320,120,0},unsigned(tick&1)};
        ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4)};
        for(const auto& cmd:battleBasicAilmentSprites(d,assets.statusAnimation)){check(cmd.texture>=1&&cmd.texture<=4,"Original sysanm3 borrowed image binding");
            drawBattleBasicAilmentSprite(image,assets.images.at(cmd.texture-1).pixels,cmd);}
        const auto before=pixels;
        for(unsigned i=3;i<image.rgba.size();i+=4)if(image.rgba[i]){++pixels;if(sequence==6)++cursePixels;}++rasters;
        if(pixels!=before&&!reflected[sequence][d.flip]){
            ImagePixels back{640,384,std::vector<std::uint8_t>(640*384*4)};
            for(const auto& cmd:battleBasicAilmentSprites(d,assets.statusAnimation,true))
                drawBattleBasicAilmentSprite(back,assets.images.at(cmd.texture-1).pixels,cmd);
            for(int y=0;y<384;++y)for(int x=0;x<490;++x){
                const auto p=std::size_t(y*640+x)*4,q=std::size_t(y*640+489-x)*4;
                if(!std::equal(image.rgba.data()+p,image.rgba.data()+p+4,back.rgba.data()+q))
                    throw std::runtime_error("Back attack mirrors the status raster with its actor");
            }
            reflected[sequence][d.flip]=true;
        }
    }
    check(pixels>0&&cursePixels>0&&rasters==1200,"Retail overhead status animation produces pixels");
    for(int sequence:{0,1,6,8,9})check(reflected[sequence][0]&&reflected[sequence][1],
        "Each retail ailment specimen mirrors from both actor facings");
    std::cout<<profiles<<" original basic status draw profiles; "<<draws<<" complete read-only requests; "<<rasters<<" retail animation raster samples; "<<pixels<<" nontransparent pixels\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
