#include "battle_script_physical.h"
#include "battle_script_revival.h"
#include "battle_action_exec.h"
#include "battle_actors.h"
#include "battle_physical.h"
#include "battle_spells.h"
namespace seraph {
int battleBoostJumpScriptFrame(const BattleState& b,const BattleScriptBuffer& script){
 const auto v=b.view();const int top=v.i32(0x81c0);if(top<0||top>=32||!script.references||script.bytes.data.empty())return 0;
 const unsigned at=0x81cc+0x2c*unsigned(top);if(v.u32(at)!=1||v.i32(at+4)!=4)return 0;
 const auto pc=v.u32(at+0x14);for(int id:{162,845})if(pc>=mainEntry(script.bytes,1,id).record+8&&pc<mainEntry(script.bytes,1,id+1).record)return id;return 0;
}
bool transferBattleBoostJumpCommand(BattleState& b,BattlePersistentState& g,int selected,unsigned command,const BattleCommandCommitServices& services){
 if(std::uint32_t(selected)>=13)return false;
 if(command!=45||!g.commands.count(45)||g.commands.at(45).view().u8(0x26)!=0||g.commands.at(45).view().u16(0x28)!=846)
  throw Unsupported("Boost Jump requires its original command45 landing owner");
 auto a=b.actor(unsigned(selected));bool pending=false;for(unsigned k=0;k<13;++k)pending|=b.view().i32(0x8138+4*k)==a.i32(4);
 if(a.u8(0x504)&&(!pending||a.i32(0x608)<0||a.i32(0x608)>=8))throw Unsupported("Boost Jump command transfer requires its actual action stack");
 if(a.u64(0x188)||!services.clearWaitEffect)throw Unsupported("Boost Jump command transfer requires owned wait-effect cleanup");
 if(!(a.u8(0xb4)&0xc0U)&&a.u8(0)&&a.i32(0x14)==0&&(!a.u64(8)||!g.members.count(int(a.u64(8)-1))))throw Unsupported("Boost Jump command requires its persistent member");
 b.view().put8(0x7c6c,0);while(a.u8(0x504))resetBattleAction(b,unsigned(selected));
 setBattleCommand(b,g,unsigned(selected),45,services);a.put32(0xbc,(a.u32(0xbc)&0xffcfffffU)|0x100000U);return true;
}
void setBattleScriptShake(BattleState& b,bool active,unsigned x,unsigned y,unsigned frequency){
 if(x>255||y>255||frequency>255)throw Unsupported("Battle script shake requires byte operands");
 auto v=b.view();for(unsigned off=0xe4;off<=0xfc;off+=4)v.put32(off,0);
 if(active){v.put32(0xe4,1);v.put32(0xf0,x);v.put32(0xf4,y);v.put32(0xfc,frequency);}
}
int battleStrikeScriptFrame(const BattleState& b,const BattleScriptBuffer& script){
 const auto v=b.view();const int top=v.i32(0x81c0);if(top<0||top>=32||!script.references||script.bytes.data.empty())return 0;
 const unsigned at=0x81cc+0x2c*unsigned(top);if(v.u32(at)!=1||v.i32(at+4)!=4)return 0;
 const auto pc=v.u32(at+0x14);for(int id:{161,164})if(pc>=mainEntry(script.bytes,1,id).record+8&&pc<mainEntry(script.bytes,1,id+1).record)return id;return 0;
}
int battlePhysicalScriptFrame(const BattleState& b,const BattleScriptBuffer& script){
 const auto v=b.view();const int top=v.i32(0x81c0);if(top<0||top>=32||!script.references||script.bytes.data.empty())return 0;
 const unsigned at=0x81cc+0x2c*unsigned(top);if(v.u32(at)!=1||v.i32(at+4)!=4)return 0;
 const auto pc=v.u32(at+0x14);for(int id:{158,159})if(pc>=mainEntry(script.bytes,1,id).record+8&&pc<mainEntry(script.bytes,1,id+1).record)return id;return 0;
}
void applyBattleScriptPhysicalAttack(BattleState& b,BattlePersistentState& g,int selected,int power,unsigned element,unsigned race,int status,bool heal){
 if(std::uint32_t(selected)>=13)return;auto a=b.actor(unsigned(selected));const MemberStatusImage* member=nullptr;
 if(a.u64(8)){const auto it=g.members.find(int(a.u64(8)-1));if(it==g.members.end())throw Unsupported("Script physical attack requires its persistent member");member=&it->second;}
 setBattleUseWeaponParam(a,member,g,a.i32(0x174));const auto mods=b.view().u32(0x81c8);a.put32(0xa8,std::uint32_t(power));setBattleScriptAttackModifiers(b,selected,element,race,status);b.view().put32(0x81c8,mods);
 resolveBattleAttackTargets(b);auto v=b.view();const auto n=v.u32(0x7e9c);
 for(unsigned i=0;i<n;++i){const auto k=battleActorSlot(v.u64(0x7ea0+8*i));if(!k||*k<0||*k>=13)throw Unsupported("Script physical attack requires its resolved actor");auto t=b.actor(unsigned(*k));
  if(!(v.u32(0x7df0)&0x200U)){t.put64(0x4f0,battleActorHandle(selected));t.put32(0x4f8,a.u32(0x418));t.put32(0x4fc,a.u32(0x46c));}}
 for(unsigned i=0;i<n;++i)setBattleNormalPhysicalAttack(b,g,unsigned(selected),unsigned(*battleActorSlot(v.u64(0x7ea0+8*i))),heal);
 a.put32(0xa8,100);clearBattleScriptAttackModifiers(b,selected);b.view().put32(0x81c8,mods);
}
void applyBattleScriptNormalMagicAttack(BattleState& b,BattlePersistentState& g,int selected,bool useInt,bool heal,int power,int base,unsigned element,unsigned race,int status){
 if(std::uint32_t(selected)>=13)return;auto a=b.actor(unsigned(selected));
 const auto mods=b.view().u32(0x81c8);a.put32(0xa8,std::uint32_t(power));setBattleScriptAttackModifiers(b,selected,element,race,status);b.view().put32(0x81c8,mods);
 applyBattleTargetNormalMagicAttack(b,g,unsigned(selected),useInt,heal,base);
 a.put32(0xa8,100);clearBattleScriptAttackModifiers(b,selected);b.view().put32(0x81c8,mods);
}
void setBattleScriptImpact(BattleState& b,bool active,unsigned kind,int entry,unsigned variant){auto v=b.view();v.put8(0x81a8,active);if(active){v.put32(0x81ac,kind+1U);v.put32(0x81b0,std::uint32_t(entry));v.put32(0x81b4,variant);}}
void setBattleScriptPower(BattleState& b,int selected,int power){if(std::uint32_t(selected)<13)b.actor(unsigned(selected)).put32(0xa8,std::uint32_t(power));}
bool requestBattleScriptPartyUse(BattleState& b,const BattlePersistentState& g,int type,int id,const std::function<void()>& position,
 const std::function<void(unsigned)>& hideStatus){
 // BattleClass::BSC_SetAction (libjniproxy.so_new.c:101313), side-0 branch.
 auto v=b.view();const int top=v.i32(0x81c0);if(top<0||top>=32)throw Unsupported("Party BSC action requires its live frame");const unsigned at=0x81cc+0x2c*unsigned(top);const int k=v.i32(at+0x10);if(std::uint32_t(k)>=13)return false;
 auto a=b.actor(unsigned(k));const int pass=a.i32(0x41c),target=v.i32(at+0x28);
 bool pending=false;for(unsigned j=0;j<13;++j)pending|=v.i32(0x8138+4*j)==a.i32(4);
 if(a.i32(0x14)!=0||(pending&&(a.i32(0x608)<0||a.i32(0x608)>=24))||(!pending&&!hideStatus))throw Unsupported("Party BSC action requires its existing parent action");
 if(type!=1&&type!=2)throw Unsupported("Party BSC action type outside magic and item");
 if((type==1&&!g.magic.count(id))||(type==2&&!g.items.count(id)))throw Unsupported("Party BSC action requires its original record");
 if(v.i32(at+0x24)==-1)throw Unsupported("Native BSC_SetAction default target selection is not integrated");
 if(pass<0||pass>1||target>=13||!position)throw Unsupported("Party BSC action requires its explicit native target owners");
 const auto handle=target<0?0:battleActorHandle(target);a.put32(0x434+4*unsigned(pass),v.u32(at+0x24));a.put64(0x448+8*unsigned(pass),handle);a.put64(0x618,handle);
 a.put32(0xb8,a.u32(0xb8)&0xffff1fffU);a.put32(0xc0,a.u32(0xc0)&0xfffb071fU);
 // BSC_SetAttackStatus, as in the enemy branch (battle_action_request.cpp).
 const auto mods=v.u32(0x81c8);
 for(unsigned j=0;j<3;++j) if(mods&(1U<<j)) a.put32(0xb8,a.u32(0xb8)|(0x2000U<<j));
 constexpr std::array<unsigned,9> bits={0x20,0x40,0x80,0x800,0x1000,0x2000,0x4000,0x8000,0x40000};
 for(unsigned j=0;j<bits.size();++j) if(mods&(1U<<(j+3))) a.put32(0xc0,a.u32(0xc0)|bits[j]);
 if(mods&0x1000U) a.put32(0xc0,a.u32(0xc0)&~0x800U);
 a.put32(0x46c,std::uint32_t(id));a.put32(0x468,std::uint32_t(type));a.put32(0x424+4*unsigned(pass),std::uint32_t(id));
 BattleActionServices services;services.hideStatus=hideStatus;setBattlePlayAction(b,g,unsigned(k),2,services);position();return true;
}
bool requestBattleScriptPartyAttack(BattleState& b,const BattlePersistentState& g,const std::function<void()>& position,
 const std::function<void(unsigned)>& hideStatus){
 auto v=b.view();const int top=v.i32(0x81c0);if(top<0||top>=32)throw Unsupported("Party BSC attack requires its live frame");const unsigned at=0x81cc+0x2c*unsigned(top);const int k=v.i32(at+0x10);if(std::uint32_t(k)>=13)return false;
 auto a=b.actor(unsigned(k));const int pass=a.i32(0x41c),target=v.i32(at+0x28);const auto command=g.commands.find(1);
 bool pending=false;for(unsigned j=0;j<13;++j)pending|=v.i32(0x8138+4*j)==a.i32(4);
 if(a.i32(0x14)!=0||(pending&&(a.i32(0x608)<0||a.i32(0x608)>=24))||(!pending&&!hideStatus))throw Unsupported("Party BSC attack requires its existing parent action");
 if(pass<0||pass>1||target>=13||v.i32(at+0x24)==-1||command==g.commands.end()||command->second.view().u8(0x26)!=1||!position)throw Unsupported("Party BSC attack requires its explicit native target/command owners");
 const auto handle=target<0?0:battleActorHandle(target);a.put32(0x434+4*unsigned(pass),v.u32(at+0x24));a.put64(0x448+8*unsigned(pass),handle);a.put64(0x618,handle);
 const auto mods=v.u32(0x81c8),element=a.u32(0xac),race=a.u32(0xb0);clearBattleScriptAttackModifiers(b,k);setBattleScriptAttackModifiers(b,k,element,race,int(mods));
 a.put32(0x418,1);a.put32(0x468,0);BattleActionServices services;services.hideStatus=hideStatus;setBattlePlayAction(b,g,unsigned(k),1,services);position();return true;
}
}
