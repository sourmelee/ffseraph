#include "story_save.h"
#include "field_story_render.h"
#include <iostream>
#include <set>
#include <queue>
using namespace seraph;
int main(int argc,char** argv){try{
 const std::filesystem::path root="../Android/proper_obb";const unsigned seed=argc>2?unsigned(std::stoul(argv[2])):0x53455241;FieldStoryRuntime s(root,seed);StoryJournal j;
 const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&](int,int id,int w){const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
 auto save=[&](const char* path){StoryCheckpoint c;c.seed=seed;c.assets=12678790212838797241ULL;c.layout=10;c.state=storyStateFingerprint(s);c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;c.boundary=s.retainedBoundary.value_or("");c.journal=j;writeStoryCheckpoint(path,c);};
 auto tick=[&](unsigned key=0){StoryInput a;a.keys=key;a.confirm=key==0x100000;j.append(a);if(applyStoryInput(s,a).service)throw Unsupported("Probe service");};
 if(argc>1 && std::string(argv[1])!="auto" && std::string(argv[1])!="fast"){auto c=readStoryCheckpoint(argv[1]);for(const auto& a:c.journal.inputs)for(unsigned n=0;n<a.repeat;++n){auto one=a;one.repeat=1;j.append(one);applyStoryInput(s,one);}}
 else if(argc>1 && std::string(argv[1])=="fast"){while(s.frame<12000 && !(s.mapId==1 && s.battleSceneEnd.completed && s.canOpenFieldMenu()))tick(s.frame%30==0?0x100000:0);}
 else {const std::set<unsigned> keys{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200,4488,4510,4686,4708,4862,4884};while(s.frame<7866)tick(keys.count(s.frame)||(s.battleSceneEnd.completed&&s.frame>=5040&&s.frame%120==0)?0x100000:0);}
 auto print=[&]{auto a=s.actors->at(0);std::cout<<"STATE "<<s.frame<<" map="<<s.mapId<<" gen="<<s.mapGeneration<<" cell="<<a[FieldActor::x]<<','<<a[FieldActor::y]<<" roots="<<s.loop->rootCount()<<" game="<<s.battleGame.current<<" menu="<<s.battle.view().i32(0x6e18)<<" open="<<int(s.battle.view().u8(0x6e0d))<<" target="<<int(s.battle.view().u8(0x7c4c))<<" phase="<<s.battle.view().i32(0x6e00)<<'\n';};print();
 for(const auto& e:s.local)std::cout<<"EVENT "<<e.id()<<" type="<<int(e.header[7])<<" boot="<<int(e.header[8])<<" cell="<<int(e.header[2])<<','<<int(e.header[3])<<" wh="<<int(e.header[4])<<','<<int(e.header[5])<<'\n';
 for(const auto& e:s.local)for(const auto& c:e.commands)if(e.id()>=20){std::cout<<"DEST "<<e.id()<<" ";for(auto b:c.bytes)std::cout<<std::hex<<int(b)<<' ';std::cout<<std::dec<<'\n';}
 save("build/field-query-world-114.ffs");
 if(argc>1 && (std::string(argv[1])=="auto" || std::string(argv[1])=="fast")){
  int lastMap=-1;for(int n=0;n<7000;n++){
   if(s.mapId!=lastMap){lastMap=s.mapId;print();for(const auto& e:s.local)std::cout<<"HERE "<<e.id()<<" type="<<int(e.header[7])<<" boot="<<int(e.header[8])<<" xy="<<int(e.header[2])<<','<<int(e.header[3])<<'\n';}
   unsigned key=0;auto a=s.actors->at(0);const auto mode=s.scene.eventMode->current;
   if(s.battleGame.current==4){auto v=s.battle.view();if(s.frame%2==0){if(v.i32(0x6e00)!=0||v.u8(0x7c4c)||v.u8(0x7c4e))key=0x100000;else if(v.u8(0x6e0d)&&v.i32(0x6e18)==1){const auto& rows=s.battleControls.rows[0];int target=0;for(unsigned i=0;i<rows.values.size();i++)if(s.battleControls.commands.at(rows.values[i])[0]=="Attack")target=int(i);key=rows.cursor<target?0x80000:rows.cursor>target?0x20000:0x100000;}}}
   else if(s.scene.message.active()||s.scene.helpInput.active){if(s.frame%30==0)key=0x100000;}
   else if(mode==0x20000 && !s.loop->synchronousActive() && a[FieldActor::elapsed]>=a[FieldActor::duration]){
    const auto actors=s.actors->collision(s.map,s.chipAttributes);const auto eventAt=[&](FieldCell p){return fieldAppearingEventAt(s.local,actors,p,[&](const FieldEvent& e){return fieldEventAppears(e,s.banks);});};
    const int w=s.map.start.width,h=s.map.start.height;int tx=62,ty=88;
    if(s.mapId==400){auto e=std::find_if(s.local.begin(),s.local.end(),[](const FieldEvent& e){return e.id()==3;});auto at=s.actors->find(3);tx=at?s.actors->at(*at)[FieldActor::x]:e->header[2];ty=(at?s.actors->at(*at)[FieldActor::y]:e->header[3])+1;}
    if(a[FieldActor::x]==tx&&a[FieldActor::y]==ty){key=a[FieldActor::moveDirection]!=0?0x20000:s.frame%2==0?0x100000:0;}
    else {std::vector<int> first(w*h,-1);std::queue<FieldCell> q;FieldCell start{a[FieldActor::layer],a[FieldActor::x],a[FieldActor::y]};q.push(start);first[start.y*w+start.x]=4;int goal=-1;constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};
     while(!q.empty()){auto p=q.front();q.pop();if(p.x==tx&&p.y==ty){goal=first[p.y*w+p.x];break;}for(unsigned d=0;d<4;d++){auto next=p;next.x+=dx[d];next.y+=dy[d];if(next.x<0||next.y<0||next.x>=w||next.y>=h||first[next.y*w+next.x]!=-1)continue;auto trial=actors;trial[0].cell=p;if(fieldMovePass(s.map,s.chipAttributes,trial,0,0,d,eventAt)!=FieldPass::open)continue;first[next.y*w+next.x]=first[p.y*w+p.x]==4?int(d):first[p.y*w+p.x];q.push(next);}}
     if(goal>=0)key=std::array<unsigned,4>{0x20000,0x80000,0x10000,0x40000}[goal];else throw std::runtime_error("No path");}
   }
   save("build/field-query-before-114.ffs");try{tick(key);}catch(const std::exception& e){print();save("build/field-query-stop-114.ffs");std::cout<<"STOP "<<e.what()<<'\n';return 0;}
  }print();save("build/field-query-probe-end.ffs");return 0;
 }
 if(argc>2){for(int i=2;i<argc;i++){unsigned key=0;int n=0;std::sscanf(argv[i],"%x:%d",&key,&n);for(int k=0;k<n;k++){save("build/field-query-before-114.ffs");try{tick(key);}catch(const std::exception& e){print();save("build/field-query-stop-114.ffs");std::cout<<"STOP "<<e.what()<<'\n';return 0;}}print();}}
 return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
