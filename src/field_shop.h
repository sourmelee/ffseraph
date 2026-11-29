#pragma once
#include "seraph.h"

namespace seraph {
struct BattlePersistentState;
struct BattleMemberTables;
class ConstBattleImageView;
struct FieldItemInventory;
struct FieldMoney;
struct FieldMenuPresentation;

inline constexpr char fieldShopLegacyPrefix[]="Unimplemented field opcode 79 at event ";
inline constexpr std::uint32_t fieldShopTabKey=0x200000U;

struct FieldShopDefinition {
    bool magic=false;
    int title=0;
    std::vector<int> ids;
};
FieldShopDefinition fieldShopDefinition(const Bytes&);
int fieldShopQuantity(int quantity,int limit,std::uint32_t repeat);
int fieldShopSellPrice(ConstBattleImageView);
bool fieldShopSellable(ConstBattleImageView);

enum class FieldShopMark {unable=0,equal=1,better=2,worse=3,equipped=4};
struct FieldShopMemberComparison {
    int member=-1;
    FieldShopMark mark=FieldShopMark::unable;
    int replacedItem=0,removedOtherHand=0;
    std::int64_t attack=0,defense=0,magicDefense=0;
};
struct FieldShopComparison {
    int equipped=0;
    std::vector<FieldShopMemberComparison> party;
};
FieldShopComparison fieldShopCompareEquipment(int item,const std::array<int,8>& party,
    const BattlePersistentState&,const BattleMemberTables&);

struct FieldShopLayout {
    int x=0,width=640,listWidth=640,listBottom=317,rowPitch=30;
    bool sideComparison=false;
    bool hasComparison() const {return sideComparison||rowPitch==20;}
    std::array<int,4> tab(bool sell) const;
    std::array<int,4> stockRow(int visibleIndex,int columns) const;
    std::array<int,2> portrait(int index) const;
};
FieldShopLayout fieldShopLayout(int availableWidth,bool comparison);

struct FieldShop {
    // ShopFunc states. A sale commits on the frame after confirmation.
    enum class Phase {buy=0,buyItem=2,buyMagic=3,boughtItem=4,boughtMagic=5,sell=6,sellItem=7,sold=8};
    FieldShopDefinition definition;
    std::string title,currency,notice;
    std::vector<std::vector<std::string>> itemNames,magicNames;
    std::vector<int> rows;
    Phase phase=Phase::buy;
    int cursor=0,top=0,quantity=0,total=0;
    bool active=false;

    void open();
    bool step(std::uint32_t trigger,std::uint32_t repeat,FieldMoney&,FieldItemInventory&,BattlePersistentState&,
        const std::function<void(int)>& sound);
    int comparisonItem(const BattlePersistentState&) const;
    bool hasEquipmentOffers(const BattlePersistentState&) const;
    int rowAt(const FieldShopLayout&,double x,double y) const;
    FieldMenuPresentation presentation(const FieldMoney&,const FieldItemInventory&,const BattlePersistentState&,
        const FieldShopLayout&,const FieldShopComparison* comparison=nullptr) const;
    bool selling() const {return phase==Phase::sell||phase==Phase::sellItem||phase==Phase::sold;}
private:
    bool rebuildSellList(const FieldItemInventory&);
    void revealCursor();
};
}
