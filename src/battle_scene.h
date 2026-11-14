#pragma once
#include "battle_state.h"
#include "effect_runtime.h"
#include "field_resources.h"
#include <memory>

namespace seraph {
// GameClass's reference-counted bsc.dat buffer survives separate scene/script
// users. Get never acquires another reference. No script is executed by Load.
struct BattleScriptBuffer {
    Bytes bytes;
    unsigned references=0;
    void load(const std::function<Bytes()>&);
    void release();
};
// Native presentation owners. BC stores explicit handles, never host pointers.
// Constructing these does not choose commands, touch a result, or advance time.
struct BattleMenuButton {
    int style=0,id=0,image=-1,count=-1;
    std::string text;
    std::array<int,4> rect{};
    bool active=true,visible=true,selected=false,caption=false,touch=false;
    int alpha=160;
};
struct BattleMenuList {
    int id=0;
    std::array<int,4> rect{};
    bool initialized=false,visible=true,enabled=true,motion=false;
    float motionStep=0;
    int motionTarget=-1;
    // MenuItem scroll50/54 and velocity40/44. The configured drag threshold
    // above is not an automatic position animation.
    std::array<float,2> scroll{},velocity{},contentSize{};
    bool dragging=false,hovered=false,focused=false;
    std::vector<std::unique_ptr<BattleMenuButton>> buttons;
};
struct BattleMenuWidget {
    // active mirrors original consumed-input byte18; it never gates Update.
    bool initialized=true,active=false,visible=true;
    int resultType=0,resultItem=0,resultParam=0;
    std::vector<std::uint64_t> items;
};
struct BattleSceneWork {
    static constexpr std::uint64_t widgetHandle=1,listHandle=2,autoModeHandle=3,
        subListsHandle=4,subWidgetsHandle=5;
    BattleScriptBuffer script;
    std::unique_ptr<BattleMenuWidget> widget;
    std::unique_ptr<BattleMenuList> list;
    std::unique_ptr<BattleMenuButton> autoMode;
    std::array<std::unique_ptr<BattleMenuList>,6> subLists;
    std::array<std::unique_ptr<BattleMenuWidget>,6> subWidgets;
    std::vector<std::string> phases;
    std::vector<std::string> bottomMessageLines;
    bool initialized=false;
};
struct BattleSceneServices {
    std::function<Bytes()> loadScript;
    std::function<std::string(int)> parsedSystemMessage,rawSystemMessage;
};
// The localized system-message section, not the member-name section. Formatting
// remains the presentation caller's responsibility (the live labels are plain).
std::vector<std::string> battleSystemMessages(const Bytes&,int language);
std::vector<std::string> battleScriptMessages(const Bytes&,int language);
void initBattleScriptImage(BattleState&);
void initBattleSceneCommandWork(BattleState&);
void initBattleSceneScalarWork(BattleState&);
void initBattleSceneMemberWork(BattlePersistentState&);
// Continue the existing actor prefix in original source order. Ends after
// BattleSceneInit, before BattleScene's first frame / InitBtl.
void initBattleSceneAfterActorPrefix(BattleSceneWork&,BattleState&,BattlePersistentState&,
    FieldResources&,FieldEffects&,const BattleSceneServices&);
}
