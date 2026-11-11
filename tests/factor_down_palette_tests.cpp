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
void guards(){
    for(unsigned field:{0x138U,0x140U,0x144U,0x14cU,0xb8U,0xc0U}){
        BattleState b;PaletteControllers p;BattlePlayerModel model;model.textures={14};p.loadImage(14,true,1);auto a=b.actor(0);a.put8(0,1);a.put8(0x628,1);a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x14c,32);
        if(field==0xb8||field==0xc0)continue; // Owned from 0.1.208.
        a.put32(field,17U);
        bool rejected=false;try{setBattleStatusPalette(model,a,p);}catch(const Unsupported&){rejected=true;}check(rejected,"Unowned status/factor palette dependency must remain a boundary");
    }
    BattleState b;PaletteControllers p;BattlePlayerModel model;b.actor(0).put8(0,1);b.actor(0).put8(0x62a,1);setBattleStatusPalette(model,b.actor(0),p);check(!b.actor(0).u8(0x62a),"Empty image list clears only native62a owner");
    p.loadImage(14,true,1);p.setStatusFactorRotate(14,0xffffffffU);p.resetEvent(14);check(!p.controller(14).statusRotate,"Original event reset releases new status owner");
    p.setMagicTargetRotate(14,0xff0000ffU);check(p.controller(14).magicRotate&&!p.controller(14).statusRotate,"Target palette keeps independent ownership");
    p.setStatusFactorRotate(14,0xffffffffU);check(p.controller(14).statusRotate&&!p.controller(14).magicRotate,"Status palette supersedes target owner");
}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original factor-status palette fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_FACTOR_DOWN_PALETTE_ARM_V1","Lowered-factor palette fixture header");
    PaletteControllers palette;BattleState battle;BattlePlayerModel model;unsigned slot=0,profile=0,profiles=0,states=0,restored=0,actors=0;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;
        if(tag=='C'){unsigned speed,attack,physical,magical,count,valid,sprite,state,act;row>>profile>>slot>>speed>>attack>>physical>>magical>>count>>valid>>sprite>>state>>act;
            palette={};battle={};model={};auto a=battle.actor(slot);a.put8(0,1);a.put32(0x14,slot==5?1:0);a.put8(0x628,sprite);a.put8(0x62a,1);a.put64(0x648,1);a.put32(0xb8,state);a.put32(0xc0,act);a.put32(0x138,speed);a.put32(0x140,attack);a.put32(0x144,physical);a.put32(0x14c,magical);
            for(unsigned n=0;n<2;++n){const int texture=n?19:14;palette.loadImage(texture,true,1);palette.setOriginal(texture);if(!((valid>>n)&1))palette.releaseTexture(texture);if(n<count)model.textures.push_back(texture);}
            setBattleStatusPalette(model,a,palette);++profiles;
        }else if(tag=='A'||tag=='R'){std::string expected;row>>expected;if(tag=='R'){auto a=battle.actor(slot);a.put32(0xb8,0);a.put32(0xc0,0);a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x14c,32);setBattleStatusPalette(model,a,palette);}
            check(hex(battle.actor(slot).bytes())==expected,"Original complete actor image profile"+std::to_string(profile));++actors;
        }else if(tag=='P'){unsigned tick,texture;std::string controller,color;row>>tick>>texture>>controller>>color;const auto where=" profile"+std::to_string(profile)+" tick"+std::to_string(tick)+" texture"+std::to_string(texture);
            check(encode(palette.controller(texture))==controller,"Complete native status controller"+where);check(encode(palette.texture(texture).color)==color,"Complete native status texture"+where);++states;if(texture==19)palette.exec();
        }else if(tag=='Z'){unsigned texture;std::string controller,color;row>>texture>>controller>>color;check(encode(palette.controller(texture))==controller&&encode(palette.texture(texture).color)==color,"Native neutral restoration");check(!palette.controller(texture).statusRotate,"Neutral restoration clears new ownership");++restored;
        }else throw std::runtime_error("Unknown status palette fixture row");
        check(bool(row),"Truncated status palette fixture");std::string extra;check(!(row>>extra),"Extra status palette fixture columns");
    }
    check(profiles==90&&states==5220&&restored==180&&actors==180,"Complete lowered-factor status palette matrix");guards();
    std::cout<<"90 original lowered-factor and state palette profiles: 5220 controller/texture frame states, 180 actor images and 180 restored texture states matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
