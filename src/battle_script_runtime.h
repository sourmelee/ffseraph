#pragma once
#include "battle_scene.h"

namespace seraph {
struct FieldItemInventory;
inline constexpr std::uint64_t nativeBattleScriptBufferHandle=1;
inline constexpr const char* battleScriptOtherValueLegacyReason=": BSC_SetValue type 6: formation ";
// Archived stops at script opcodes that 0.1.207 owns: 0x50 MOVE everywhere; 0x32 / 0x33 SHAKE
// and 0xe6 ACTOR_ORDER in shared action scripts.
// Archived stops at an ATK_CAST payload outside the scripted HP family, owned from 0.1.207.
inline bool battleScriptCastLegacyBoundary(const std::string& reason) {
    return reason.find(": Script ATTACK magic requires its native damage payload owner: formation ")!=std::string::npos;
}
inline bool battleScriptSceneCastLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=110 ")!=std::string::npos&&reason.find(": Opcode 110 has not been reconstructed: formation ")!=std::string::npos;
}
// Archived stops at ATTACK_MODS (0x71) in a bank-0 frame, owned from 0.1.248.
inline bool battleScriptSceneModifierLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=113 ")!=std::string::npos&&reason.find(": Opcode 113 has not been reconstructed: formation ")!=std::string::npos;
}
// Archived stops at ATTACK sub-operations 1 / 2 (ATK_MAGIC), owned from 0.1.208.
inline bool battleScriptNormalMagicLegacyBoundary(const std::string& reason) {
    return reason.find(": Battle script ATTACK sub-operation requires its native owner: formation ")!=std::string::npos;
}
// Archived stops at value bank 1 (actor script words), owned from 0.1.208.
inline bool battleScriptActorVariableLegacyBoundary(const std::string& reason) {
    return reason.find(": BSC_SetValue type 1: formation ")!=std::string::npos||reason.find(": BSC_GetValue type 1 key ")!=std::string::npos;
}
inline bool battleScriptItemValueLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        (reason.find(": BSC_GetValue type 4 key ")!=std::string::npos||
         reason.find(": BSC_SetValue type 4: formation ")!=std::string::npos);
}
inline bool battleScriptLearnedLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=9 ")!=std::string::npos&&
        reason.find(": Battle condition subtype 5: formation ")!=std::string::npos;
}
// Archived stops at SHOW / HIDE (0xdc / 0xdd) and EVENT_START_ON / _OFF (0xfa / 0xfc), owned from 0.1.211.
inline bool battleScriptEventStartLegacyBoundary(const std::string& reason) {
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    for(const char* op:{"220","221","250","252"})
        if(reason.find(std::string(" opcode=")+op+" ")!=std::string::npos&&
            reason.find(std::string(": Opcode ")+op+" has not been reconstructed: formation ")!=std::string::npos)return true;
    return false;
}
inline bool battleScriptEventReviveLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=251 ")!=std::string::npos&&reason.find(": Opcode 251 has not been reconstructed: formation ")!=std::string::npos;
}
// Archived stops at opcode 0x11 BOTTOM_MSG_WAIT, owned from 0.1.209.
inline bool battleScriptStatusBitsLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=55 ")!=std::string::npos&&reason.find(": Opcode 55 has not been reconstructed: formation ")!=std::string::npos;
}
inline bool battleScriptBottomWaitLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=17 ")!=std::string::npos&&reason.find(": Opcode 17 has not been reconstructed: formation ")!=std::string::npos;
}
inline bool battleScriptClearCommandLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=105 ")!=std::string::npos&&reason.find(": Opcode 105 has not been reconstructed: formation ")!=std::string::npos;
}
inline bool battleScriptBottomMessageLegacyBoundary(const std::string& reason) {
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    for(const std::string id:{"15","16"})
        if(reason.find(" opcode="+id+" ")!=std::string::npos&&
            reason.find(": Opcode "+id+" has not been reconstructed: formation ")!=std::string::npos)return true;
    return false;
}
inline bool battleScriptStatusConditionLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=9 ")!=std::string::npos&&
        (reason.find(": BSC status condition requires initialized selected-actor status: formation ")!=std::string::npos||
         reason.find(": BSC status field ")!=std::string::npos);
}
inline bool battleScriptHitConditionLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=9 ")!=std::string::npos&&
        reason.find(": Battle condition subtype 3: formation ")!=std::string::npos;
}
inline bool battleScriptMoveLegacyBoundary(const std::string& reason) {
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    for(const int opcode:{50,51,80,230}) {
        const auto id=std::to_string(opcode);
        if(reason.find(" opcode="+id+" ")!=std::string::npos&&reason.find(": Opcode "+id+" has not been reconstructed: formation ")!=std::string::npos)return true;
    }
    return false;
}
inline bool battleScriptEnemyModelLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=53 ")!=std::string::npos&&
        reason.find(": Opcode 53 has not been reconstructed: formation ")!=std::string::npos;
}
inline bool battleScriptPlayerModelLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=56 ")!=std::string::npos&&
        reason.find(": Opcode 56 has not been reconstructed: formation ")!=std::string::npos;
}
inline bool battleScriptJoinLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=61 ")!=std::string::npos&&
        reason.find(": Opcode 61 has not been reconstructed: formation ")!=std::string::npos;
}
inline bool battleScriptPositionLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=83 ")!=std::string::npos&&
        reason.find(": Opcode 83 has not been reconstructed: formation ")!=std::string::npos;
}
inline bool battleScriptImpactLegacyBoundary(const std::string& reason) {
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    if(reason.find(": Native BSC actor parameter write 5 requires its original handler: formation ")!=std::string::npos)return true;
    for(const std::string id:{"102","103","111","112","245","246"})
        if(reason.find(" opcode="+id+" ")!=std::string::npos&&
           reason.find(": Opcode "+id+" has not been reconstructed: formation ")!=std::string::npos)return true;
    return false;
}
inline bool battleScriptDeathEndLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(": Native END_ACTION retained before DeadBtlCharacter(owner,false): formation ")!=std::string::npos;
}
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
bool battleScriptEffectRoleLegacyBoundary(const std::string&);
bool battleScriptRecoveryFrame(const BattleState&,const BattleScriptBuffer&);
bool battleScriptEscapeFrame(const BattleState&,const BattleScriptBuffer&);
bool battleScriptEscapeLegacyBoundary(const std::string&);
inline bool battleScriptStartFlagsLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)==0&&
        reason.find(" opcode=7 ")!=std::string::npos&&reason.find(": BSC flag bank 5 key 8: formation ")!=std::string::npos;
}
// Audited bank-1 action scripts that use the shared physical, magic and visual owners.
// 48, 92, 95, 111 and 145 were admitted in 0.1.204, 40 more in 0.1.207 and 86, 89, 90, 97, 101, 110, 114, 121, 127, 134, 148, 165, 175, 177,
// 184, 188 and 193 in 0.1.208 (reports/player-abilities-milestone-207.md, -208.md).
inline constexpr std::array<unsigned,163> sharedBattleActionScripts{
    47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,83,84,85,86,88,89,90,91,
    92,94,95,96,97,98,100,101,107,109,110,111,112,113,114,116,121,127,128,129,134,135,136,137,
    138,139,140,141,142,143,144,145,146,147,148,149,150,151,165,166,169,170,172,173,175,176,177,178,
    180,181,184,185,186,188,192,193,194,195,196,197,198,201,203,280,281,284,285,286,287,289,290,292,
    293,294,295,323,328,363,397,402,408,409,411,412,413,414,415,416,417,418,419,421,437,438,441,442,444,
    445,447,450,451,452,453,454,455,457,458,459,461,462,463,464,466,469,470,471,472,475,476,479,480,488,
    489,491,495,497,500,501,502,503,504,505,506,507,509,510,837,846,848};
