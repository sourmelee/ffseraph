#pragma once
#include "battle_scene.h"
#include "battle_models.h"

namespace seraph {
// Desktop keys produce the same list result consumed by BattleMenuMain and
// SelectTargetExec. They are a platform adapter, not emulated Android touches.
// A pointer (mouse) row stands for the list widget's own row event: the list control
// highlights on press and the lift picks the highlighted row (battle_menu.md §5/§6, the
// widget geometry being presentation). `list` is the widget index (0 commands, depth+1
// spell/item, depth+3 targets, 5 equipment, 6 the equipment-change hand boxes, 7 a
// combatant sprite (row = slot) and 8 a target-cursor button (row = id + 8)).
struct BattleMenuInput {
    bool up=false,down=false,left=false,right=false,confirm=false,cancel=false;
    int list=-1,row=-1;bool pick=false;
    bool pointerOn(int index,int count)const{return list==index && row>=0 && row<count;}
};
struct BattleMenuRows {
    int cursor=0,fontSize=18,itemHeight=43,columns=1;
    int remembered=-1; // JobsMenuListControl +0xe8: the single row ChangeTargetOne_or_All returns to
    std::vector<int> values;
    std::string heading;
};
struct BattleControls {
    std::array<BattleMenuRows,6> rows;
    std::array<std::unique_ptr<BattleMenuButton>,6> headings;
    std::array<std::vector<std::unique_ptr<BattleMenuButton>>,6> targetButtons;
    std::array<std::unique_ptr<BattleMenuButton>,2> actorSwitch;
    std::vector<std::array<std::string,2>> commands,items,spells;
    std::vector<std::string> enemies;
    std::vector<std::string> jobs,abilities;
    int language=1;
    // Archived checkpoints that stopped on Left/Right before 0.1.221 keep that stop.
    bool retainActorSwitchBoundary=false;
};
std::vector<std::vector<std::string>> battleLocalizedSection(const Bytes&,unsigned header,int fields,int language);
void loadBattleControlMessages(BattleControls&,const Bytes&,int language);
void initializeBattleControlLists(BattleControls&,BattleSceneWork&);
void releaseBattleControlList(BattleControls&,BattleSceneWork&,unsigned);
void prepareBattleCommandList(BattleControls&,BattleSceneWork&,BattleState&,const std::string& name);
void updateBattleCommandRows(BattleControls&,BattleSceneWork&,const BattleState&);
std::optional<int> selectBattleCommandRow(BattleControls&,BattleSceneWork&,const BattleState&,const BattleMenuInput&);
void prepareBattleItemList(BattleControls&,BattleSceneWork&,const BattleState&,bool header,const std::string& equip,const std::string& back);
void updateBattleItemRows(BattleControls&,BattleSceneWork&,const BattleState&,const std::function<int(int)>&);
std::optional<int> selectBattleItemRow(BattleControls&,BattleSceneWork&,const BattleState&,const BattleMenuInput&);
void prepareBattleEquipmentList(BattleControls&,BattleSceneWork&,BattleState&,const std::string& remove,const std::string& back);
void updateBattleEquipmentRows(BattleControls&,BattleSceneWork&,const BattleState&,const std::function<int(int)>&);
struct BattleEquipmentSelection {std::optional<int> hand,row;bool useEquipped=false;};
BattleEquipmentSelection selectBattleEquipmentRow(BattleControls&,BattleSceneWork&,const BattleState&,const BattleMenuInput&);
std::vector<int> battleTargetIDs(const BattleState&,unsigned partySlots,int mode,unsigned flags,
    const std::array<BattlePlayerModel,13>&);
using BattleTargetName=std::function<std::string(int)>;
void startBattleTargetSelection(BattleControls&,BattleSceneWork&,BattleState&,unsigned flags,
    unsigned partySlots,const std::array<BattlePlayerModel,13>&,const BattleTargetName&,const std::string& cancel);
bool stepBattleTargetSelection(BattleControls&,BattleSceneWork&,BattleState&,unsigned partySlots,
    const std::array<BattlePlayerModel,13>&,const BattleTargetName&,const std::string& cancel,
    const BattleMenuInput&,const std::function<void(int)>& sound);
}
