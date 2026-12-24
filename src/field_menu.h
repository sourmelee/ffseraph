#pragma once
#include "battle_members.h"
#include "battle_models.h"
#include "battle_controls.h"
#include "field_items.h"
#include "field_magic.h"
#include "field_equipment.h"
#include "field_config.h"
#include "field_formation.h"
#include "field_ability.h"
#include "field_job.h"
#include <map>

namespace seraph {
struct FieldMenuLayout {int type=0,value=0,x=0,y=0,width=0,height=0,flags=0;};
FieldMenuLayout fieldMenuLayout(const Bytes&,unsigned);
inline constexpr std::uint32_t fieldMenuGridInput=0x01000000U;
inline constexpr std::uint32_t fieldMenuConsoleInput=0x04000000U;
inline constexpr std::uint32_t fieldItemsSortInput=0x10000000U;
inline constexpr std::uint32_t fieldReserveInput=0x20000000U;
inline constexpr std::array<int,4> fieldItemsSortRect{195,3,242,25};
// A tap on the Config page's other tab; the frontend's own, never a menu key.
inline constexpr std::uint32_t fieldMenuTabKey=0x80000000U;
// A tap on a page's member: the next one, as the frontend's member key does.
inline constexpr std::uint32_t fieldMenuMemberKey=0x40000000U;
inline constexpr std::uint32_t fieldMenuBoostTabKey=0x20000000U; // Config's Boosts tab
int fieldMenuGridCursor(int current,int count,int columns,std::uint32_t repeat,int* preferredColumn=nullptr);
int fieldMenuNextMember(const std::array<int,8>&,int start,int direction);
std::vector<std::array<int,3>> fieldMenuEquipmentIcons(std::uint32_t,int x,int y);
std::string fieldMenuMemberText(ConstBattleImageView,const BattleMemberTables&,int,
    const std::vector<std::vector<std::string>>&,const std::function<std::string(int)>&);
// Design-space cards shared by the painter and the desktop pointer adapter.
inline std::array<int,4> fieldTargetCard(bool magic,int slot) {
    return {4+(slot%2)*320,magic?96+(slot/2)*54:68+(slot/2)*59,312,magic?50:56};
}
struct FieldMenuText {std::string text;int x=0,y=0,width=0,height=20,flags=0;std::uint32_t color=0xffffffff;float fontSize=14;};
struct FieldMenuPresentation {
    std::vector<std::array<int,4>> windows,selections;
    std::vector<std::array<int,3>> icons;
    struct ScrollArrow {std::array<int,4> rect; bool down;};
    std::vector<ScrollArrow> scrollArrows;
    std::vector<FieldMenuText> text;
    // Command entries a tap can press directly: the rectangle and the key
    // the page's model takes for it (Sort 0x200000, Optimize 0x400, Remove 0x800).
    struct Command {std::array<int,4> rect; std::uint32_t key;};
    std::vector<Command> commands;
    ImagePixels sprites;
    // Only the looks' own pages (party_pages.h) fill these: list windows and
    // member cards for a tap, a picked row, windows drawn over the page with
    // their text (from `overlayText` on), whether the main commands are in
    // one column, and whether the page has tabs.
    std::vector<std::array<int,4>> lists,marked;
    struct Member {int slot; std::array<int,4> rect;};
    std::vector<Member> members;
    std::vector<std::array<int,4>> pictures; // the room each member's picture was given
    std::vector<int> overlays;
    int overlayText=-1;
    struct Fill {std::array<int,4> rect;std::uint32_t color;};
    std::vector<Fill> fills;                 // drawn over the overlays, under their text
    std::array<int,4> slider{},sliderValue{};
    std::vector<std::array<int,4>> answers;  // each answer of an open question
    struct Face {int file,member;std::array<int,2> at;}; // a party picture (56x48) of a save, -1 for the pinned one
    std::vector<Face> faces;
    std::array<int,4> view{};                // a picture or box the frontend fills: the World Map, the name being typed
    int pageRows=0;                          // how many rows of the list are in view
    int helpPages=1;                         // more than one: a description turns its pages
    // The lists a finger can move: where each one's rows are and how far it
    // is scrolled, in UI pixels; `smooth`: it may stop between rows.
    struct ListView {int id;std::array<int,4> rect;int rowHeight,rows,visible,columns,cursor;double offset;bool smooth;};
    std::vector<ListView> listViews;
    // What is drawn of a list that stands between two rows: its text and
    // icons, by index.
    struct Clip {std::array<int,4> rect;std::size_t text,textEnd,icon,iconEnd;};
    std::vector<Clip> clips;
    bool column=false,tabs=false;
    // The design space of every coordinate above: 640x384, or the size a
    // look's own page was laid out for.
    std::array<int,2> space{640,384};
};
// Native scalar MenuClass fields retain their original offsets. Android widgets,
// texture allocation and font drawing are independent desktop presentation seams.
struct FieldMenu {
    BattleImage<0xc70> state;
    std::string notice;
    std::uint32_t previousKeys=0;
    bool itemsEnabled=false; // Desktop capability; never aliases a native MenuClass field.
    bool magicEnabled=false;
    bool teleportDestinationReady=false;
    bool equipmentEnabled=false;
    bool equipmentAutoEnabled=false;
    bool systemEnabled=false,saveAllowed=false;
    bool saveBoost=false; // Save is available only by the player's boost: Tent and Cottage still need a save point.
    bool formationEnabled=false;
    bool abilityEnabled=false;
    bool jobEnabled=false,jobFollow=false;
    bool restItemsEnabled=false; // Save-point items (use bit 3): Tent and Cottage.
    FieldFormationWidget formationWidget;
    FieldAbilityList ability;
    int configRow=0,configSoundtrackDisplay=0,confirmSelection=1;
    int preferredColumn=-1;
    bool itemSortFocus=false;
    // The cursor is on the command row above the Equipment or Ability list
    // (Optimize, Remove all, Sort): its entry, or -1 while it is in the list.
    // FFSeraph's own, like itemSortFocus; the original has touch buttons.
    int commandFocus=-1;
    bool reserveNavigation=false;
    FieldMagicList magic;
    FieldEquipmentList equipment;
    std::array<BattlePlayerModel,8> models;
    std::array<FieldImage,8> images;
    BattlePlayerModel jobPreviewModel;
    FieldImage jobPreviewImage;
    mutable std::map<std::pair<int,int>,FieldImage> jobGridImages;
    BattleAnimation systemAnimation;
    std::array<FieldImage,4> systemImages;
    Bytes layout;
    std::vector<std::vector<std::string>> jobs,items,abilities,commands,spells;
    bool active()const{return state.view().u8(0)!=0;}
    bool ended()const{return state.view().u8(2)!=0;}
    void open(const std::filesystem::path&,const std::array<int,8>&,const BattlePersistentState&,const BattleMemberTables&);
    void close();
    void reloadModels(const std::filesystem::path&,const std::array<int,8>&,const BattlePersistentState&,const BattleMemberTables&);
    void loadJobModel(const std::filesystem::path&,int position,const MemberStatusImage&,const BattleMemberTables&,int previewJob);
    // Abstract native trigger/repeat masks. The PC key mapping is outside this model.
    void step(std::uint32_t trigger,std::uint32_t repeat,const std::array<int,8>&,
        const std::function<void(int)>& refresh,const std::function<void(int)>& sound,
        const std::function<ConstBattleImageView(int)>& member={},FieldItemServices* items=nullptr,const BattleMemberTables* magicTables=nullptr,
        FieldSystemMenuServices* system=nullptr,FieldFormationServices* formation=nullptr,bool desktopGrid=false,bool consoleGrid=false,bool itemsSort=false,bool reserves=false);
    FieldMenuPresentation presentation(const std::array<int,8>&,const BattlePersistentState&,
        const BattleMemberTables&,int money,const std::function<std::string(int)>&,const FieldItemInventory* bag=nullptr,
        std::array<int,2> spriteCanvas={640,384})const;
};
}
