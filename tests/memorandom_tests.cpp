#include "battle_command_commit.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
Bytes hex(const std::string& text){Bytes b;for(unsigned i=0;i<text.size();i+=2)b.data.push_back(std::uint8_t(std::stoul(text.substr(i,2),nullptr,16)));return b;}
std::uint64_t hash(const Bytes& b){std::uint64_t n=14695981039346656037ULL;for(auto v:b.data)n=(n^v)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned off,unsigned width,std::uint64_t n){if(width==1)v.put8(off,n);else if(width==2)v.put16(off,n);else if(width==4)v.put32(off,n);else if(width==8)v.put64(off,n);else throw std::runtime_error("Fixture width");}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected original EndBattleMenu fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_MEMORANDOM_ARM_V1","Fixture header");
 BattleState b;BattlePersistentState g;int actor=0,command=0,confirmed=0;unsigned cases=0;std::vector<std::array<int,2>> calls;
 while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
  if(tag=="C"){int config;row>>actor>>command>>confirmed>>config;b={};g={};g.configCommandMemory=config;g.members[0];g.commands[command];b.view().put64(0x6e50,1);calls.clear();++cases;}
  else if(tag=="M"||tag=="D"){std::string raw;row>>raw;(tag=="M"?g.members.at(0).view():g.commands.at(command).view()).copy(0,hex(raw));}
  else if(tag=="B"){unsigned off,width;std::int64_t n;row>>off>>width>>n;put(b.view(),off,width,std::uint64_t(n));}
  else if(tag=="P"){unsigned off,k;row>>off>>k;b.view().put64(off,battleActorHandle(int(k)));}
  else if(tag=="MP"){unsigned k;row>>k;b.actor(k).put64(8,1);}
  else if(tag=="E"){
   std::uint64_t battleHash,memberHash;unsigned count;row>>battleHash>>memberHash>>count;std::vector<std::array<int,2>> expected(count);for(auto& e:expected)row>>e[0]>>e[1];check(bool(row),"Complete native expectation");
   BattleCommandCommitServices s;s.clearWaitEffect=[&](unsigned k){calls.push_back({1,int(k)});};s.waitAnimation=[&](unsigned k){calls.push_back({2,int(k)});};s.releaseMenuList=[&](unsigned k){check(!b.view().u8(0x6e0d)&&!b.view().u64(0x6e20)&&b.view().i32(0x6e28)==-1,"Owner clears before list release");calls.push_back({3,int(k)});};
   endBattleMenu(b,g,confirmed!=0,s);const auto where=" case "+std::to_string(cases);
   check(hash(b.view().bytes())==battleHash,"Whole native battle image"+where);check(hash(g.members.at(0).view().bytes())==memberHash,"Whole native member image"+where);check(calls==expected,"Ordered native external services"+where);check(!g.random.used(),"Memory commit consumes no RNG"+where);
  }else throw std::runtime_error("Unknown fixture tag "+tag);
 }
 check(cases==768,"Complete 768-case native memory matrix");
 BattleState bad;BattlePersistentState game;bad.view().put8(0x6e0d,1);bad.view().put32(0x6dfc,2);const auto before=bad.words;bool refused=false;try{endBattleMenu(bad,game,true,{});}catch(const Unsupported&){refused=true;}check(refused&&bad.words==before,"Confirmed null owner still rejects before mutation");
 std::cout<<"768 original EndBattleMenu/SetCommand whole-image comparisons, no RNG, native memory and release-order matches\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
