#include "story_save.h"
#include "field_collision.h"
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <fstream>
#include <iostream>
#include <map>
#include <tuple>
#include <queue>
using namespace seraph;
std::array<int,256> widths{};
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
 auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));auto width=[](const std::string& t){int n=0;for(unsigned char c:t)if(c!='\n')n+=widths[c];return n;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"assets/source/output");const std::filesystem::path root=argv[1],out=argv[3];std::filesystem::create_directories(out);
 Gdiplus::GdiplusStartupInput startup;ULONG_PTR token=0;check(Gdiplus::GdiplusStartup(&token,&startup,nullptr)==Gdiplus::Ok,"GDI startup");
 Gdiplus::Bitmap bitmap(1,1,PixelFormat32bppARGB);Gdiplus::Graphics graphics(&bitmap);Gdiplus::Font font(L"Segoe UI",16.f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());format.SetFormatFlags(format.GetFormatFlags()|Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
 for(unsigned c=0;c<256;++c){wchar_t wc=wchar_t(c);Gdiplus::RectF bounds;check(graphics.MeasureString(&wc,1,&font,Gdiplus::PointF(0,0),&format,&bounds)==Gdiplus::Ok,"Glyph measure");widths[c]=int(bounds.Width);}
 std::uint64_t layout=14695981039346656037ULL;for(unsigned c=33;c<127;++c)layout=(layout^widths[c])*1099511628211ULL;
 std::ofstream metrics(out/"map-name-desktop-widths-150.txt");metrics<<layout<<'\n';for(auto n:widths)metrics<<n<<' ';metrics<<'\n';metrics.close();
 auto source=readStoryCheckpoint(argv[2]);check(source.layout==layout,"Actual saved desktop layout");StoryReplay replay(source,source.assets,layout,root,[&](auto& s){configure(s,root);});while(!replay.step()){}source=replay.checkpoint();auto s=replay.take();auto journal=source.journal;
 std::cout<<"VERIFIED frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" player="<<s->actors->at(0)[FieldActor::x]<<','<<s->actors->at(0)[FieldActor::y]<<" layout="<<layout<<'\n';
 std::map<int,std::tuple<int,int,int>> nearest;const auto& player=s->actors->at(0);for(int y=0;y<s->map.start.height;++y)for(int x=0;x<s->map.start.width;++x)for(const auto& t:fieldRangeTriggers(s->local,s->banks,player[FieldActor::layer],x,y,true,false)){const int distance=std::abs(x-player[FieldActor::x])+std::abs(y-player[FieldActor::y]);auto it=nearest.find(t.parameter);if(it==nearest.end()||distance<std::get<0>(it->second))nearest[t.parameter]={distance,x,y};}
 for(const auto& [id,cell]:nearest)std::cout<<"ENTRANCE event="<<id<<" distance="<<std::get<0>(cell)<<" cell="<<std::get<1>(cell)<<','<<std::get<2>(cell)<<'\n';
 for(const auto& event:s->local){for(unsigned i=0;i<event.commands.size();++i){const auto& command=event.commands[i];if(event.id()==12||event.id()==17||command.bytes[0]==0x41||command.bytes[0]==0x02){std::cout<<"EVENT "<<event.id()<<" block="<<i<<" offset="<<command.sourceOffset<<" packet=";for(auto b:command.bytes)std::cout<<std::hex<<unsigned(b)<<' ';std::cout<<std::dec<<'\n';}}}
 auto checkpoint=[&]{StoryCheckpoint c;c.seed=source.seed;c.assets=source.assets;c.layout=source.layout;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;return c;};
 writeStoryCheckpoint(out/"map-name-world-150.ffs",checkpoint());int lastMap=s->mapId;
 for(unsigned tick=0;tick<2000;++tick){unsigned key=0;const auto& a=s->actors->at(0);const bool moving=a[FieldActor::action]>=0&&a[FieldActor::action]<9&&((1U<<a[FieldActor::action])&0x196U)&&a[FieldActor::elapsed]<a[FieldActor::duration];if(s->fieldMenu.active()&&tick%2==0)key=0x400000;else if(s->scene.message.active()&&tick%30==0)key=0x100000;else if(s->mapId==1&&s->canOpenFieldMenu()&&!moving){
  const int w=s->map.start.width,h=s->map.start.height;const auto collision=s->actors->collision(s->map,s->chipAttributes);const auto eventAt=[&](FieldCell p){return fieldAppearingEventAt(s->local,collision,p,[&](const auto& e){return fieldEventAppears(e,s->banks);});};
  std::vector<int> first(w*h,-1);std::queue<FieldCell> todo;FieldCell start{a[FieldActor::layer],a[FieldActor::x],a[FieldActor::y]};todo.push(start);first[start.y*w+start.x]=4;int goal=-1;constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};
  while(!todo.empty()){auto p=todo.front();todo.pop();if(p.x==67&&p.y==66){goal=first[p.y*w+p.x];break;}for(unsigned d=0;d<4;++d){auto next=p;next.x+=dx[d];next.y+=dy[d];if(next.x<0||next.y<0||next.x>=w||next.y>=h||first[next.y*w+next.x]!=-1)continue;const auto triggers=fieldRangeTriggers(s->local,s->banks,next.layer,next.x,next.y,true,false);if(std::any_of(triggers.begin(),triggers.end(),[](const auto& t){return t.parameter!=12;}))continue;auto trial=collision;trial[0].cell=p;if(fieldMovePass(s->map,s->chipAttributes,trial,0,0,d,eventAt)!=FieldPass::open)continue;first[next.y*w+next.x]=first[p.y*w+p.x]==4?int(d):first[p.y*w+p.x];todo.push(next);}}
  check(goal>=0,"Collision-safe path to actual event12");if(goal<4)key=std::array<unsigned,4>{0x20000,0x80000,0x10000,0x40000}[goal];
 }
 const auto before=checkpoint();StoryInput input;input.keys=key;input.confirm=key==0x100000;journal.append(input);try{check(!applyStoryInput(*s,input).service,"No unhandled service");}catch(const Unsupported& e){writeStoryCheckpoint(out/"map-name-original-before-150.ffs",before);auto failed=checkpoint();failed.boundary=e.what();writeStoryCheckpoint(out/"map-name-original-stop-150.ffs",failed);std::cout<<"ORIGINAL frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" boundary="<<e.what()<<'\n';check(s->mapId==600&&failed.boundary.find("Unimplemented field opcode 2 at event 30 block 0")!=std::string::npos,"Original reported map-name boundary");for(const auto& e:s->local)if(e.id()==30)for(unsigned k=0;k<std::min<std::size_t>(e.commands.size(),12);++k){std::cout<<"MAP600 block="<<k<<" offset="<<e.commands[k].sourceOffset<<" bytes=";for(auto b:e.commands[k].bytes)std::cout<<std::hex<<unsigned(b)<<' ';std::cout<<std::dec<<'\n';}return 0;}
 if(s->mapId!=lastMap){lastMap=s->mapId;std::cout<<"MAP_ENTER "<<lastMap<<" frame="<<s->frame<<'\n';if(lastMap==600)writeStoryCheckpoint(out/"map-name-entry-150.ffs",checkpoint());}
 }std::cout<<"CAP mode="<<s->scene.eventMode->current<<" next="<<s->scene.eventMode->next<<" menu="<<s->fieldMenu.active()<<" ready="<<s->canOpenFieldMenu()<<" player="<<s->actors->at(0)[FieldActor::x]<<','<<s->actors->at(0)[FieldActor::y]<<" action="<<s->actors->at(0)[FieldActor::action]<<" state="<<s->actors->at(0)[FieldActor::state]<<'\n';throw std::runtime_error("Original capture cap");
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
