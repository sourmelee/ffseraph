#include "battle_auto_command.h"
#include "battle_ailments.h"
#include "battle_shapes.h"
namespace seraph {
bool checkBattlePlayerAutoCommand(BattleState& b,BattlePersistentState& game,unsigned slot,const BattleAutoCommandServices& services){
    auto a=b.actor(slot);auto status=a.u32(0xb4);
    if(!(status&0x600U)){
        if(!services.startGuestScript)throw Unsupported("CheckPlayerAutoCommand requires real StartBattleScript");
        return services.startGuestScript(slot,a.i32(0x18));
    }
    if(!services.setCommand || (b.view().u64(0x6e20)==battleActorHandle(int(slot))&&!services.cancelMenu))
        throw Unsupported("CheckPlayerAutoCommand requires original menu/command ownership");
    if(b.view().u64(0x6e20)==battleActorHandle(int(slot))){services.cancelMenu();status=a.u32(0xb4);}
    a.put64(0x4a0,battleActorHandle(int(slot)));
    int mode=4;
    if(status&0x400U){mode=game.random.rand(9999)>6999?6:2;status=a.u32(0xb4);}
    else a.put64(0x4a0,0);
    a.put32(0x490,mode);a.put32(0x478,1);
    if((status&0x200U)&&mode==6){
        bool ended=false;
        for(unsigned p=0x2b4;p<0x3b4;p+=4){const auto id=a.i32(p);if(id<0){ended=true;break;}
            const auto it=game.commands.find(id);if(it==game.commands.end())throw Unsupported("Automatic Attack requires original command data");
            const auto c=it->second.view();if(c.u8(0x26)==1){if(c.u8(0x1c)&8U)a.put32(0x490,5);ended=true;break;}}
        if(!ended)throw Unsupported("Automatic Attack requires a terminated command list");
    }
    services.setCommand(slot,1);return true;
}
bool checkBattleEnemyAutoAction(BattleState& b,BattlePersistentState& game,unsigned slot,const BattleAutoCommandServices& services){
    auto a=b.actor(slot);const auto status=a.u32(0xb4);int mode;
    if(!(status&0x200U)){
        if(!(status&0x400U))return false;
        if(a.i32(0x18)!=-1){if(!services.hasConfusedScript)throw Unsupported("Enemy Confuse requires original hook lookup");
            if(services.hasConfusedScript(a.i32(0x18)))return false;}
        b.view().put32(0x81c4,1);mode=game.random.rand(9999)<=6999?6:2;
    }else{b.view().put32(0x81c4,1);mode=!(status&0x400U)||game.random.rand(9999)>6999?2:6;}
    a.put32(0x434,mode);a.put64(0x448,0);a.put32(0x41c,0);a.put32(0x420,1);return true;
}
bool addBattleAutoStatus(BattleState& b,BattlePersistentState& game,unsigned slot,const BattleDeathServices& services,
    const std::function<bool(unsigned)>& autoCommand){
    auto a=b.actor(slot);const auto pending=a.u32(0xe4);
    if(pending&~0x1e7fU)throw Unsupported("AddStatus requires its native unowned ailment handler");
    if(pending&0x40U){a.put32(0xe4,pending&~0x600U);const bool result=addBattleShapeStatus(b,slot,services);a.put32(0xe4,pending);return result;}
    if((pending&0x600U)&&(a.u32(0xbc)&0x380000U)&&!autoCommand)throw Unsupported("AddStatus requires automatic command ownership");
    a.put32(0xe4,pending&0xcU);addBattleBasicAilments(b,slot,services.clearWaitEffect);a.put32(0xe4,pending);
    if(pending&0x600U){
        a.put32(0xb4,a.u32(0xb4)|(pending&0x600U));clearBattleGuard(b,slot,services);
        const int base=a.u64(0x4f0)==battleActorHandle(int(slot))?9:8;
        if(pending&0x400U)a.put32(0x238,base+game.random.rand(3)-1);else a.put32(0x23c,base);
        const auto result=a.u32(0xbc);clearBattleCommand(b,slot);if(result&0x380000U)autoCommand(slot);
    }
    a.put32(0xe4,pending&~0x60cU);const bool result=addBattleShapeStatus(b,slot,services);a.put32(0xe4,pending);return result;
}
void clearBattleAutoStatus(BattleState& b,unsigned slot){
    auto a=b.actor(slot);const auto removed=a.u32(0xdc)&a.u32(0xb4);
    if(removed&~0x5f7fU)throw Unsupported("ClsStatus requires its native unowned ailment handler");
    // Native clears these first, including gradual Stone when Stone is cured.
    a.put32(0xb4,a.u32(0xb4)&~((removed&0x414cU)|((removed&0x40U)?0x100U:0U)));
    if(removed&0x600U){a.put32(0xb4,a.u32(0xb4)&~(removed&0x600U));clearBattleCommand(b,slot);}
    clearBattleShapeStatus(b,slot);
}
bool autoStatusLegacyStepOwned(const BattleState& b,bool clearing){
    for(unsigned slot=0;slot<13;++slot){const auto a=b.actor(slot);if(!a.u8(0)||!(a.u32(0xbc)&0x400U))continue;
        const auto mask=clearing?(a.u32(0xdc)&a.u32(0xb4)):a.u32(0xe4);
        return (mask&0x600U)&&!(mask&~(clearing?0x5f7fU:0x1e7fU));}return false;
}
}
