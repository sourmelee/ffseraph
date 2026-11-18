#include "field_actor_commands.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct World {
 FieldResources resources{[](const auto&,int,int)->FieldImage{throw std::runtime_error("Unexpected jump image work");}};
 FieldActors actors;FieldTileMap map;std::array<std::vector<FieldChip>,2> chips;std::array<FieldActorAnimationState,64> clocks;
 unsigned draws=0;FieldActorCommands commands;
 World(const Bytes& c,const Bytes& types):actors(c,resources,{}),commands{actors,c,types,map,chips,[this](std::size_t i)->FieldActorAnimationState&{return clocks.at(i);},[](FieldCell)->std::optional<FieldContactEvent>{return {};},[this](int bound){if(!bound)return 0;++draws;return int(0x31415926U%unsigned(bound));}}{
  map.start.width=map.start.height=8;map.layers.resize(3);for(auto& l:map.layers){l.enabled=true;l.tiles.assign(64,0);}chips[0]={{15,0}};
 }
};
void replay(const std::string& line,const Bytes& constants,const Bytes& types){
 std::istringstream row(line);int id,mode,command,ticks,height,enabled,frequency,flags,count;row>>id>>mode>>command>>ticks>>height>>enabled>>frequency>>flags>>count;
 A input,expected;std::array<std::int32_t,32> queue;for(auto& v:input.words)row>>v;for(auto& v:queue)row>>v;for(auto& v:expected.words)row>>v;
 int seq,triggerCount;float phase,rate;row>>seq>>phase>>rate>>triggerCount;std::vector<FieldTrigger> triggers;
 for(int i=0;i<triggerCount;i++){FieldTrigger t;row>>t.type>>t.parameter;triggers.push_back(t);}unsigned draws;row>>draws;check(bool(row),"Truncated original jump profile");std::string extra;check(!(row>>extra),"Unexpected fixture suffix");
 auto c=constants;c.data[0x5a]=std::uint8_t(height);World w(c,types);const auto slot=unsigned(input[A::slot]);w.actors.at(slot)=input;w.actors.commands(slot)=queue;w.clocks[slot]={2,7.25f,1.5f,enabled!=0};const auto other=w.actors.slots();std::vector<FieldTrigger> actual;
 if(mode==0){fieldActorJumpCommand(w.actors.at(slot),w.clocks[slot],command,fieldJumpDestination(input,queue,input[A::commandIndex],w.map,w.chips,c,FieldCell{w.actors.at(0)[A::layer],w.actors.at(0)[A::x],w.actors.at(0)[A::y]}),c,types);for(int i=0;i<ticks;i++)fieldActorMotor(w.actors.at(slot),w.clocks[slot],w.map,w.chips,types);}
 else {check(w.commands.start(6,5,frequency,unsigned(flags),{queue.begin(),queue.begin()+count}),"Original target must be found");for(int i=0;i<ticks;i++)if(const auto t=w.commands.tick(slot))actual.push_back(*t);}
 if(w.actors.at(slot).words!=expected.words){std::cerr<<"Original case="<<id<<" mode="<<mode<<'\n';for(unsigned i=0;i<50;i++)if(w.actors.at(slot).words[i]!=expected.words[i])std::cerr<<" word="<<i<<" actual="<<w.actors.at(slot).words[i]<<" expected="<<expected.words[i]<<'\n';throw std::runtime_error("Complete native actor differs");}
 check(w.actors.commands(slot)==queue,"Original queue storage differs");check(w.clocks[slot].sequence==seq&&w.clocks[slot].phase==phase&&w.clocks[slot].rate==rate&&w.clocks[slot].enabled==(enabled!=0),"Original controller scalar state differs");check(w.draws==draws,"Original post-completion RNG count differs");check(actual.size()==triggers.size(),"Original completion-trigger count differs");for(unsigned i=0;i<actual.size();i++)check(actual[i].type==triggers[i].type&&actual[i].parameter==triggers[i].parameter,"Original ordered completion trigger differs");
 for(unsigned i=0;i<64;i++)if(i!=slot)check(w.actors.at(i).words==other[i].words,"Queue changed a different actor");
}
void guards(const Bytes& c,const Bytes& types){
 World w(c,types);auto& a=w.actors.at(7);a=initialFieldActor(c,7);a[A::id]=8;a[A::flags]=0x4c03;a[A::x]=a[A::y]=4;a[A::pixelX]=a[A::pixelY]=144;a[A::state]=2;a[A::speed]=a[A::normalSpeed]=a[A::baseSpeed]=2;a[A::baseFrequency]=4;
 for(int value:{0x1a,0x1b}){const auto before=a.words;const auto queue=w.actors.commands(7);bool refused=false;try{w.commands.start(8,5,4,3,{0x30,value,0x31});}catch(const Unsupported&){refused=true;}check(refused&&a.words==before&&w.actors.commands(7)==queue,"Random-turn lookahead must retain its boundary before committing owners");}
 w.commands.retainLegacyJumpBoundary=true;
 const std::array<std::vector<std::int32_t>,2> legacyQueues{{{0x30,0x30},{0x32,0xd,0xd,0x33}}};
 for(const auto& q:legacyQueues){
  const auto before=a.words;const auto queue=w.actors.commands(7);bool refused=false;
  try{w.commands.start(8,5,4,3,q);}catch(const Unsupported& e){refused=std::string_view(e.what())=="Jump destination needs native moving/turning queue evaluation";}
  check(refused&&a.words==before&&w.actors.commands(7)==queue,"Legacy replay must retain the old jump stop before changing owners");
 }
 w.commands.retainLegacyJumpBoundary=false;
 check(w.commands.start(8,5,4,3,{0x30,0xff}),"Stationary setup may inspect an unknown no-displacement row");bool stopped=false;for(unsigned i=0;i<30&&!stopped;i++){const auto owned=a.words;try{w.commands.tick(7);}catch(const Unsupported&){check(a.words==owned,"Unimplemented queued action must not commit its attempted tick");stopped=true;}}check(stopped,"Unknown queued actions must remain unacknowledged");
}
void fixture(const char* path,const char* schema,unsigned expected,bool checkGuards){
 std::ifstream in(path);std::string line;std::getline(in,line);check(line==schema,"Original queued-jump fixture version");
 const auto bytes=[&]{std::getline(in,line);std::istringstream row(line);Bytes b;int v;while(row>>v)b.data.push_back(std::uint8_t(v));return b;};
 const auto c=bytes(),types=bytes();
 unsigned count=0;
 while(std::getline(in,line))if(!line.empty()){replay(line,c,types);++count;}
 check(count==expected,"Missing original queued-jump profiles");
 if(checkGuards)guards(c,types);
}
}
int main(int argc,char** argv){try{
 check(argc>=2&&argc<=5,"Expected original queued-jump fixtures");
 fixture(argv[1],"SERAPH_QUEUED_JUMPS_ARM_V1",512,true);
 if(argc>=4)fixture(argv[3],"SERAPH_ALTITUDE_JUMPS_ARM_V1",48,false); // In-jump diagonal walk rows 4..7.
 if(argc==5)fixture(argv[4],"SERAPH_ALTITUDE_JUMPS_ARM_V1",48,false); // In-jump turns, toward / away, relative walks.
 if(argc>=3)fixture(argv[2],"SERAPH_ALTITUDE_JUMPS_ARM_V1",48,false);
 std::cout<<512+48*(argc-2)<<" complete original jump profiles, owner release, RNG and triggers match\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
