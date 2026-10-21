#include "battle_poison.h"
#include "battle_scheduler_main.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool value,const std::string& why){if(!value)throw std::runtime_error(why);}
std::uint64_t hash(const BattleState& b){std::uint64_t n=14695981039346656037ULL;for(auto c:b.view().bytes().data)n=(n^c)*1099511628211ULL;return n;}
void actor(BattleState& b,unsigned slot,const std::array<std::int32_t,19>& n){
 auto a=b.actor(slot);a.put8(0,n[0]);
 const std::array<unsigned,18> at{0x14,0xb4,0xe4,0xb8,0xc0,0x68,0x40,0x2c,0x30,0x138,0x1d8,0x208,0x250,0x244,0x9c,0x98,0x95,0xbc};
 a.put32(4,slot);for(unsigned i=0;i<at.size();++i){if(at[i]==0x95)a.put8(at[i],n[i+1]);else a.put32(at[i],n[i+1]);}
 for(unsigned at:{0x140U,0x144U,0x14cU})a.put32(at,32);
}
void boundaries(){
 BattleState b;auto a=b.actor(0);a.put32(0xe4,0x101);const auto original=b.words;bool rejected=false;
 try{addBattlePoisonStatus(b,0);}catch(const Unsupported&){rejected=true;}check(rejected&&b.words==original,"Unknown additions must retain their owner before mutation");
 b={};actor(b,0,{1,0,1,0,0,0,16,0,160,100,16,1,0,0,0,0,0,0,0});
 auto v=b.view();v.put32(0x7de0,16);v.put32(0x7e8c,16);v.put32(0x7dc0,123);v.put32(0x7f08,1);v.put64(0x7f10,battleActorHandle(0));
 BattleSchedulerMainWork work;work.stage=14;BattlePersistentState game;
 stepBattleSchedulerMain(work,b,game,{});
 check(work.stage==0&&work.passes==1&&v.i32(0x7dc0)==123&&b.actor(0).i32(0x30)==100&&b.actor(0).i32(0xc8)==-10&&v.u16(0x7db0)==1&&v.u16(0x7db4)==1,"Poison must queue damage and return before ATB, without applying HP early");
 b.actor(0).put32(0xb4,0x100);const auto before=b.words;rejected=false;
 try{advanceBattlePoisonInterval(b);}catch(const Unsupported&){rejected=true;}check(rejected&&b.words==before,"Other ailments must retain their existing preflight boundary");
}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected original poison fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_POISON_ARM_V1","Poison fixture schema");
 BattleState battle;unsigned selected=0,applications=0,profiles=0,states=0,damageFrames=0;char tag;int kind=0,profile=0;
 while(in>>tag){
  if(tag=='A'){int time,base;in>>profile>>selected>>time>>base;check(profile==int(applications++),"Application ordering");kind=0;battle={};battle.view().put32(0x7de0,time);battle.view().put32(0x7e8c,base);
  }else if(tag=='I'){int time,base,owned,count;in>>profile>>time>>base>>owned>>count;check(profile==int(profiles++),"Interval ordering");kind=1;battle={};auto b=battle.view();b.put32(0x7de0,time);b.put32(0x7e8c,base);b.put8(0x6e7c,owned);b.put16(0x7db0,0x1010);b.put16(0x7db4,0x2020);b.put32(0x7e9c,count);b.put32(0x7f08,count);
   for(unsigned slot=0;slot<13;++slot){b.put64(0x7ea0+8*slot,battleActorHandle((slot+3)%13));b.put64(0x7f10+8*slot,battleActorHandle(slot));b.put64(0x7f80+8*slot,battleActorHandle((slot+1)%13));}
  }else if(tag=='a'){unsigned slot;std::array<std::int32_t,19> values;in>>slot;for(auto& n:values){std::int64_t word;in>>word;n=word<=INT32_MAX?std::int32_t(word):std::int32_t(word-0x100000000LL);}actor(battle,slot,values);
  }else if(tag=='R'){int frame,ret;std::uint64_t expected;in>>frame>>ret>>expected;const bool actual=kind?advanceBattlePoisonInterval(battle):addBattlePoisonStatus(battle,selected);
   check(actual==bool(ret)&&hash(battle)==expected,"Original poison whole BC/return differs in kind "+std::to_string(kind)+" profile "+std::to_string(profile)+" frame "+std::to_string(frame));++states;if(kind)damageFrames+=actual;
  }else throw std::runtime_error("Unknown poison fixture row");check(bool(in),"Truncated poison fixture");
 }
 check(in.eof()&&applications==512&&profiles==256&&states==3584&&damageFrames==1320,"Complete original poison application/interval inventory");boundaries();
 std::cout<<"512 original poison/venom applications;3072 whole interval images;1320 queued damage frames; scheduler/HP ordering and retained boundaries pass\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
