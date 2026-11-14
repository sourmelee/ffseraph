#include "battle_victory.h"
#include "battle_members.h"
#include "battle_effects.h"
#include "battle_message.h"
#include <fstream>
#include <cstring>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
std::uint64_t hash(const BattleState& b){std::uint64_t n=14695981039346656037ULL;for(auto c:b.view().bytes().data)n=(n^c)*1099511628211ULL;return n;}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected pinned original fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_BATTLE_FINISH_ARM_V1","Finish fixture schema");
 char tag;unsigned ec=0,wc=0,cc=0,profile=0;BattlePersistentState game;BattleMemberTables tables;InitialParty party;BattleState b;BattleEffectTextureColor color;
 int slot=0,amount=0,expectedReturn=0,expectedLearned=0,old=0,exp=0,active=0,index=0,phase=0;std::vector<int> refresh,expectedRefresh;
 unsigned dc=0,windowIndex=0,textIndex=0;std::optional<BattleResultPresentation> presentation;
 while(in>>tag){
  if(tag=='E'){
   in>>profile>>party.active>>slot>>amount>>exp>>old>>expectedReturn>>expectedLearned;check(profile==ec++,"EXP order");unsigned n;in>>n;expectedRefresh.resize(n);for(auto& id:expectedRefresh)in>>id;
   game={};game.learnedEntryCount=77;for(int id=0;id<24;++id){auto v=game.members[id].view();v.put32(0x38,exp);v.put8(0x114,old);}refresh.clear();tables.initial.levels.resize(99);
  }else if(tag=='p'){for(auto& group:party.groups)for(auto& id:group)in>>id;
  }else if(tag=='l'){
   for(auto& row:tables.initial.levels)in>>row.experience;addBattleMemberExp(game,party,tables,slot,amount);
   const bool changed=levelUpBattleMember(game,party,tables,slot,[&](auto& m){for(auto& [id,record]:game.members)if(&record==&m){refresh.push_back(id);return;}throw std::runtime_error("Unknown refresh owner");});
   check(changed==bool(expectedReturn)&&game.learnedEntryCount==expectedLearned&&refresh==expectedRefresh,"Native LevelUp return/refresh/count case "+std::to_string(profile));
  }else if(tag=='r'){
   for(int id=0;id<24;++id){int value;in>>value;MemberStatusImage expected;expected.view().put32(0x38,value);expected.view().put8(0x114,old);check(game.members.at(id).words==expected.words,"Native whole member EXP image case "+std::to_string(profile));}
  }else if(tag=='W'){
   unsigned flags;in>>profile>>phase>>active>>index>>exp>>flags>>old;check(profile==wc++,"Win order");game={};game.learnedEntryCount=77;b={};party.active=0;for(auto& group:party.groups)group.fill(-1);for(int i=0;i<8;++i)party.groups[0][i]=i;
   for(int i=0;i<24;++i)game.members[i].view().put8(0x114,old);tables.initial.levels.resize(99);for(int i=0;i<99;++i)tables.initial.levels[i].experience=i*100;
   auto v=b.view();for(auto [off,n]:std::vector<std::pair<unsigned,std::uint32_t>>{{0x6dfc,3},{0x6e00,std::uint32_t(phase)},{0x6e04,std::uint32_t(index)},{0x7e04,std::uint32_t(exp)},{0x7dec,flags},{0xa8,0xabcdefe0},{0x7df4,0x400},{0x7c6c,1}})v.put32(off,n);
   for(unsigned i=0;i<13;++i){unsigned present,status;in>>present>>status;auto a=b.actor(i);a.put8(0,present);a.put32(4,i);a.put32(0xb4,status);a.put64(8,i+1);}
   refresh.clear();BattleVictoryContinuationServices s;s.activePartyCount=active;s.addExp=[&](int k,int n){addBattleMemberExp(game,party,tables,k,n);};s.levelUp=[&](int k){return levelUpBattleMember(game,party,tables,k,[&](auto& m){for(auto& [id,record]:game.members)if(&record==&m)refresh.push_back(id);});};s.apEligible=[](unsigned){return false;};s.topMessage=[&](int id){check(id==0x103,"Native level-up message");startBattleTopMessage(b,"LEVEL",-1);};stepBattleVictoryContinuation(b,s);
  }else if(tag=='b'){
   std::uint64_t expected;in>>expected>>expectedLearned;check(hash(b)==expected&&game.learnedEntryCount==expectedLearned,"Native complete Win BC case "+std::to_string(profile));for(int i=0;i<8;++i){int value;in>>value;check(game.members.at(i).view().i32(0x38)==value,"Native Win persistent EXP");}
  }else if(tag=='f'){unsigned count;in>>count;expectedRefresh.resize(count);for(auto& n:expectedRefresh)in>>n;check(refresh==expectedRefresh,"Native Win refresh trace");
  }else if(tag=='C'){
   BattleEffectEnvironment env;PaletteColor p;std::uint32_t rgba;in>>profile>>env.mode>>p.blend>>rgba;check(profile==cc++,"Color order");for(auto& f:p.multiply)in>>f;for(auto& f:p.add)in>>f;for(auto& f:env.multiply)in>>f;for(auto& f:env.add)in>>f;color=battleEffectTextureColor(p,rgba,env);
  }else if(tag=='i'){int blend;in>>blend;check(color.blend==blend,"Native texture blend");
  }else if(tag=='v'||tag=='c'){const auto& values=tag=='v'?color.environment:color.primary;for(unsigned k=0;k<4;++k){std::uint32_t expected;in>>expected;check(bits(values[k])==expected,"Native texture float case "+std::to_string(profile)+" component "+std::to_string(k)+" got "+std::to_string(bits(values[k]))+" expected "+std::to_string(expected));}
  }else if(tag=='D'){
   unsigned flags,mask,draws;int ap,state,selected;in>>profile>>phase>>flags>>ap>>mask>>state>>selected>>draws;check(profile==dc++,"Result order");b={};auto v=b.view();v.put32(0x6dfc,3);v.put32(0x6e00,phase);v.put32(0x6e04,selected);v.put32(0x7de8,flags);v.put32(0x7e08,8);v.put32(0x7e04,12);v.put32(0x7e0c,ap);v.put32(0x6de8,state);for(unsigned i=0;i<5;++i)b.actor(i).put8(0,mask>>i&1);
   presentation=battleVictoryPresentation(b,5,[](int id){return "M"+std::to_string(id);},[](unsigned i){const auto n=std::to_string(i);return std::array<std::string,3>{"P"+n,"E"+n,"A"+n};});windowIndex=textIndex=0;check(draws==(presentation?presentation->text.size()+2:0),"Native result call inventory");
  }else if(tag=='w'){std::array<int,4> rect;for(auto& n:rect)in>>n;check(presentation&&presentation->windows.at(windowIndex++)==rect,"Native result window geometry");
  }else if(tag=='t'){BattleResultText t;in>>t.text>>t.x>>t.y>>t.flags>>t.color;check(bool(presentation),"Unexpected result text");const auto& a=presentation->text.at(textIndex++);check(a.text==t.text&&a.x==t.x&&a.y==t.y&&a.flags==t.flags&&a.color==t.color,"Native result text/position/color case "+std::to_string(profile));
  }else throw std::runtime_error("Unknown finish record");
 }
 check(in.eof()&&ec==512&&wc==320&&cc==256&&dc==84,"Finish fixture inventory");
 // This historical assertion now selects the archived failed-tick profile.
 // The normal result handoff is covered by item_result_tests and live replay.
 b={};b.view().put32(0x6e00,201);b.view().put32(0x7e2c,1);BattleVictoryContinuationServices retained;retained.retainItemResultBoundary=true;bool stopped=false;try{stepBattleVictoryContinuation(b,retained);}catch(const Unsupported&){stopped=true;}check(stopped&&b.view().i32(0x6dec)==0,"Drops must retain their result owner");
 b={};b.view().put32(0x6e00,4);b.view().put32(0x7e0c,1);b.actor(0).put8(0,1);BattleVictoryContinuationServices ap;ap.apEligible=[](unsigned){return true;};stopped=false;try{stepBattleVictoryContinuation(b,ap);}catch(const Unsupported&){stopped=true;}check(stopped&&b.view().i32(0x6e00)==101,"Eligible AP must retain AddAp ownership");
 {
   BattlePersistentState g;BattleMemberTables t;InitialParty p{};
   for(auto& row:p.groups)row.fill(-1);
   p.groups[0][0]=0;t.jobs.resize(1);t.initial.levels.resize(99);
   t.initial.passives.resize(128);t.initial.categories.resize(256);t.magicLevels.resize(256);
   auto& job=t.jobs[0];job.flags=1;job.base.baseSlotCount=1;
   job.learn[0]={20,1,19};job.learn[1]={30,2,15};job.learn[2]={40,3,1};
   auto m=g.members[0].view();m.put8(0xd8,3);
   check(!addBattleMemberAp(g,p,t,0,19)&&m.i16(0xec)==19&&m.i8(0xc4)==0,"Sub-threshold AP carries without leveling");
   g.sharedAbilities[0][19/8]|=1U<<(19&7);
   check(addBattleMemberAp(g,p,t,0,90)&&m.i8(0xc4)==3&&m.i16(0xec)==0,"One award spends successive thresholds and discards cap overflow");
   check((m.u8(0x5c+15/8)&(1U<<(15&7)))&&m.i16(0x302)==2&&
       g.learnedEntries==std::vector<std::pair<int,int>>{{2,15},{3,1}},
       "A shared ability is silent and magic and slots are learned in order");
   b={};auto result=b.view();result.put32(0x6e00,101);result.put32(0x7e0c,90);
   b.actor(0).put8(0,1);
   ap.addAp=[](int slot,int amount){return slot==0&&amount==90;};
   ap.topMessage=[&](int id){check(id==0x105,"Job level up uses the retail message");startBattleTopMessage(b,"up",-1);};
   ap.jobText=[](unsigned){return "job";};
   ap.learnedEntries=&g.learnedEntries;
   ap.learnedText=[](int kind,int){return kind==2?"magic":"slot";};
   for(const auto& [phase,text]:std::vector<std::pair<int,std::string>>{{102,"up"},{103,"job"},{103,"magic"},{104,"slot"}}) {
       stepBattleVictoryContinuation(b,ap);
       check(result.i32(0x6e00)==phase&&battleTopMessageText(b)==text&&result.i32(0x40)==6,
           "Job victory pages advance with the original result waits");
   }
 }
 b={};auto v=b.view();v.put32(0x6dfc,3);v.put32(0x6e00,4);v.put32(0x7e04,12);v.put32(0x7e08,8);b.actor(0).put8(0,1);const auto result=battleVictoryPresentation(b,5,[](int id){return std::to_string(id);},[](unsigned){return std::array<std::string,3>{"Sol","191","----"};});
 check(result&&result->windows[0]==std::array<int,4>{0,40,372,72}&&result->text.size()==10&&result->text[7].text=="481"&&result->text[7].color==0xffff00ff,"Result geometry and EXP-up label");
 std::cout<<"512 native EXP/LevelUp images;320 full Win continuation images;256 exact texture-color projections;84 native result layouts;retained AP/drop owners\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
