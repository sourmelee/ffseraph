#pragma once
#include "battle_scene.h"

namespace seraph {
inline constexpr std::uint64_t nativeBattleScriptBufferHandle=1;
struct BattleScriptInstruction {
    std::size_t pc=0,next=0;
    unsigned opcode=0;
    int owner=-1,selected=-1,selectedAfter=-1;
    Outcome outcome=Outcome::running;
    bool completed=false;
};
// Local cursor survives an unsupported callee. Saved PC changes only on
// yield/return; a popped frame retains all its original bytes.
struct BattleScriptRuntimeWork {
    bool active=false;
    int top=-1,sequence=-1;
    std::size_t cursor=0;
    unsigned instructions=0,completedFrames=0;
    std::unique_ptr<ScriptMachine> machine;
    State state;
    std::vector<BattleScriptInstruction> trace;
    std::optional<std::string> retainedBoundary;
};
bool startNativeBattleScript(BattleState&,const BattleScriptBuffer&,unsigned bank,
    unsigned actor,int mode,int id,const std::function<void(const char*)>& record={});
bool execNativeBattleScript(BattleScriptRuntimeWork&,BattleState&,const BattleScriptBuffer&,
    BattlePersistentState&,unsigned partySlots,const std::function<void(const char*)>& record={},
    const std::function<void()>& checkEnemyPosition={},const std::function<void(unsigned)>& initATBWait={});
}
