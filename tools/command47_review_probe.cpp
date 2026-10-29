// Isolated dependency review against the unchanged runtime. This is not live
// command input and writes neither player saves nor a synthetic checkpoint.
#include "battle_script_runtime.h"
#include "battle_script_physical.h"
#include "battle_tables.h"
#include "battle_effects.h"
#include "battle_actors.h"
#include "battle_render.h"
#include "story_save.h"
#include <fstream>
#include <iostream>
using namespace seraph;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const ImagePixels& p){std::uint64_t h=14695981039346656037ULL;for(auto x:p.rgba)h=(h^x)*1099511628211ULL;return h;}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
 auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
 const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
int main(int argc,char** argv){try{
 check(argc==4,"Expected assets, original menu checkpoint and JSON output");const std::filesystem::path root=argv[1];
 BattleState b;BattlePersistentState g;loadBattleTables(g,Bytes::load(root/"boot_data.dat"));BattleScriptBuffer script;script.bytes=Bytes::load(root/"bsc.dat");script.references=1;
 b.view().put32(0x81c0,UINT32_MAX);auto a=b.actor(0);a.put8(0,1);a.put32(4,0);a.put32(0x41c,0);a.put32(0x434,4);a.put64(0x448,battleActorHandle(5));b.actor(5).put8(0,1);b.actor(5).put32(4,5);b.actor(5).put32(0x14,1);
 check(startNativeBattleScript(b,script,1,0,4,847),"Isolated retail script frame");
 check(!battleDragoonJumpScriptFrame(b,script)&&!battleBoostJumpScriptFrame(b,script),"Command47 retains separate scope");
 BattleScriptRuntimeWork work;BattleScriptVisualServices services;services.actorFields=true;std::string boundary;
 try{execNativeBattleScript(work,b,script,g,5,{},{},{},services);}catch(const Unsupported& e){boundary=e.what();}
 check(boundary.find("Native BSC_SetTarget mode 251 is not integrated")!=std::string::npos,"Unchanged command47 first boundary");
 check(work.trace.size()==1&&work.trace[0].pc==145942&&work.trace[0].opcode==10&&!work.trace[0].completed,"First packet stops before any completed script packet");
 const auto c=readStoryCheckpoint(argv[2]);StoryReplay replay(c,c.assets,10,root,[&](auto& r){configure(r,root);});while(!replay.step()){}auto s=replay.take();auto& f=*s->scene.effects;
 const auto objects=f.objectPool.used.size(),animations=f.animationPool.used.size(),controllers=f.controllerPool.used.size();auto actor=s->battle.actor(0);const auto& member=s->battlePersistent.members.at(int(actor.u64(8)-1));setBattleUseWeaponParam(actor,&member,s->battlePersistent,actor.i32(0x174));
 const auto assets=prepareBattleRenderAssets(*s);const auto baseline=hash(renderBattleStory(*s,assets,BattleRenderMode::startupInspection).pixels);
 const int id=s->battleEffects.play(root,f,s->resources,s->battle,s->battlePersistent,s->battleModels,1,86,0,5,0,7,actor.i32(0x17c));check(id>=0,"Isolated EFD86 allocates");const auto duration=f.controllers[id].duration;unsigned borrowed=0;for(auto object:f.controllers[id].boundObjects)if(object>=0)++borrowed;
 unsigned frames=0,rasters=0,pixels=0,sceneFrames=0,changedScenes=0;std::vector<int> sounds;std::string effectBoundary;
 try{for(;frames<1000&&!s->battleEffects.bindings.empty();++frames){s->battleEffects.exec(f,s->resources,s->battle,s->battleModels,[&](int n){sounds.push_back(n);});const auto scene=renderBattleStory(*s,assets,BattleRenderMode::startupInspection);check(scene.pixels.width==640&&scene.pixels.height==384,"Actual battle render dimensions");++sceneFrames;if(hash(scene.pixels)!=baseline)++changedScenes;if(s->battleEffects.bindings.count(id)){ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4)};s->battleEffects.draw(id,image,f,s->resources);++rasters;for(unsigned i=3;i<image.rgba.size();i+=4)if(image.rgba[i])++pixels;}}}catch(const Unsupported& e){effectBoundary=e.what();}
 const bool retired=s->battleEffects.bindings.empty(),restored=f.objectPool.used.size()==objects&&f.animationPool.used.size()==animations&&f.controllerPool.used.size()==controllers;
 std::cout<<"EFD diagnostic boundary="<<effectBoundary<<" duration="<<duration<<" frames="<<frames<<" rasters="<<rasters<<" pixels="<<pixels<<" scene_frames="<<sceneFrames<<" changed_scenes="<<changedScenes<<" borrowed="<<borrowed<<" retired="<<retired<<" owners_restored="<<restored<<'\n';
 check(effectBoundary.empty()&&retired&&restored&&sceneFrames==30&&changedScenes&&borrowed==1,"Isolated borrowed-actor EFD86 completes in existing scene adapter");
 std::ofstream out(argv[3]);out<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"scope\":\"Isolated explicit BSC frame and EFD adapter probe against unchanged runtime; no live command, menu route, native numeric conformance or GPU claim. No checkpoint or player-save write.\",\"script\":847,\"first_pc\":145942,\"first_opcode\":10,\"completed_packets\":"<<work.instructions<<",\"boundary\":\"Native BSC_SetTarget mode 251 is not integrated\",\"dragoon_scope_admits_847\":false,\"boost_scope_admits_847\":false,\"effect\":{\"bank\":1,\"entry\":86,\"duration\":"<<duration<<",\"executed_frames\":"<<frames<<",\"sampled_rasters\":"<<rasters<<",\"nontransparent_pixels\":"<<pixels<<",\"borrowed_actor_objects\":"<<borrowed<<",\"rendered_scene_frames\":"<<sceneFrames<<",\"changed_scene_frames\":"<<changedScenes<<",\"sound_requests\":"<<sounds.size()<<",\"retired\":true,\"owners_restored\":true}}\n";check(bool(out),"Review evidence write");
 std::cout<<"Command47 isolated first boundary: "<<boundary<<"\nEFD1:86 duration="<<duration<<" frames="<<frames<<" rasters="<<rasters<<" pixels="<<pixels<<" sounds="<<sounds.size()<<" owners restored\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
