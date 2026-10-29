#include "battle_script_physical.h"
#include "battle_action_exec.h"
namespace seraph {
int battleDragoonJumpScriptFrame(const BattleState& b,const BattleScriptBuffer& script){
 const auto v=b.view();const int top=v.i32(0x81c0);if(top<0||top>=32||!script.references||script.bytes.data.empty())return 0;
 const unsigned at=0x81cc+0x2c*unsigned(top);if(v.u32(at)!=1||v.i32(at+4)!=4)return 0;
 const auto pc=v.u32(at+0x14);for(int id:{822,823})if(pc>=mainEntry(script.bytes,1,id).record+8&&pc<mainEntry(script.bytes,1,id+1).record)return id;return 0;
}
bool transferBattleDragoonJumpCommand(BattleState& b,BattlePersistentState& g,int selected,unsigned command,const BattleCommandCommitServices& services){
 if(std::uint32_t(selected)>=13)return false;
 if(command!=23||!g.commands.count(23)||g.commands.at(23).view().u8(0x26)!=0||g.commands.at(23).view().u16(0x28)!=824)
  throw Unsupported("Dragoon Jump requires its original command23 landing owner");
 auto a=b.actor(unsigned(selected));bool pending=false;for(unsigned k=0;k<13;++k)pending|=b.view().i32(0x8138+4*k)==a.i32(4);
 if(a.u8(0x504)&&(!pending||a.i32(0x608)<0||a.i32(0x608)>=8))throw Unsupported("Dragoon Jump command transfer requires its actual action stack");
 if(a.u64(0x188)||!services.clearWaitEffect)throw Unsupported("Dragoon Jump command transfer requires owned wait-effect cleanup");
 if(!(a.u8(0xb4)&0xc0U)&&a.u8(0)&&a.i32(0x14)==0&&(!a.u64(8)||!g.members.count(int(a.u64(8)-1))))throw Unsupported("Dragoon Jump command requires its persistent member");
 b.view().put8(0x7c6c,0);while(a.u8(0x504))resetBattleAction(b,unsigned(selected));
 setBattleCommand(b,g,unsigned(selected),23,services);a.put32(0xbc,(a.u32(0xbc)&0xffcfffffU)|0x100000U);return true;
}
}
