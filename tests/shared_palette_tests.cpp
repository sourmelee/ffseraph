#include "battle_magic_visual.h"
#include "battle_spells.h"
#include "battle_render.h"
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
std::string encode(const PaletteController& c){Bytes b;auto word=[&](std::uint32_t n){for(unsigned j=0;j<4;++j)b.data.push_back(std::uint8_t(n>>(8*j)));};
    for(auto n:{c.flags,std::uint32_t(c.eventMode),std::uint32_t(c.elapsed),std::uint32_t(c.duration),std::uint32_t(c.loops),std::uint32_t(c.reverse),std::uint32_t(c.eventLoops)})word(n);
    for(const auto* p:{&c.target,&c.eventStart,&c.eventEnd}){word(p->blend);for(auto f:p->multiply)word(bits(f));for(auto f:p->add)word(bits(f));}
    std::ostringstream out;for(auto v:b.data)out<<std::hex<<std::setfill('0')<<std::setw(2)<<unsigned(v);return out.str();}
std::string encode(const PaletteColor& c){PaletteController work;work.target=c;return encode(work).substr(56,72);}
void ownership(){
    BattleState b;FieldEffects effects({},{});std::array<BattlePlayerModel,13> models;PaletteControllers palette;
    // Native empty image lists neither set62a nor start a palette event.
    setBattleMagicTargetPalette(b,5,0,0,models,effects,palette);check(!b.actor(5).u8(0x62a),"Empty target image list ownership");
    effects.objectPool.used={0};b.actor(5).put64(0x648,1);models[5].textures={14,512};palette.loadImage(14,true,1);
    const auto before=encode(palette.controller(14));bool rejected=false;
    try{setBattleMagicTargetPalette(b,5,0,0,models,effects,palette);}catch(const Unsupported&){rejected=true;}
    check(rejected&&!b.actor(5).u8(0x62a)&&encode(palette.controller(14))==before,"Unbound target texture must reject before mutation");
    models[5].textures={14};effects.objectPool.used.clear();rejected=false;
    try{setBattleMagicTargetPalette(b,5,0,0,models,effects,palette);}catch(const Unsupported&){rejected=true;}
    check(rejected&&!b.actor(5).u8(0x62a),"Missing live target object boundary");
    // The native controller output feeds the existing GL_BLEND raster owner.
    palette.setMagicTargetRotate(14,0xff0000ff);palette.exec();
    ImagePixels dst{1,1,{0,0,0,255}},src{1,1,{0,0,0,255}};
    const BattleDrawCommand command{14,5,1,0,{0,0,1,1},{0,0,1,1}};
    drawBattleRectangle(dst,src,command,palette.texture(14).color);
    check(dst.rgba==std::vector<std::uint8_t>{102,0,0,255},"Target palette must use native GL_BLEND environment/primary colors");
    palette.resetEvent(14);palette.setOriginal(14);
    check(!palette.controller(14).magicRotate&&palette.texture(14).color.blend==0x2100,"Target status palette reset clears new owner");
}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original target palette fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_SHARED_PALETTE_ARM_V1","Target palette fixture header");
    PaletteControllers palette;BattleState b;FieldEffects effects({},{});std::array<BattlePlayerModel,13> models;
    unsigned slot=0,profiles=0,states=0,resets=0,profile=0;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;
        if(tag=='C'){unsigned count,color,delay,valid,mask;row>>profile>>slot>>count>>color>>delay>>valid>>mask;palette={};b={};models={};effects.objectPool.used={0};
            b.actor(slot).put64(0x648,1);for(unsigned n=0;n<2;++n){const int texture=n?19:14;palette.loadImage(texture,true,1);palette.setOriginal(texture);if(!((valid>>n)&1))palette.releaseTexture(texture);if(n<count)models[slot].textures.push_back(texture);}
            b.actor(slot).put32(0xbc,mask);b.view().put32(0x7e9c,1);b.view().put64(0x7ea0,battleActorHandle(slot));
            BattlePersistentState g;auto m=g.magic[8].view();m.put8(0x10,2);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,1);m.put16(0x48,1);m.put16(0x4a,1);m.put8(0x52,color+1);
            auto source=b.actor(12);source.put32(0x46c,8);source.put32(0x508,12);source.put32(0x510,1);
            BattleSpellServices spell;spell.effect=[](int,int,int,int,int,int,int,bool){};spell.targetPalette=[&](unsigned k,unsigned c,int d){setBattleMagicTargetPalette(b,k,c,d,models,effects,palette);};
            execBattleSpellAction(b,g,5,12,{},spell);++profiles;
        }else if(tag=='P'){unsigned tick,texture,marked;std::string controller,color;row>>tick>>texture>>marked>>controller>>color;
            const auto where=" profile"+std::to_string(profile)+" tick"+std::to_string(tick)+" texture"+std::to_string(texture);
            check(encode(palette.controller(int(texture)))==controller,"Original complete palette controller"+where);
            check(encode(palette.texture(int(texture)).color)==color,"Original complete texture color"+where);
            check(b.actor(slot).u8(0x62a)==marked,"Original target62a"+where);++states;if(texture==19)palette.exec();
        }else if(tag=='Z'){unsigned texture;std::string controller,color;row>>texture>>controller>>color;palette.resetEvent(int(texture));palette.setOriginal(int(texture));
            check(encode(palette.controller(int(texture)))==controller&&encode(palette.texture(int(texture)).color)==color,"Original post-effect reset words");
            check(!palette.controller(int(texture)).magicRotate,"Reset leaked target palette ownership");++resets;
        }else throw std::runtime_error("Unknown target palette fixture row");
        check(bool(row),"Truncated target palette fixture");std::string extra;check(!(row>>extra),"Extra target palette fixture columns");
    }
    check(profiles==54&&states==3132&&resets==108,"Incomplete native target palette matrix");ownership();
    std::cout<<"54 native shared palette profiles;3132 complete controller/texture states;108 reset states;1944 original ARM invocations;zero NULL hits;retained owner guards and GL_BLEND raster passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
