#include "battle_script_targets.h"
#include "battle_action_request.h"
namespace seraph {
namespace {
unsigned frame(const BattleState& b){const int top=b.view().i32(0x81c0);if(top<0||top>=32)throw Unsupported("BSC target requires its actual frame");return 0x81cc+0x2c*unsigned(top);}
unsigned actor(std::uint64_t handle){const auto k=battleActorSlot(handle);if(!k||*k<0||*k>=13)throw Unsupported("BSC target requires a nonnull original actor handle");return unsigned(*k);}
void clearResolved(BattleImageView v){v.put32(0x7e9c,0);for(unsigned p=0x7ea0;p<=0x7f00;p+=8)v.put64(p,0);}
void clearBuffers(BattleImageView v){
 clearResolved(v);v.put32(0x7f04,0);v.put32(0x7f08,0);
 for(unsigned p=0x7f10;p<=0x7f68;p+=8)v.put64(p,0);
 v.put64(0x7f6c,0);v.put64(0x7f74,0); // Includes Cover count.
 for(unsigned p=0x7f80;p<=0x7fe0;p+=8)v.put64(p,0);
}
void add(BattleState& b,unsigned k,unsigned mask){
 auto v=b.view();const auto a=b.actor(k);
 if(!a.u8(0)||(a.u32(0xb8)&0x20400U)||(!(mask&2U)&&(a.u32(0xb4)&0x40U))||
    (!(mask&4U)&&(a.u32(0xb4)&0x80U))||(a.i32(0x14)==0&&(a.u32(0xb8)&0x800U)))return;
 for(unsigned i=0;i<v.u32(0x7e9c);++i)if(b.actor(actor(v.u64(0x7ea0+8*i))).i32(4)==a.i32(4))return;
 const auto n=v.u32(0x7e9c);if(n>=13)throw Unsupported("BSC target list exceeds original thirteen slots");
 v.put64(0x7ea0+8*n,battleActorHandle(int(k)));v.put32(0x7e9c,n+1);
}
}
bool setBattleScriptTarget(BattleState& b,BattlePersistentState& g,unsigned partySlots,unsigned requested,const BattleScriptEnemyTarget& cursorEnemy){
 const auto at=frame(b);auto v=b.view();const int selected=v.i32(at+0x10);if(std::uint32_t(selected)>=13)return false;
 if(partySlots>5)throw Unsupported("BSC target party partition exceeds original five slots");
 const auto a=b.actor(unsigned(selected));const int pass=a.i32(0x41c);if(pass<0||pass>1)throw Unsupported("BSC target pass exceeds its two native owners");
 unsigned mode=requested;auto chosen=a.u64(0x448+8*unsigned(pass));
 if(mode==0xfa){chosen=a.u64(0x4f0);mode=b.actor(actor(chosen)).i32(0x14)!=0?4:0;}
 else if(mode==0xfb)mode=a.u32(0x434+4*unsigned(pass));
 else if(mode==0xfc||mode==0xff){chosen=battleActorHandle(selected);mode=a.i32(0x14)!=0?4:0;}
 else if(mode==0xfd){chosen=a.u64(0x618);mode=b.actor(actor(chosen)).i32(0x14)!=0?4:0;}
 else if(mode==0xfe){
  const int n=v.i32(0x6d78);if(n<0||n>13)throw Unsupported("BSC copied action targets exceed original list");
  for(int i=0;i<n;++i){const auto h=v.u64(0x6d80+8*unsigned(i));if(h)(void)actor(h);}
  v.put32(0x7f08,std::uint32_t(n));v.put32(0x7e9c,std::uint32_t(n));
  for(int i=0;i<n;++i){const auto h=v.u64(0x6d80+8*unsigned(i));v.put64(0x7f10+8*unsigned(i),h);v.put64(0x7ea0+8*unsigned(i),h);}
  for(unsigned p=0x7f80;p<=0x7fe0;p+=8)v.put64(p,0);
  return true; // Frame mode/slot, mask and Cover count are deliberately intact.
 }
 if(chosen)(void)actor(chosen);
 clearBuffers(v);
 const auto random=[&](int side,unsigned mask=0){setBattleRandomTarget(b,g,partySlots,side,mask,(mask&8U)?std::optional<unsigned>(unsigned(selected)):std::nullopt);};
 const auto one=[&](unsigned mask=0){if(chosen)add(b,actor(chosen),mask);};
 switch(mode){
 case 0:if(chosen&&b.actor(actor(chosen)).i32(0x14)==0)one();if(!v.u32(0x7e9c))random(0);break;
 case 1:for(unsigned i=0;i<partySlots;++i)add(b,i,0);break;
 case 2:random(0);break;
 case 3:for(unsigned i=0;i<partySlots;++i)if(b.actor(i).u32(0xb4)&0x80U)add(b,i,4);break;
 case 4:
  if(chosen&&b.actor(actor(chosen)).i32(0x14)==1)one();
  if(!v.u32(0x7e9c)){
   std::optional<unsigned> extra;
   if(a.i32(0x14)==0){if(!cursorEnemy)throw Unsupported("BSC target requires original enemy cursor ordering");extra=cursorEnemy();}
   if(extra){if(*extra<5||*extra>=13)throw Unsupported("BSC target cursor returned an invalid enemy slot");v.put64(0x7ea0,battleActorHandle(int(*extra)));v.put32(0x7e9c,1);}
   else random(1);
  }break;
 case 5:for(unsigned i=5;i<13;++i)add(b,i,0);break;
 case 6:case 10:random(1);break; // Original mode10 picks the monster side.
 case 7:for(unsigned i=5;i<13;++i)if(b.actor(i).u32(0xb4)&0x80U)add(b,i,4);break;
 case 8:for(unsigned i=0;i<13;++i)add(b,i,0);break; // Always all five party slots.
 case 9:one();break;
 case 11:for(unsigned i=a.i32(0x14)!=0?5:0;i<(a.i32(0x14)!=0?13:partySlots);++i)if(b.actor(i).i32(4)!=selected)add(b,i,0);break;
 case 12:random(a.i32(0x14)!=0,8);break;
 default:break; // Original dispatch clears lists for an unknown mode.
 }
 v.put32(0x7e98,0);const auto n=v.u32(0x7e9c);v.put32(0x7f08,n);
 for(unsigned i=0;i<n;++i)v.put64(0x7f10+8*i,v.u64(0x7ea0+8*i));
 const auto first=n?battleActorSlot(v.u64(0x7ea0)):std::nullopt;
 v.put32(at+0x24,mode);v.put32(at+0x28,first?*first:UINT32_MAX);return true;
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
}
