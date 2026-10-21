#include "battle_victory.h"
#include "battle_command_commit.h"
#include "battle_appearance.h"
#include "battle_startup.h"
#include "battle_scheduler_main.h"
#include "battle_scheduler_start.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool yes,const std::string& why){if(!yes)throw std::runtime_error(why);}
std::uint64_t hash(BattleState b){
 auto v=b.view();v.put64(0x6e50,0);for(unsigned i=0;i<13;++i)b.actor(i).put64(0x648,0);
 std::uint64_t n=14695981039346656037ULL;for(auto c:v.bytes().data)n=(n^c)*1099511628211ULL;return n;
}
struct Fixture {
 BattleState b;BattlePersistentState game;std::array<BattlePlayerModel,13> models;
 FieldEffects effects{[](int,int)->std::shared_ptr<const EffectData>{return {};},[](int,int){return std::vector<std::array<int,2>>{};}};
 std::vector<std::vector<int>> calls;int active=0;bool ended=false;
 void run(char kind){
  if(kind=='E') {
   BattleEndCheckServices s;s.activePartyCount=active;
   s.cancelMenu=[&]{BattleCommandCommitServices c;c.releaseMenuList=[&](unsigned i){calls.push_back({'L',int(i)});};endBattleMenu(b,game,false,c);};
   s.hideStatus=[&](unsigned i){hideBattleStatusDisplay(b.actor(i));};ended=checkBattleEnd(b,s);
  }else {
   BattleVictoryServices s;s.activePartyCount=active;
   s.reserveBgm=[&](int id,bool restart){calls.push_back({'B',id,int(restart)});};
   s.moveHome=[&](unsigned i){moveBattleActorHome(b,i,models[i],effects,false);const auto& p=models[i].placement.home;calls.push_back({'M',int(i),int(p[0]),int(p[1]),-1,0});};
   stepBattleVictoryEntry(b,s);
  }
 }
};
void schedulerAndBoundaries(){
 BattleState b;auto v=b.view();b.actor(0).put8(0,1);b.actor(0).put32(0xb4,1);b.actor(0).put32(0x30,25);b.actor(0).put32(0x1d8,1272);
 BattlePersistentState game;BattleSchedulerMainWork work;work.stage=12;v.put32(0x7dc0,19);
 BattleSchedulerMainServices s;s.checkEnd=[&]{BattleEndCheckServices e;e.cancelMenu=[]{};e.activePartyCount=5;e.hideStatus=[&](unsigned i){hideBattleStatusDisplay(b.actor(i));};return checkBattleEnd(b,e);};
 stepBattleSchedulerMain(work,b,game,s);
 check(v.i32(0x6dfc)==3 && !v.i32(0x6e00) && work.stage==0 && work.passes==1 && v.i32(0x7dc0)==19 && b.actor(0).i32(0x1d8)==1272 && b.actor(0).i32(0x30)==25 && b.actor(0).u32(0xb4)==1,"Victory must return before poison, ATB and reward mutation");
 BattleSchedulerStartWork start;start.stage=9;BattleSchedulerStartServices outer;int checks=0;outer.checkEnd=[&]{++checks;return true;};stepBattleSchedulerStart(start,b,outer);
 check(checks==1&&start.stage==0&&start.passes==1,"Busy-script end check must return without dispatching victory in the same pass");
 start={};start.stage=4;outer.victory=[&]{stepBattleVictoryEntry(b,{0,{},{}});};v.put8(0x6e7b,0);stepBattleSchedulerStart(start,b,outer);
 check(v.i32(0x6e00)==1&&start.passes==1,"Outer scheduler must dispatch the real victory phase");
 const auto before=b.words;bool stopped=false;try{stepBattleVictoryEntry(b,{});}catch(const Unsupported&){stopped=true;}
 check(stopped&&before==b.words,"Unimplemented victory pose and reward phase must retain before mutation");
 b.actor(0).put64(0x188,1);stopped=false;try{hideBattleStatusDisplay(b.actor(0));}catch(const Unsupported&){stopped=true;}
 check(stopped&&b.actor(0).u64(0x188)==1,"Nonnull status effects must retain actual release ownership");
}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected original victory fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_VICTORY_ENTRY_ARM_V1","Victory fixture schema");
 auto f=std::make_unique<Fixture>();char tag,kind='E';unsigned endCases=0,winCases=0,states=0,trace=0;std::size_t nextCall=0;int profile=0;
 while(in>>tag){
  if(tag=='E'||tag=='V'){
   kind=tag;f=std::make_unique<Fixture>();nextCall=0;std::uint32_t phase,menu,flags,live,special,battleflags,pending;int wait;
   in>>profile>>f->active>>phase>>menu>>flags>>live>>special>>battleflags>>wait>>pending;
   check(profile==int(kind=='E'?endCases++:winCases++),"Native case order");auto v=f->b.view();
   for(const auto& n:std::vector<std::pair<unsigned,std::uint32_t>>{{0x6dfc,phase},{0x6e00,kind=='E'?0x87654321U:0U},{0x6e04,0xfedcba98},{0x6e08,0x12345678},{0x6e14,0x4321},{0x6e28,17},{0x7dec,flags},{0x7dd4,special},{0x7de8,battleflags},{0x7df8,std::uint32_t(wait)},{0x7df4,pending}})v.put32(n.first,n.second);
   v.put8(0x6e0c,1);v.put8(0x6e0d,menu);v.put8(0x6e7b,live);v.put8(0x7c4c,1);v.put64(0x6e50,1);
  }else if(tag=='a'){
   unsigned slot,present,display,effect;int side,x,y;std::uint32_t status,state,result;in>>slot>>present>>side>>status>>state>>result>>x>>y>>display>>effect;auto a=f->b.actor(slot);
   for(auto n:std::vector<std::pair<unsigned,std::uint32_t>>{{4,slot},{0x14,std::uint32_t(side)},{0xb4,status},{0xb8,state},{0xbc,result},{0x63c,std::uint32_t(x)},{0x640,std::uint32_t(y)}})a.put32(n.first,n.second);
   a.put8(0,present);a.put8(0x834,display);a.put8(0x505,effect);a.put64(0x648,slot+1);f->models[slot].placement.home={-999,-998,-997};f->models[slot].placement.current={200,100,0};
   if(slot==12)f->run(kind);
  }else if(tag=='H'){
   unsigned slot;std::array<int,3> p;in>>slot;for(auto& n:p)in>>n;const auto& actual=f->models[slot].placement.home;
   check(actual==std::array<float,3>{float(p[0]),float(p[1]),float(p[2])},"Original object home coordinates case"+std::to_string(profile));
  }else if(tag=='L'||tag=='B'||tag=='M'){
   std::vector<int> wanted{tag};const int count=tag=='L'?1:tag=='B'?2:5;for(int i=0;i<count;++i){int n;in>>n;wanted.push_back(n);}
   check(nextCall<f->calls.size()&&f->calls[nextCall++]==wanted,"Original ordered menu/BGM/MovePos service trace case"+std::to_string(profile));++trace;
  }else if(tag=='R'){
   int ret;std::uint64_t expected;in>>ret>>expected;check((ret==-1||f->ended==bool(ret))&&hash(f->b)==expected&&nextCall==f->calls.size(),"Native complete BC/return comparison case"+std::to_string(profile)+" kind"+kind);++states;
  }else throw std::runtime_error("Unknown victory fixture record");
 }
 check(in.eof()&&endCases==512&&winCases==512&&states==1024&&trace==609,"Victory native inventory");schedulerAndBoundaries();
 std::cout<<"512 original end checks +512 victory entries;1024 complete BC images;609 ordered service calls; retained rewards/status-effect boundaries\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
