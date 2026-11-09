#include <new>
#include "battle_models.h"
#include "battle_script_visual.h"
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
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected original attack-script palette fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_STRIKE_PALETTE_ARM_V1","Fixture header");
 PaletteControllers palette;BattleState battle;std::array<BattlePlayerModel,13> models;FieldEffects effects({},{},1,1,1);unsigned profile=0,profiles=0,states=0,restored=0,actors=0;
 while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;
  if(tag=='C'){unsigned kind,count,valid,result,color,rgba;row>>profile>>kind>>count>>valid>>result>>color>>rgba;palette={};battle={};models={};effects.~FieldEffects();new(&effects)FieldEffects({},{},1,1,1); /* reference members: not assignable */check(effects.objectPool.allocate()==0,"Native object handle");
   auto a=battle.actor(5);a.put8(0,1);a.put32(4,5);a.put32(0x14,1);a.put8(0x628,1);a.put64(0x648,1);a.put32(0xbc,result);a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x14c,32);
   battle.view().put32(0x7e9c,1);battle.view().put64(0x7ea0,battleActorHandle(5));models[5].singleImage=count!=0;if(!count)models[5].data=std::make_shared<BattleAnimation>();
   for(unsigned n=0;n<2;++n){const int texture=n?19:14;palette.loadImage(texture,true,1);palette.setOriginal(texture);if(!((valid>>n)&1))palette.releaseTexture(texture);if(n<count)models[5].textures.push_back(texture);}
   if(kind)setBattleScriptPaletteEffect(battle,0,1,kind,color,models,effects,palette);else setBattleScriptPaletteFade(battle,0,3,color,128,3,true,5,models,effects,palette);++profiles;
  }else if(tag=='A'||tag=='R'){std::string expected;row>>expected;if(tag=='R')setBattleStatusPalette(models[5],battle.actor(5),palette);
   check(hex(battle.actor(5).bytes())==expected,"Original actor image profile"+std::to_string(profile));++actors;
  }else if(tag=='P'){unsigned tick,texture;std::string controller,color;row>>tick>>texture>>controller>>color;const auto where=" profile"+std::to_string(profile)+" tick"+std::to_string(tick)+" texture"+std::to_string(texture);
   check(encode(palette.controller(texture))==controller,"Complete original controller"+where);check(encode(palette.texture(texture).color)==color,"Complete original texture"+where);++states;if(texture==19)palette.exec();
  }else if(tag=='Z'){unsigned texture;std::string controller,color;row>>texture>>controller>>color;check(encode(palette.controller(texture))==controller&&encode(palette.texture(texture).color)==color,"Original neutral restoration");++restored;
  }else throw std::runtime_error("Unknown palette fixture row");check(bool(row),"Truncated original palette fixture");
 }
 check(profiles==96&&states==4800&&actors==192&&restored==192,"Complete original attack-script palette matrix");
 std::cout<<"96 original palette profiles;4800 complete controller/texture frames;192 actor images;192 restored states matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