bool battleSharedActionScriptFrame(const BattleState&,const BattleScriptBuffer&);
// JOIN_PARTY (0x3D) callees outside the battle image, in the order BattleScriptExec case 0x3d
// calls them (libjniproxy_c.c 69669; FFOracle bsc_exec._join_party).
struct BattleScriptJoinServices {
    std::function<void(int,int)> setPartyMember;    // FieldClass::SetPartyMember(actor +4, character)
    std::function<void(unsigned,int)> setPlayerParam; // SetBtlPlayerParam(actor, character)
    std::function<void(unsigned)> waitAnimation;    // SetChrWaitAnim
    std::function<void(unsigned)> hideStatus;       // SetChrStatusNoDisp
    // Object reference point at the base position, drawn from base x + 272, then MoveBasePos(actor, 12, true).
    std::function<void(unsigned)> enter;
    explicit operator bool() const {return setPartyMember&&setPlayerParam&&waitAnimation&&hideStatus&&enter;}
};
// True when a character joined. Nothing happens when a present party actor already has the
// character id or no party actor slot is absent.
bool joinBattleScriptParty(BattleState&,unsigned partySlots,unsigned character,const BattleScriptJoinServices&,
    const std::function<void(unsigned)>& initATBWait);
struct BattleScriptVisualServices {
    FieldMoney* money=nullptr;
    FieldItemInventory* inventory=nullptr;
    std::function<bool(int,unsigned,int)> learned; // Persistent member ID, kind, learned record ID.
    bool steal=false;
    std::function<void(int,int)> addItem;
    bool retainOtherValueBoundary=false;
    bool retainEffectRoleBoundary=false;
    bool formulaAttack=false; // Scoped owner for ATTACK sub-op 4.
    bool formulaRecovery=false; // The verified HP/MP recovery scripts share their presentation and damage phase.
    std::function<void()> disableBattleAuto;
    bool scriptEscape=false; // Native battle start flags and phase-5 transition.
    bool startFlags=false; // BSC bank 5 low selectors reference BattleInitiative's word.
    bool sharedAction=false;
    bool impact=false; // Shared attack modifiers and monster damage-phase services.
    bool shake=false; // SHAKE / SHAKE_STOP use the battle background owner in either bank.
    std::function<void(unsigned)> finishScriptedDeath;
    bool bottomMessageWait=false; // Opcode 0x11; false retains its archived boundary.
    bool statusBits=false; // Opcode 0x37; false retains its archived boundary.
    bool actorVariables=false; // Value bank 1; false retains the archived value-bank boundaries.
    bool normalMagic=false; // ATTACK sub-ops 1 / 2; false retains the archived sub-operation boundary.
    bool castPayloads=false; // ATK_CAST payloads from every owned spell family; false retains the archived HP-only boundary.
    bool sceneCast=false; // ATK_CAST in bank-0 AI and encounter scripts.
    // ATK_PHYSICAL (sub-op 0) in bank-0 scripts; false retains the archived
    // "ATTACK sub-operation requires its native owner" boundary.
    bool scenePhysical=false;
    bool sceneModifiers=false; // ATTACK_MODS / ATTACK_MODS_CLEAR (0x71 / 0x72) in bank-0 scripts.
    BattleScriptJoinServices join; // JOIN_PARTY; unset retains the archived opcode-61 boundary.
    bool genericTargets=false; // Explicit contract owner; false retains the archived adapter.
    std::function<std::optional<unsigned>()> cursorEnemyTarget;
    int dragoonJump=0; // Exact ordinary Jump takeoff822 and landing823 frames.
    int boostJump=0; // Exact retail takeoff162 and landing845 frames.
    std::function<bool(int,unsigned)> commandChange;
    int scriptedStrikes=0; // Exact bank1/script161 or164 frames only.
    std::function<void(int,unsigned)> actorOrder;
    std::function<void(int,unsigned,int,int,unsigned)> move; // Opcode 0x50; unset retains its archived boundary.
    std::function<void(int,unsigned,int,int)> position;
    std::function<bool(int,int,int,bool)> enemyModel;
    std::function<void(int,unsigned,unsigned,unsigned)> playerModel;
    int scriptedPhysical=0; // Only exact bank1/script158 or159 frames in live play.
    std::function<void(int,unsigned,unsigned,unsigned)> paletteEffect;
    bool scriptedRevival=false; // Explicitly enabled only for the admitted bank1/script202 frame.
    std::function<void(unsigned)> waitAnimation;
    bool actorFields=false; // Explicit live owner for the newly integrated raw fields/flag family.
    bool retainScalarBoundary=false;
    bool partyAttack=false; // Explicit-target party Attack, magic and item actions.
    std::function<void(unsigned)> partyActionHideStatus; // SetStartAction for a party actor without a pending action.
    bool retainEnemyMagicRequestBoundary=false;
    bool retainDefaultTargetBoundary=false; // Archived "default target selection" stops.
    bool retainStatusConditionBoundary=false;
    bool retainHitConditionBoundary=false;
    std::function<void(int,unsigned,bool)> animation;
    std::function<void(int,unsigned,unsigned,unsigned,unsigned,bool)> paletteFade;
    std::function<void(int,unsigned)> paletteNormal;
    std::function<void(int,unsigned,bool)> showActors,eventStart;
    std::function<void(int,unsigned)> eventStartRevive;
    std::function<void(int,int,unsigned,bool,unsigned,int,unsigned,unsigned)> effect;
    std::function<std::string(int)> topMessageText;
    std::function<void(int)> bottomMessage;
    std::function<void()> closeBottomMessage;
    std::function<void(unsigned)> reserveBgm;
    std::function<void(unsigned)> secondarySound;
    std::function<void(unsigned)> clearWaitEffect;
    std::function<void(unsigned,unsigned)> loadBackground;                // texture 12 owner
    std::function<void(int,unsigned,unsigned,bool)> backgroundFade;
    std::function<void(unsigned,unsigned,int,unsigned)> backgroundEffect;  // SetBtlBgEffect(slot, bank, entry, variant)
    std::function<void(unsigned)> stopBackgroundEffect;                     // BG_EFFECT mode != 0
};
bool startNativeBattleScript(BattleState&,const BattleScriptBuffer&,unsigned bank,
    unsigned actor,int mode,int id,const std::function<void(const char*)>& record={});
bool execNativeBattleScript(BattleScriptRuntimeWork&,BattleState&,const BattleScriptBuffer&,
    BattlePersistentState&,unsigned partySlots,const std::function<void(const char*)>& record={},
    const std::function<void()>& checkEnemyPosition={},const std::function<void(unsigned)>& initATBWait={},
    const BattleScriptVisualServices& visuals={});
}
