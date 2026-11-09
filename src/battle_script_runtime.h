#pragma once
#include "battle_scene.h"

namespace seraph {
inline constexpr std::uint64_t nativeBattleScriptBufferHandle=1;
inline constexpr const char* battleScriptOtherValueLegacyReason=": BSC_SetValue type 6: formation ";
struct FieldMoney;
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
bool battleScriptActorFlag(const BattleState&,int selected,int key);
std::int32_t battleScriptVariable(const BattleState&,int key);
std::int32_t battleScriptOtherValue(const BattleState&,unsigned partySlots,FieldMoney*,int key);
void setBattleScriptActorFlag(BattleState&,int selected,int key,bool);
std::optional<std::int32_t> battleScriptActorParameter(const BattleState&,int selected,std::uint32_t key,bool plainFields=true);
void setBattleScriptActorParameter(BattleState&,int selected,std::uint32_t key,std::int32_t,bool plainFields=true);
bool battleScriptScalarLegacyBoundary(const std::string&);
bool battleScriptFormulaLegacyBoundary(const std::string&);
bool battleScriptRecoveryFrame(const BattleState&,const BattleScriptBuffer&);
bool battleScriptEscapeFrame(const BattleState&,const BattleScriptBuffer&);
bool battleScriptEscapeLegacyBoundary(const std::string&);
// Audited bank-1 action scripts that use the shared physical, magic and visual owners.
inline constexpr std::array<unsigned,5> sharedBattleActionScripts{48,92,95,111,145};
bool battleSharedActionScriptFrame(const BattleState&,const BattleScriptBuffer&);
struct BattleScriptVisualServices {
    FieldMoney* money=nullptr;
    bool steal=false;
    std::function<void(int,int)> addItem;
    bool retainOtherValueBoundary=false;
    bool formulaAttack=false; // Scoped owner for ATTACK sub-op 4.
    bool formulaRecovery=false; // The verified HP/MP recovery scripts share their presentation and damage phase.
    bool scriptEscape=false; // Native battle start flags and phase-5 transition.
    bool sharedAction=false;
    bool genericTargets=false; // Explicit contract owner; false retains the archived adapter.
    std::function<std::optional<unsigned>()> cursorEnemyTarget;
    int dragoonJump=0; // Exact ordinary Jump takeoff822 and landing823 frames.
    int boostJump=0; // Exact retail takeoff162 and landing845 frames.
    std::function<bool(int,unsigned)> commandChange;
    int scriptedStrikes=0; // Exact bank1/script161 or164 frames only.
    std::function<void(int,unsigned)> actorOrder;
    int scriptedPhysical=0; // Only exact bank1/script158 or159 frames in live play.
    std::function<void(int,unsigned,unsigned,unsigned)> paletteEffect;
    bool scriptedRevival=false; // Explicitly enabled only for the admitted bank1/script202 frame.
    std::function<void(unsigned)> waitAnimation;
    bool actorFields=false; // Explicit live owner for the newly integrated raw fields/flag family.
    bool retainScalarBoundary=false;
    bool partyAttack=false; // Explicit-target Attack child on an existing party action.
    bool retainEnemyMagicRequestBoundary=false;
    std::function<void(int,unsigned,bool)> animation;
    std::function<void(int,unsigned,unsigned,unsigned,unsigned,bool)> paletteFade;
    std::function<void(int,unsigned)> paletteNormal;
    std::function<void(int,int,unsigned,bool,unsigned,int,unsigned,unsigned)> effect;
    std::function<std::string(int)> topMessageText;
    std::function<void(unsigned)> secondarySound;
};
bool startNativeBattleScript(BattleState&,const BattleScriptBuffer&,unsigned bank,
    unsigned actor,int mode,int id,const std::function<void(const char*)>& record={});
bool execNativeBattleScript(BattleScriptRuntimeWork&,BattleState&,const BattleScriptBuffer&,
    BattlePersistentState&,unsigned partySlots,const std::function<void(const char*)>& record={},
    const std::function<void()>& checkEnemyPosition={},const std::function<void(unsigned)>& initATBWait={},
    const BattleScriptVisualServices& visuals={});
}
