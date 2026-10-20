#include "battle_render.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original static-attack palette fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_STATIC_ATTACK_FLASH_ARM_V1","Flash fixture header");
    unsigned profile,id,valid,frame,elapsed,duration,reverse,mode,delay;std::array<std::uint32_t,9> color;unsigned samples=0,profiles=0;
    std::unique_ptr<PaletteControllers> p;
    while(in>>profile>>id>>valid>>frame>>elapsed>>duration>>reverse>>mode>>delay){for(auto& n:color)check(bool(in>>n),"Truncated palette color");
        if(!frame){check(profile==profiles++,"Original profile ordering");p=std::make_unique<PaletteControllers>();p->loadImage(int(id),true,0);p->setOriginal(int(id));if(!valid)p->replaceTexture(int(id),false,0);p->setStaticAttackFlash(int(id));}
        check(bool(p) && frame==samples%8,"Original frame ordering");p->exec();const auto& c=p->controller(int(id));const auto& t=p->texture(int(id));
        check(c.elapsed==int(elapsed)&&c.duration==int(duration)&&unsigned(c.reverse)==reverse&&c.eventMode==int(mode)&&c.eventLoops==int(delay),"Static attack palette timing differs from original ARM");
        check(t.color.blend==int(color[0]),"Original flash blend mode");for(unsigned k=0;k<4;++k){check(bits(t.color.multiply[k])==color[1+k],"Original multiply color bits");check(bits(t.color.add[k])==color[5+k],"Original additive color bits");}
        check(!c.flags&&!c.loops&&c.target.multiply==std::array<float,4>{1,1,1,1}&&c.target.add==std::array<float,4>{0,0,0,1},"Flash changed unrelated change/base work");++samples;
        if(frame==7){p->resetEvent(int(id));p->setOriginal(int(id));p->exec();check(!p->controller(int(id)).eventMode,"Attack completion failed to restore neutral palette");}
    }
    check(in.eof()&&profiles==32&&samples==256,"All original static attack profiles/frames");
    // Original BindTexture color assignment plus GL_BLEND's texture equation.
    // Dark/bright texels, transparent edges, source alpha and command tint.
    const ImagePixels source{4,1,{0,0,0,255,64,128,192,255,255,255,255,0,60,120,180,128}};
    const BattleDrawCommand command{19,5,1,0,{0,0,4,1},{0,0,4,1},0xffffffffU};
    PaletteColor flash{0xbe2,{1,1,1,1},{0,0,0,1}};
    ImagePixels neutral{4,1,std::vector<std::uint8_t>(16)},normal=neutral;
    drawBattleRectangle(neutral,source,command,flash);drawBattleRectangle(normal,source,command);
    check(neutral.rgba==normal.rgba,"Flash's dark phase must retain source RGB and alpha");
    flash.add={1,1,1,1};ImagePixels white{4,1,std::vector<std::uint8_t>(16)};drawBattleRectangle(white,source,command,flash);
    check(white.rgba==std::vector<std::uint8_t>{255,255,255,255,255,255,255,255,0,0,0,0,128,128,128,128},"White flash must retain transparent edges and half alpha");
    auto tint=command;tint.color=0x804020ffU;ImagePixels tinted{4,1,std::vector<std::uint8_t>(16)};drawBattleRectangle(tinted,source,tint,flash);
    check(tinted.rgba[0]==255&&tinted.rgba[4]==223&&tinted.rgba[5]==159&&tinted.rgba[6]==87,"Original environment and primary tint order");
    flash.add[0]=0.5f;bool unsupportedRaster=false;try{drawBattleRectangle(tinted,source,command,flash);}catch(const Unsupported&){unsupportedRaster=true;}
    check(unsupportedRaster,"Unverified palette profile lost its raster boundary");
    PaletteControllers changed;changed.loadImage(19,true,0);changed.setChange(19,0,{120,130,140,255},0,1,true);bool rejected=false;try{changed.setStaticAttackFlash(19);}catch(const Unsupported&){rejected=true;}check(rejected&&!changed.controller(19).eventMode,"Unverified base palette must retain its boundary");
    std::cout<<"32 original static-attack profiles;256 exact timing/color projections; reset and unsupported-base guards pass\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
