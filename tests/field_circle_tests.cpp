#include "field_effect_player.h"
#include "effect_sine_table.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
ImagePixels canvas(int w=128,int h=128){ImagePixels p{w,h,std::vector<std::uint8_t>(std::size_t(w)*h*4)};for(std::size_t i=0;i<p.rgba.size();i+=4){p.rgba[i]=20;p.rgba[i+1]=30;p.rgba[i+2]=40;p.rgba[i+3]=255;}return p;}
unsigned red(const ImagePixels&p,int x,int y){return p.rgba.at((std::size_t(y)*p.width+x)*4);}
void gradients(){
    // Original FillCircle GL arrays: first colour belongs to vertex 0 (centre),
    // second to every rim vertex. These colours were checked with gl_oracle.
    auto p=canvas();drawEffectCircleFan(p,{1,0,0,1,64,64},40,16,0xff8040c0U,0xff804000U,2);
    check(red(p,64,64)>=207&&red(p,64,64)<=213,"Native centre alpha was applied at the rim");
    check(red(p,64,64)>red(p,84,64)&&red(p,84,64)>red(p,101,64),"Additive light does not fade outward");
    check(red(p,105,64)==20,"Circle writes outside its native radius");
    auto normal=canvas();drawEffectCircleFan(normal,{1,0,0,1,64,64},40,16,0xff8040c0U,0xff804000U,1);
    check(red(normal,64,64)>=187&&red(normal,64,64)<=197,"SRC_ALPHA / ONE_MINUS_SRC_ALPHA projection");
    auto twice=canvas();drawEffectCircleFan(twice,{1,0,0,1,64,64},40,32,0xff8040c0U,0xff804000U,2);
    check(red(twice,84,64)==std::min(255U,2*red(p,84,64)-20),"32 native rim points must cover the fan twice");
    auto wedge=canvas();drawEffectCircleFan(wedge,{1,0,0,1,64,64},40,6,0xff8040c0U,0xff804000U,2);
    check(red(wedge,44,64)==20&&red(wedge,84,65)>20,"Six-point fan was expanded to an invented full disc");
    auto expanded=canvas(208,168);drawEffectCircleFan(expanded,{1,0,0,1,104,84},40,16,0xff8040c0U,0xff804000U,2);
    for(int y=0;y<128;++y)for(int x=0;x<128;++x)check(red(p,x,y)==red(expanded,x+40,y+20),"Expanded-view origin changed radial blending");
}
}
int main(int argc,char**argv){try{
    check(argc==3,"Expected original assets and native circle fixture");
    gradients();std::ifstream file(argv[2]);std::string header;std::getline(file,header);check(header=="SERAPH_FIELD_CIRCLE_ARM_V1","Circle fixture version");
    const auto archive=Bytes::load(std::filesystem::path(argv[1])/"btlefc_sp.dat");
    int entry,frame,index,vertices,count=0;double radius;std::uint32_t centre,rim;
    while(file>>entry>>frame>>index>>radius>>centre>>rim>>vertices){
        const auto data=effectData(archive,6,unsigned(entry));std::vector<EffectKeyState> keys(data.layers.size());
        EffectView view;view.base=EffectObjectView{};view.target=EffectObjectView{};view.sine=&originalEffectSineTable;
        evaluateEffect(data,keys,frame,view);std::vector<EffectDrawOp> circles;
        for(const auto&op:effectDrawOps(data,keys,{}))if(op.name=="circle_fill")circles.push_back(op);
        check(index>=0&&std::size_t(index)<circles.size(),"Native circle missing from retail draw stream");const auto&a=circles[index].args;
        check(std::abs(a[0]-radius)<0.00001&&std::uint32_t(a[1])==centre&&std::uint32_t(a[2])==rim&&int(a[3])==vertices,"Retail radius, colour ordering or point count differs from ARM GL arrays");++count;
    }
    check(file.eof()&&count==32,"Circle fixture inventory");
    std::cout<<count<<" native retail fans and centre/rim, blend, overlap, wedge, expanded-view projections passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
