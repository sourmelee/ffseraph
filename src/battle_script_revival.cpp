#include "battle_script_revival.h"
#include "battle_action_request.h"
#include "battle_action_exec.h"
#include <algorithm>
namespace seraph {
namespace {
unsigned frame(const BattleState& b){const int top=b.view().i32(0x81c0);if(top<0||top>=32)throw Unsupported("Script revival requires an actual frame");return 0x81cc+0x2c*unsigned(top);}
void clearResolved(BattleImageView v){v.put32(0x7e9c,0);for(unsigned p=0x7ea0;p<=0x7f00;p+=8)v.put64(p,0);}
void attackStatus(BattleImageView a,int status){const auto bits=std::uint32_t(status);for(unsigned i=0;i<3;++i)if(bits&(1U<<i))a.put32(0xb8,a.u32(0xb8)|(0x2000U<<i));
 constexpr std::array<unsigned,9> masks={0x20,0x40,0x80,0x800,0x1000,0x2000,0x4000,0x8000,0x40000};
 for(unsigned i=0;i<masks.size();++i)if(bits&(1U<<(i+3)))a.put32(0xc0,a.u32(0xc0)|masks[i]);if(bits&0x1000U)a.put32(0xc0,a.u32(0xc0)&~0x800U);
}
}
bool isMegaRaiseScriptFrame(const BattleState& b,const BattleScriptBuffer& script){
 const auto v=b.view();const int top=v.i32(0x81c0);if(top<0||top>=32||!script.references||script.bytes.data.empty())return false;
 const unsigned at=0x81cc+0x2c*unsigned(top);if(v.u32(at)!=1||v.i32(at+4)!=4)return false;
 const auto first=mainEntry(script.bytes,1,202),last=mainEntry(script.bytes,1,203);const auto pc=v.u32(at+0x14);
 return pc>=first.record+8&&pc<last.record;
}
void setBattleRevivalScriptTarget(BattleState& b,BattlePersistentState& game,unsigned partySlots,unsigned requested){
 const auto at=frame(b);auto v=b.view();const int selected=v.i32(at+0x10);if(std::uint32_t(selected)>=13)return;
 if(partySlots>5)throw Unsupported("Script revival party partition exceeds five slots");auto a=b.actor(unsigned(selected));const int pass=a.i32(0x41c);
 if(pass<0||pass>1)throw Unsupported("Script revival target pass exceeds native owners");
 unsigned mode=requested;auto chosen=a.u64(0x448+8*unsigned(pass));
 if(mode==0xfb)mode=a.u32(0x434+4*unsigned(pass));else if(mode==0xff){chosen=battleActorHandle(selected);mode=a.i32(0x14)!=0?4:0;}
 else if(mode!=3)throw Unsupported("Script revival target selector requires its native owner");
 if(mode==3){
  for(unsigned p=0x7f80;p<=0x7fe0;p+=8)v.put64(p,0);clearResolved(v);v.put32(0x7f04,0);v.put32(0x7f08,0);
  for(unsigned p=0x7f10;p<=0x7f68;p+=8)v.put64(p,0);v.put64(0x7f6c,0);v.put64(0x7f74,0);
  for(unsigned i=0;i<partySlots;++i){const auto t=b.actor(i);if(!t.u8(0)||!(t.u32(0xb4)&0x80U)||(t.u32(0xb4)&0x40U)||(t.u32(0xb8)&0x20400U)||(t.i32(0x14)==0&&(t.u32(0xb8)&0x800U)))continue;
   const auto n=v.u32(0x7f08);v.put64(0x7f10+8*n,battleActorHandle(int(i)));v.put32(0x7f08,n+1);}v.put32(0x7e98,0);
 }else {
  std::function<std::optional<unsigned>()> fallback;
  if(mode==4&&a.i32(0x14)!=0)fallback=[&]()->std::optional<unsigned>{setBattleActionTargetBuffer(b,game,partySlots,6);const auto n=v.u32(0x7f08);const auto k=n?battleActorSlot(v.u64(0x7f10)):std::nullopt;return k?std::optional<unsigned>(unsigned(*k)):std::nullopt;};
  setBattleActionTargetBuffer(b,game,partySlots,mode,chosen,fallback);
 }
 clearResolved(v);const auto n=v.u32(0x7f08);v.put32(0x7e9c,n);for(unsigned i=0;i<n;++i)v.put64(0x7ea0+8*i,v.u64(0x7f10+8*i));
 const auto target=n?battleActorSlot(v.u64(0x7ea0)):std::nullopt;v.put32(at+0x24,mode);v.put32(at+0x28,target?*target:UINT32_MAX);
}
void saveBattleScriptTargets(BattleState& b,unsigned index){
 if(index>=9)return;auto v=b.view();const int n=v.i32(0x7e9c);if(n>13)throw Unsupported("BSC target save exceeds native target capacity");v.put32(0x8b6c+4*index,std::uint32_t(n));
 for(int i=0;i<n;++i){const auto h=v.u64(0x7ea0+8*unsigned(i));const auto k=h?battleActorSlot(h):std::nullopt;if(h&&!k)throw Unsupported("BSC target save requires native actor handles");v.put32(0x89cc+52*index+4*unsigned(i),k?*k:UINT32_MAX);}
}
void loadBattleScriptTargets(BattleState& b,unsigned index){
 if(index>=9)return;auto v=b.view();const int n=v.i32(0x8b6c+4*index);if(n>13)throw Unsupported("BSC target load exceeds native target capacity");
 for(int i=0;i<n;++i){const int k=v.i32(0x89cc+52*index+4*unsigned(i));if(k>=13)throw Unsupported("BSC target load requires native actor slots");}
 v.put32(0x7e9c,std::uint32_t(n));for(int i=0;i<n;++i){const int k=v.i32(0x89cc+52*index+4*unsigned(i));v.put64(0x7ea0+8*unsigned(i),k<0?0:battleActorHandle(k));}
}
void setBattleScriptAttackModifiers(BattleState& b,int selected,unsigned element,unsigned race,int status){if(std::uint32_t(selected)>=13)return;auto a=b.actor(unsigned(selected));a.put32(0xac,element);a.put32(0xb0,race);attackStatus(a,status);b.view().put32(0x81c8,std::uint32_t(status));}
void clearBattleScriptAttackModifiers(BattleState& b,int selected){if(std::uint32_t(selected)<13){auto a=b.actor(unsigned(selected));a.put32(0xac,0);a.put32(0xb0,0);a.put32(0xb8,a.u32(0xb8)&0xffff1fffU);a.put32(0xc0,a.u32(0xc0)&0xfffb071fU);}b.view().put32(0x81c8,0);}
void setBattleScriptRevivalHP(BattleState& b,int selected,int value,const std::function<void(unsigned)>& waitAnimation){
 if(std::uint32_t(selected)>=13)return;auto a=b.actor(unsigned(selected));value=std::max(0,value);const auto old=a.u32(0xb8),next=(old&~0x20000000U)|(value<=a.i32(0x2c)/8?0x20000000U:0);
 if(next!=old&&!waitAnimation)throw Unsupported("BSC HP setter requires its native wait-animation owner");a.put32(0x30,value);a.put32(0xb8,next);if(next!=old)waitAnimation(unsigned(selected));
}
void requestBattleScriptDamagePhase(BattleState& b){resolveBattleAttackTargets(b);auto v=b.view();v.put8(0x7db1,v.u8(0x6e7d));v.put8(0x7db0,1);}
void requestBattleScriptApplyPhase(BattleState& b){auto v=b.view();if(!v.u8(0x6e7c))v.put16(0x7db4,1);}
}
