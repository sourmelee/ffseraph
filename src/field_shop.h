#pragma once
#include "seraph.h"

namespace seraph {
struct BattlePersistentState;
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
    FieldMenuPresentation presentation(const FieldMoney&,const FieldItemInventory&,const BattlePersistentState&) const;
    bool selling() const {return phase==Phase::sell||phase==Phase::sellItem||phase==Phase::sold;}
private:
    bool rebuildSellList(const FieldItemInventory&);
    void revealCursor();
};
}
