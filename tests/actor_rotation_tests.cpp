#include "battle_render.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
void check(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
int main(int argc,char** argv){try{check(argc==3,"Expected unit-scale and scale ARM geometry fixtures");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_ACTOR_ROTATION_ARM_V1","Fixture header");unsigned profiles=0;
 while(std::getline(in,line)){std::istringstream row(line);float angle,x,y;unsigned facing;row>>angle>>facing>>x>>y;const auto m=battleActorTransform(angle,facing,{x,y});for(float value:m){float expected;row>>expected;check(value==expected,"Original actor matrix basis/anchor");}float cx,cy;row>>cx>>cy;check(bool(row),"Complete native geometry row");check(std::abs((m[0]*-16+m[2]*-48+m[4])-cx)<=.000062f&&std::abs((m[1]*-16+m[3]*-48+m[5])-cy)<=.000062f,"Original translated sprite corner");++profiles;}
 check(profiles==336,"Every original geometry profile");
 std::ifstream scale(argv[2]);std::getline(scale,line);check(line=="SERAPH_ACTOR_SCALE_ARM_V1","Scale fixture header");unsigned scales=0;
 while(std::getline(scale,line)){std::istringstream row(line);float angle,x,y,sx,sy,sz;unsigned facing;row>>angle>>facing>>x>>y>>sx>>sy>>sz;std::array<float,16> native{};for(float& value:native)row>>value;check(bool(row),"Complete native scale matrix row");
  const auto m=battleActorTransform(angle,facing,{x,y},{sx,sy,sz});
  const std::array<float,6> expected{native[0],native[1],native[4],native[5],native[12],native[13]};
  for(unsigned i=0;i<6;++i)check(std::abs(m[i]-expected[i])<=.000125f,"FFSeraph scale matrix differs from native MtxGraphics3D");
  ++scales;
 }
 check(scales==160,"Every native nonidentity scale profile");
 const ImagePixels source{2,2,{255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255}};
 const auto canvas=[](){return ImagePixels{4,4,std::vector<std::uint8_t>(64)};};auto flat=canvas(),turn=canvas();BattleDrawCommand c{0,0,0,0,{0,0,2,2},{1,1,2,2}};drawBattleRectangle(flat,source,c);c.transform=battleActorTransform(360,0,{0,0});drawBattleRectangle(turn,source,c);check(flat.rgba==turn.rgba,"Full turn retains flat nearest pixels");
 turn=canvas();c.destination={0,0,2,2};c.transform=battleActorTransform(90,0,{3,1});drawBattleRectangle(turn,source,c);check(turn.rgba[(1*4+2)*4]==255&&turn.rgba[(2*4+2)*4+1]==255&&turn.rgba[(1*4+1)*4+2]==255,"Quarter turn rotates nearest texels about actor anchor");
 BattlePlayerModel model;model.visible=true;model.singleImage=true;model.box={2,2};model.textures={0};model.presentation.scale={1,1,1};model.presentation.rotation=20;auto commands=battleModelDraw(model,{2,2});check(commands.size()==1&&commands[0].transform.has_value(),"Actor spin produces affine command");model.presentation.rotation=360;commands=battleModelDraw(model,{2,2});check(!commands[0].transform,"Completed turn retains old flat path without changing state");check(model.presentation.rotation==360,"Native rotation state retained");
  model.presentation.scale={2,1,1};model.presentation.rotation=20;commands=battleModelDraw(model,{2,2});check(commands.size()==1&&commands[0].transform.has_value(),"Native XY actor scale produces affine command");
  check(*commands[0].transform==battleActorTransform(20,0,{2,2},{2,1,1}),"Native XY actor scale composes with rotation");
  model.presentation.scale={1,1,1};check(battleActorTransform(20,0,{2,2},{1,1,1})==battleActorTransform(20,0,{2,2}),"Identity scale retains exact rotation/translation output");
 // An effect can shrink through zero while the actor remains alive. Do
 // not invert that frame or let it suppress the next drawable pose.
 for(const auto scaleXY:{std::array<float,3>{0,1,1},{1,0,1},{0,0,1},{1e-8f,1e-8f,1}}) {
     model.presentation.scale=scaleXY;
     check(battleModelDraw(model,{2,2},4).empty(),"Collapsed actor draws no commands");
     check(model.visible&&model.presentation.scale==scaleXY,"Skipping a pose preserves the actor");
     c.transform=battleActorTransform(20,4,{2,2},scaleXY);
     auto untouched=flat;
     drawBattleRectangle(untouched,source,c);
     check(untouched.rgba==flat.rgba,"Collapsed pose leaves previous layers intact");
 }
 model.presentation.scale={-1,1,1};model.presentation.rotation=0;
 commands=battleModelDraw(model,{2,2});
 check(commands.size()==1&&commands.front().transform,"Actor returns after crossing zero");
 turn=canvas();drawBattleRectangle(turn,source,commands.front());
 check(turn.rgba[(1*4+1)*4+1]==255&&turn.rgba[(1*4+2)*4]==255,"Negative scale still mirrors the actor");
 model.presentation.scale={0,1,1};bool invalid=false;
 try{battleModelDraw(model,{NAN,2});}catch(const Unsupported&){invalid=true;}
 check(invalid,"Collapsed poses still validate the anchor");
 model.presentation.scale={1,1,2};bool zScale=false;try{battleModelDraw(model,{2,2});}catch(const Unsupported&){zScale=true;}check(zScale,"Z-axis scale remains unsupported");
 model.presentation.scale={NAN,1,1};bool nonfinite=false;try{battleModelDraw(model,{2,2});}catch(const Unsupported&){nonfinite=true;}check(nonfinite,"Nonfinite scale remains unsupported");
 model.presentation.scale={2,1,1};model.presentation.rotation=0;commands=battleModelDraw(model,{2,2});
 BattleDrawCommand scaled=commands[0];
 turn=canvas();drawBattleRectangle(turn,source,scaled);
 const std::vector<std::uint8_t> exact={
   0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
   255,0,0,255, 255,0,0,255, 0,255,0,255, 0,255,0,255,
   0,0,255,255, 0,0,255,255, 255,255,255,255, 255,255,255,255,
   0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0};
 check(turn.rgba==exact,"XY scale raster preserves exact nearest texels and clipping");
 check(battleActorTransform(20,4,{0,0},{1,1,1})!=battleActorTransform(20,0,{0,0},{1,1,1}),"Local rotation composes with quarter-turn facing");
 std::cout<<"Original actor rotation profiles="<<profiles<<" and nearest raster checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
