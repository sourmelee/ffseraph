#include "battle_target_order.h"
#include "battle_action_request.h"
#include <cstring>
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool value,const std::string& why){if(!value)throw std::runtime_error(why);}
float real(std::uint32_t bits){float f;std::memcpy(&f,&bits,4);return f;}
std::uint64_t hash(const BattleState& b){std::uint64_t n=14695981039346656037ULL;for(auto c:b.view().bytes().data)n=(n^c)*1099511628211ULL;return n;}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected original target fallback fixture");std::ifstream in(argv[1]);std::string header;std::getline(in,header);check(header=="SERAPH_TARGET_FALLBACK_ARM_V1","Target fallback fixture schema");
 char tag;unsigned cases=0;int chosen=-1;BattleState battle;BattlePersistentState game;BattleEnemyTargetBoxes boxes;BattleEnemyTargetOrder order;
 while(in>>tag){
  if(tag=='A'){int profile;in>>profile>>chosen;check(profile==int(cases++),"Target case ordering");battle={};boxes={};
   auto b=battle.view();for(unsigned at=0x7e90;at<0x7fe8;++at)b.put8(at,0x5a);battle.actor(0).put8(0,1);
  }else if(tag=='a'){unsigned slot,present,side,status,flags,width,height,owned;int x,y;in>>slot>>present>>side>>status>>flags>>x>>y>>width>>height>>owned;
   auto a=battle.actor(slot);a.put8(0,present);a.put32(4,slot);a.put32(0x14,side);a.put32(0xb4,status);a.put32(0xb8,flags);a.put32(0x63c,x);a.put32(0x640,y);a.put64(0x648,owned?slot+1:0);
   if(owned)boxes[slot-5]=std::array<float,2>{real(width),real(height)};
  }else if(tag=='L'){unsigned count;in>>count;std::vector<unsigned> slots(count);for(auto& n:slots)in>>n;std::array<std::int64_t,8> keys;for(auto& n:keys)in>>n;
   order=battleEnemyTargetOrder(battle,boxes);check(order.slots==slots&&order.keys==keys,"Original signed screen keys/order differ in profile "+std::to_string(cases-1));
  }else if(tag=='T'){std::uint64_t expected;in>>expected;setBattleActionTargetBuffer(battle,game,5,4,chosen<0?0:battleActorHandle(chosen),[&]()->std::optional<unsigned>{check(!order.slots.empty(),"Original fallback must have a model");return order.slots.front();});
   check(hash(battle)==expected&&!game.random.used(),"Original whole BC target image or RNG differs in profile "+std::to_string(cases-1));
  }else throw std::runtime_error("Unknown target fixture row");check(bool(in),"Truncated target fixture");
 }
 check(in.eof()&&cases==512,"Complete original fallback inventory");
 BattleState invalid;invalid.actor(5).put8(0,1);invalid.actor(5).put32(0x14,1);invalid.actor(5).put64(0x648,6);bool rejected=false;
 try{battleEnemyTargetOrder(invalid,{});}catch(const Unsupported&){rejected=true;}check(rejected,"Unknown model box must retain its boundary");
 std::cout<<"512 original enemy order/key and whole target-buffer images pass; no RNG consumed; missing box retained\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
