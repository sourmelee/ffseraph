#pragma once
#include "battle_state.h"
namespace seraph {
struct BattleActionServices {
    bool retainEnemyFallback=false,retainTargetModes=false;
    bool retainRowChange=false,retainCover=false;
    std::function<std::optional<unsigned>(unsigned)> enemyFallback;
    std::function<void(unsigned)> hideStatus,flashPalette,restoreStatusPalette,attackMotion,waitAnimation,initATBWait;
    std::function<void(unsigned,int)> setAnimation;
    std::function<void(unsigned,bool)> attackEffect;
    std::function<void(int)> statusMessage;
    std::function<bool(unsigned)> moveHome,returnHome;
    std::function<bool(unsigned,int)> isBothHand;
    std::function<void()> checkEnemyPosition;
    std::function<int(unsigned,int,int)> checkFusion;
    std::function<void(unsigned,int)> learnFusion;
    std::function<void(unsigned)> playFusionEffect;
    std::function<void(unsigned)> moveForward;
    std::function<void(unsigned)> changeRow;
    std::function<std::array<float,2>(unsigned,bool)> coverPosition;
    std::function<void(unsigned,std::array<float,2>,int)> placeCover;
    std::function<void(int)> commandMessage;
    std::function<void(unsigned,unsigned,int,int)> startScript;
    std::function<void(unsigned)> startEnemyDisappearance;
    std::function<void(unsigned)> startEnemyReturn;
    std::function<void(unsigned)> startZantetsukenDisappearance; // EneActionZanntetuDead step 0 presentation.
    std::function<void(unsigned,bool)> setVisible;
    std::function<void(int)> reserveSecondarySE;
    std::function<void()> stopSecondarySE;
    std::function<void(unsigned)> spellAction,enemyTransform;
    std::function<void(unsigned)> bossDeath;
};
void setBattleStartAction(BattleState&,const BattlePersistentState&,unsigned,int,const BattleActionServices&,bool keepStatus=false);
void setBattlePlayAction(BattleState&,const BattlePersistentState&,unsigned,int,const BattleActionServices&);
void resetBattleAction(BattleState&,unsigned);
void resolveBattleAttackTargets(BattleState&);
bool checkBattleProtect(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned attacker,unsigned target);
bool execBattleCharacterActions(BattleState&,BattlePersistentState&,unsigned partySlots,const BattleActionServices&);
bool battleFusionLegacyBoundary(const std::string&);
}
