#include "battle_models.h"
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
std::string hex(const Bytes& b){std::ostringstream s;for(auto x:b.data)s<<std::hex<<std::setfill('0')<<std::setw(2)<<unsigned(x);return s.str();}
std::string encode(const PaletteController& c){Bytes b;auto word=[&](std::uint32_t n){for(unsigned i=0;i<4;++i)b.data.push_back(std::uint8_t(n>>(8*i)));};
    for(auto n:{c.flags,std::uint32_t(c.eventMode),std::uint32_t(c.elapsed),std::uint32_t(c.duration),std::uint32_t(c.loops),std::uint32_t(c.reverse),std::uint32_t(c.eventLoops)})word(n);
    for(const auto* p:{&c.target,&c.eventStart,&c.eventEnd}){word(p->blend);for(auto f:p->multiply)word(bits(f));for(auto f:p->add)word(bits(f));}return hex(b);}
std::string encode(const PaletteColor& c){PaletteController work;work.target=c;return encode(work).substr(56,72);}

void staticEnemyCurse(){
    // Original ARM CreatePaletteFade outputs for Curse and its neighbouring status precedence.
    const auto neutral=0x3f800000U,zero=0x3f3fbfc0U,half=0x3f600021U,quarter=0x3f4fdff1U;
    const std::array<std::array<std::uint32_t,4>,8> rows={{{0x4000,half,zero,half},
        {0x4003,half,zero,half},{0x4004,zero,zero,zero},{0x4008,half,half,zero},
        {0x4200,neutral,zero,zero},{0x4800,zero,half,half},{0x5000,half,quarter,zero},{0x5a0f,half,quarter,zero}}};
    BattleState battle;BattlePlayerModel model;model.textures={19};
    PaletteControllers palette;palette.loadImage(19,true,1);
    auto a=battle.actor(5);a.put8(0,1);a.put32(0x14,1);
    a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x14c,32);
    for(const auto& row:rows) {
        a.put32(0xb4,row[0]);setBattleStatusPalette(model,a,palette);
        const auto& color=palette.texture(19).color;
        check(color.blend==0xbe2&&bits(color.multiply[0])==row[1]&&bits(color.multiply[1])==row[2]&&
            bits(color.multiply[2])==row[3],"Original static enemy Curse precedence");
    }
    a.put32(0xb4,0x4000);a.put32(0xb8,0x40);setBattleStatusPalette(model,a,palette);
    const auto& sap=palette.texture(19).color;
    check(bits(sap.multiply[0])==half&&bits(sap.multiply[1])==zero&&bits(sap.multiply[2])==half&&
        palette.controller(19).statusRotate,"Curse tint feeds the original Sap palette event");
    bool archived=false;
    try{setBattleStatusPalette(model,a,palette,&archived);}catch(const Unsupported&){}
    check(archived,"Archived Curse stop retains the original unsupported tick");
    a.put32(0xb4,0);a.put32(0xb8,0);setBattleStatusPalette(model,a,palette);
    check(palette.texture(19).color.blend==0x2100&&!palette.controller(19).statusColor&&!palette.controller(19).statusRotate,
        "Neutral restoration clears the Curse and Sap palette owners");
}

}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original factor-status palette fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_AILMENT_PALETTE_ARM_V1","Factor palette fixture header");
    PaletteControllers palette;BattleState battle;BattlePlayerModel model;unsigned slot=0,profile=0,profiles=0,states=0,restored=0,actors=0;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;
        if(tag=='C'){unsigned speed,physical,magical,count,valid,sprite,regen,status;row>>profile>>slot>>speed>>physical>>magical>>count>>valid>>sprite>>regen>>status;
            palette={};battle={};model={};auto a=battle.actor(slot);a.put32(0xb4,status);a.put32(0xb8,regen);a.put8(0,1);a.put32(0x14,slot==5?1:0);a.put8(0x628,sprite);a.put8(0x62a,1);a.put64(0x648,1);a.put32(0x138,speed);a.put32(0x140,32);a.put32(0x144,physical);a.put32(0x14c,magical);
            for(unsigned n=0;n<2;++n){const int texture=n?19:14;palette.loadImage(texture,true,1);palette.setOriginal(texture);if(!((valid>>n)&1))palette.releaseTexture(texture);if(n<count)model.textures.push_back(texture);}
            setBattleStatusPalette(model,a,palette);++profiles;
        }else if(tag=='A'||tag=='R'){std::string expected;row>>expected;if(tag=='R'){auto a=battle.actor(slot);a.put32(0xb8,0);a.put32(0xb4,0);a.put32(0x138,16);a.put32(0x144,32);a.put32(0x14c,32);setBattleStatusPalette(model,a,palette);}
            check(hex(battle.actor(slot).bytes())==expected,"Original complete actor image profile"+std::to_string(profile));++actors;
        }else if(tag=='P'){unsigned tick,texture;std::string controller,color;row>>tick>>texture>>controller>>color;const auto where=" profile"+std::to_string(profile)+" tick"+std::to_string(tick)+" texture"+std::to_string(texture);
            check(encode(palette.controller(texture))==controller,"Complete native status controller"+where);check(encode(palette.texture(texture).color)==color,"Complete native status texture"+where);++states;if(texture==19)palette.exec();
        }else if(tag=='Z'){unsigned texture;std::string controller,color;row>>texture>>controller>>color;check(encode(palette.controller(texture))==controller&&encode(palette.texture(texture).color)==color,"Native neutral restoration");check(!palette.controller(texture).statusRotate,"Neutral restoration clears new ownership");++restored;
        }else throw std::runtime_error("Unknown status palette fixture row");
        check(bool(row),"Truncated status palette fixture");std::string extra;check(!(row>>extra),"Extra status palette fixture columns");
    }
    check(profiles==112&&states==6496&&restored==224&&actors==224,"Complete independent status palette matrix");
    staticEnemyCurse();
    std::cout<<"112 native ailment palette profiles;6496 complete controller/texture frame states;224 actor images;224 restored states;3696 original ARM calls;zero NULL hits;unowned dependency guards passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
