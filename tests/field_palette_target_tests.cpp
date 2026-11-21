#include "field_actors.h"
#include <fstream>
#include <iostream>
using namespace seraph;
void check(bool ok,const char*why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char**argv){try{
 check(argc==2,"Expected palette target fixture");std::ifstream file(argv[1]);std::string header;std::getline(file,header);check(header=="SERAPH_FIELD_PALETTE_TARGET_ARM_V1","Palette target fixture version");
 unsigned flags;int image,kind,selected,count=0;
 while(file>>flags>>image>>kind>>selected){
  Bytes constants;constants.data.resize(256);FieldResources resources({});FieldActors actors(constants,resources,{});
  auto&a=actors.at(7);a[FieldActor::id]=40;a[FieldActor::flags]=flags;a[FieldActor::image]=image;
  resources.palette.targets.actors[7].imageInfo=image;
  check(actors.setVisible(40,(flags&0x400)!=0),"Synthetic actor not found");
  check(a[FieldActor::flags]==int(flags),"Palette projection changed actor flags");
  const auto actual=resources.palette.targets.select(kind,kind==0?2:40,resources.palette.controllers);
  check(actual.count()==unsigned(selected)&&(image<0||actual[44+image]==bool(selected)),"Actor palette target differs from original ARM enabled-bit predicate");++count;
 }
 check(file.eof()&&count==64,"Palette target fixture inventory");
 Bytes constants;constants.data.resize(256);FieldResources resources({});FieldActors actors(constants,resources,{});
 auto&a=actors.at(7);a[FieldActor::id]=40;a[FieldActor::flags]=0x800;a[FieldActor::image]=0;
 resources.palette.targets.actors[7].imageInfo=0;actors.setVisible(40,false);
 auto&p=resources.palette.controllers;p.loadImage(44,true,0);p.setChange(44,2,{0,0,0,255},0,1,true);
 check(p.texture(44).color.multiply[0]==0,"Black silhouette setup");
 fieldPaletteChange(p,resources.palette.targets,0,{0,0,0,255},0,1,0,2);
 check(p.texture(44).color.multiply==std::array<float,4>{1,1,1,1},"Hidden enabled actor missed original-palette restoration");
 std::cout<<count<<" original actor target profiles and hidden-actor palette restoration passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
