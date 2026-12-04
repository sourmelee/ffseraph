#include "battle_victory.h"
#include "battle_members.h"
#include "battle_models.h"
#include "field_runtime.h"
#include <cstring>
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool yes,const std::string& why){if(!yes)throw std::runtime_error(why);}
std::uint64_t hash(const BattleState& b){std::uint64_t n=14695981039346656037ULL;for(auto c:b.view().bytes().data)n=(n^c)*1099511628211ULL;return n;}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
struct Fixture {
 BattleState b;BattlePersistentState game;BattleMemberTables tables;FieldMoney money;
 std::array<BattlePlayerModel,13> models;int active=0;std::vector<std::pair<unsigned,int>> poses;
 Fixture(){tables.jobs.resize(4);}
 void run(){BattleVictoryRewardServices s;s.activePartyCount=active;
  s.pose=[&](unsigned slot){auto& m=models[slot];m.placement.flip=0;m.clock.sequence=14;m.clock.phase=0;poses.emplace_back(slot,14);};
  s.addMoney=[&](int amount){money.add(amount);};prepareBattleVictoryRewards(b,game,tables,s);
 }
};
void boundaries(){
 BattleMemberTables t;t.jobs.resize(1);t.jobs[0].flags=1;MemberStatusImage m;m.view().put8(0xc4,255);m.view().put8(0xd8,20);bool stopped=false;
 try{canBattleMemberReceiveAp(m.view(),t);}catch(const Unsupported&){stopped=true;}
 check(stopped,"Negative job-level aliases require actual native job-image ownership");
 m.view().put8(0x34,4);stopped=false;try{canBattleMemberReceiveAp(m.view(),t);}catch(const Unsupported&){stopped=true;}
 check(stopped,"Missing job must retain its owner");
 Fixture f;f.b.view().put32(0x6e00,1);f.b.actor(0).put8(0,1);f.active=1;const auto before=f.b.words;stopped=false;
 try{f.run();}catch(const Unsupported&){stopped=true;}
 check(stopped&&f.money.wallets==std::array<int,3>{0,0},"Missing member must not invent reward modifiers or money");
}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected original reward fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_VICTORY_REWARDS_ARM_V1","Reward fixture schema");
 auto f=std::make_unique<Fixture>();char tag;unsigned cases=0,apCases=0,objects=0,poses=0,fades=0,nextPose=0;int profile=0;
 while(in>>tag){
  if(tag=='V'){
   f=std::make_unique<Fixture>();nextPose=0;unsigned live,flags,pending;int exp,gil,ap,drops;in>>profile>>f->active>>live>>flags>>pending>>exp>>gil>>ap>>drops>>f->money.side>>f->money.wallets[0]>>f->money.wallets[1];check(profile==int(cases++),"Reward case order");auto v=f->b.view();
   for(auto p:std::vector<std::pair<unsigned,std::uint32_t>>{{0x6dfc,3},{0x6e00,1},{0x6e04,0x12345678},{0x6e08,0x87654321},{0x7dec,flags},{0x7df4,pending},{0x7e04,std::uint32_t(exp)},{0x7e08,std::uint32_t(gil)},{0x7e0c,std::uint32_t(ap)},{0x7e2c,std::uint32_t(drops)},{0xa8,0xabcdffe0}})v.put32(p.first,p.second);
   v.put8(0x6e7b,live);for(unsigned off=0x7e18;off<0x7e2c;off+=4)v.put32(off,0xcafefeed);
  }else if(tag=='j'){
   unsigned id,flags;in>>id>>flags;auto& j=f->tables.jobs.at(id);j.flags=flags;for(auto& cost:j.learn)in>>cost.threshold;
  }else if(tag=='a'){
   unsigned slot,present,job,level,cap,flip;int side;std::uint32_t status,state;std::array<int,5> mods;in>>slot>>present>>side>>status>>state>>job>>level>>cap;for(auto& n:mods)in>>n;in>>flip;
   auto a=f->b.actor(slot);a.put8(0,present);a.put32(4,slot);a.put32(0x14,side);a.put32(0xb4,status);a.put32(0xb8,state);a.put64(8,slot+1);a.put64(0x648,slot+1);
   auto m=f->game.members.emplace(slot,MemberStatusImage{}).first->second.view();m.put8(0x34,job);m.put8(0xc4+job,level);m.put8(0xd8+job,cap);for(unsigned i=0;i<5;++i)m.put32(0x160+4*i,mods[i]);
   f->models[slot].placement.flip=flip;f->models[slot].clock.sequence=99;f->models[slot].clock.phase=7.25f;if(slot==12)f->run();
  }else if(tag=='o'){
   unsigned slot,flip,phase;int sequence;in>>slot>>flip>>sequence>>phase;const auto& m=f->models.at(slot);
   check(m.placement.flip==flip&&m.clock.sequence==sequence&&bits(m.clock.phase)==phase,"Native object flip/animation/phase case"+std::to_string(profile));++objects;
  }else if(tag=='p'){
   unsigned slot;int sequence;in>>slot>>sequence;check(nextPose<f->poses.size()&&f->poses[nextPose++]==std::make_pair(slot,sequence),"Native ordered victory animations");++poses;
  }else if(tag=='R'){
   std::uint64_t expected;std::array<int,3> wallets{};in>>expected>>wallets[0]>>wallets[1];
   check(hash(f->b)==expected&&f->money.wallets==wallets&&nextPose==f->poses.size(),"Native complete BC/both-wallet comparison case"+std::to_string(profile));fades+=f->b.view().i32(0x6e00)==300;
  }else if(tag=='A'){
   in>>profile;check(profile==int(apCases++),"AP case order");f=std::make_unique<Fixture>();
  }else if(tag=='e'){
   unsigned job,level,cap,expected;in>>job>>level>>cap>>expected;MemberStatusImage m;auto v=m.view();v.put8(0x34,job);v.put8(0xc4+job,level);v.put8(0xd8+job,cap);const auto before=m.words;
   check(canBattleMemberReceiveAp(v,f->tables)==bool(expected)&&m.words==before,"Native AP eligibility return/purity case"+std::to_string(profile));
  }else throw std::runtime_error("Unknown reward fixture record");
 }
 check(in.eof()&&cases==512&&apCases==512&&objects==6656&&poses==181&&fades==126,"Native reward inventory");boundaries();
 std::cout<<"512 native Win case1 images/both wallets;512 AP eligibility cases;181 victory poses;126 no-reward fades;zero native stubs or RNG\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
