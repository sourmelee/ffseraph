#include "field_shop.h"
#include "battle_equipment.h"
#include "field_menu.h"
#include <algorithm>
#include <iterator>

namespace seraph {
namespace {
constexpr unsigned up=0x20004,down=0x80100,left=0x10010,right=0x40040;
constexpr unsigned confirm=0x100020,cancel=0x400000;
constexpr int pageRows=8;
}

FieldShopDefinition fieldShopDefinition(const Bytes& b) {
    b.require(0,138);
    const auto type=b.u8(1),count=b.u8(9);
    if(b.u8(0)!=0x4f||count>64)throw Unsupported("Invalid original shop definition");
    FieldShopDefinition out{type!=0,b.sbe16(2),{}};
    for(unsigned i=0;i<count;++i)out.ids.push_back(b.sbe16(10+2*i));
    return out;
}

int fieldShopQuantity(int quantity,int limit,std::uint32_t repeat) {
    if(repeat&left)--quantity;
    else if(repeat&right)++quantity;
    else if(repeat&up)quantity+=10;
    else if(repeat&down)quantity-=10;
    return std::max(1,std::min(quantity,limit));
}

int fieldShopSellPrice(ConstBattleImageView item) {return item.u16(0x26)&0x10U?1:item.i32(0x14)/2;}
bool fieldShopSellable(ConstBattleImageView item) {return !(item.u16(0x26)&8U);}

void FieldShop::open() {
    rows=definition.ids;
    active=true;
}

bool FieldShop::rebuildSellList(const FieldItemInventory& bag) {
    const auto& slots=bag.slots.at(bag.activeBag);
    std::vector<int> items;
    std::copy_if(slots.begin(),slots.end(),std::back_inserter(items),[](int id){return id!=0;});
    if(items.empty())return false;
    rows=std::move(items);
    return true;
}

void FieldShop::revealCursor() {
    const int columns=selling()?2:1;
    const int row=cursor/columns;
    top=std::clamp(top,row-pageRows+1,row);
    const int lastRow=rows.empty()?0:(int(rows.size())-1)/columns;
    top=std::clamp(top,0,std::max(0,lastRow-pageRows+1));
}

bool FieldShop::step(std::uint32_t trigger,std::uint32_t repeat,FieldMoney& money,FieldItemInventory& bag,
    BattlePersistentState& game,const std::function<void(int)>& sound) {
    const auto play=[&](int id){if(sound)sound(id);};
    const auto reject=[&](const char* why){notice=why;play(3);return false;};
    const int gil=money.wallets.at(money.side);
    const auto& counts=bag.counts.at(bag.activeBag);
    const auto& slots=bag.slots.at(bag.activeBag);
    if(phase==Phase::boughtItem||phase==Phase::boughtMagic) {
        phase=Phase::buy;
        quantity=0;
        return false;
    }
    if(phase==Phase::sold) {
        const int id=rows.at(cursor);
        addEquipmentInventoryItem(bag,game,id,-quantity);
        money.add(total);
        notice="Sold.";
        phase=Phase::sell;
        if(!counts.at(id)) {
            if(!rebuildSellList(bag)) {
                phase=Phase::buy;
                rows=definition.ids;
                cursor=top=0;
            } else {
                cursor=std::min(cursor,int(rows.size())-1);
                revealCursor();
            }
        }
        return false;
    }

    const bool list=phase==Phase::buy||phase==Phase::sell;
    if(list&&(trigger&fieldShopTabKey)) {
        if(phase==Phase::sell) {phase=Phase::buy;rows=definition.ids;}
        else {
            if(!rebuildSellList(bag))return reject("There is nothing to sell.");
            phase=Phase::sell;
        }
        cursor=top=0;
        notice.clear();
        play(1);
        return false;
    }
    if(list) {
        int next=cursor;
        if(selling()) {
            if(!(trigger&confirm)) {
                if(repeat&left)--next;
                else if(repeat&right)++next;
                else if(repeat&up)next-=2;
                else if(repeat&down)next+=2;
            }
            if(next<0||next>=int(rows.size()))next=cursor;
        } else if(!rows.empty()) {
            next=std::clamp(cursor+(repeat&up?-1:repeat&down?1:0),0,int(rows.size())-1);
        }
        if(next!=cursor) {
            cursor=next;
            revealCursor();
            notice.clear();
            play(1);
            return false;
        }
        if(!(trigger&confirm)) {
            if(trigger&cancel){play(1);return true;}
            return false;
        }
        if(rows.empty())return reject("There are no offers.");
        const int id=rows.at(cursor);
        if(selling()) {
            const auto item=game.items.at(id).view();
            if(!fieldShopSellable(item)||!counts.at(id))return reject("This item cannot be sold.");
            total=fieldShopSellPrice(item);
            phase=Phase::sellItem;
        } else if(definition.magic) {
            const auto& known=game.sharedMagic.at(game.bagSide);
            if(known.at(id>>3)&(1U<<(id&7)))return reject("You already know this spell.");
            const int price=game.magic.at(id).view().i32(0x14);
            if(price>gil)return reject("Not enough gil.");
            total=price;
            phase=Phase::buyMagic;
        } else {
            const auto item=game.items.at(id).view();
            if(counts.at(id)>=99||(!counts.at(id)&&std::find(slots.begin(),slots.end(),0)==slots.end()))
                return reject("You cannot carry more of this item.");
            const int price=item.i32(0x14);
            if(price>gil)return reject("Not enough gil.");
            total=price;
            phase=Phase::buyItem;
        }
        quantity=1;
        notice.clear();
        play(1);
        return false;
    }

    const int id=rows.at(cursor);
    if(phase!=Phase::buyMagic&&(repeat&(left|right|up|down))) {
        const auto item=game.items.at(id).view();
        const int price=selling()?fieldShopSellPrice(item):item.i32(0x14);
        const int limit=selling()?counts.at(id):99-counts.at(id);
        int next=fieldShopQuantity(quantity,limit,repeat);
        if(!selling()&&next>1&&gil<fieldCalculate(price,3,next))
            next=price?std::max(1,gil/price):1;
        if(next!=quantity) {
            quantity=next;
            total=fieldCalculate(price,3,quantity);
            play(1);
        }
        return false;
    }
    if(trigger&confirm) {
        if(phase==Phase::sellItem)phase=Phase::sold;
        else if(phase==Phase::buyMagic) {
            auto& known=game.sharedMagic.at(game.bagSide).at(id>>3);
            money.add(fieldCalculate(0,2,total));
            known|=std::uint8_t(1U<<(id&7));
            phase=Phase::boughtMagic;
            notice="Learned.";
        } else {
            addEquipmentInventoryItem(bag,game,id,quantity);
            money.add(fieldCalculate(0,2,total));
            phase=Phase::boughtItem;
            notice="Purchased.";
        }
        play(4);
    } else if(trigger&cancel) {
        phase=selling()?Phase::sell:Phase::buy;
        notice.clear();
        play(1);
    }
    return false;
}

FieldMenuPresentation FieldShop::presentation(const FieldMoney& money,const FieldItemInventory& bag,
    const BattlePersistentState& game) const {
    FieldMenuPresentation out;
    out.windows={{{0,0,640,62}},{{0,62,640,255}},{{0,317,640,67}}};
    const auto text=[&](std::string label,int x,int y,int width=0,int flags=0,std::uint32_t color=0xffffffffU){
        out.text.push_back({std::move(label),x,y,width,22,flags,color});
    };
    const bool spells=definition.magic&&!selling();
    const int columns=selling()?2:1;
    const int columnWidth=624/columns;
    const auto& names=spells?magicNames:itemNames;
    const auto& counts=bag.counts.at(bag.activeBag);
    text(title,16,7);
    text(std::to_string(money.wallets.at(money.side))+" "+currency,410,7,214,4);
    out.selections.push_back({selling()?120:12,32,98,23});
    text("Buy",25,34);
    text("Sell",133,34);
    text("Tab  Buy / Sell",472,34,152,4);
    const int first=top*columns,end=std::min(int(rows.size()),first+pageRows*columns);
    for(int row=first;row<end;++row) {
        const int id=rows[row],x=8+columnWidth*(row%columns),y=70+30*(row/columns-top);
        const int price=spells?game.magic.at(id).view().i32(0x14):selling()?fieldShopSellPrice(game.items.at(id).view()):game.items.at(id).view().i32(0x14);
        const bool known=spells&&(game.sharedMagic.at(game.bagSide).at(id>>3)&(1U<<(id&7)));
        const bool enabled=selling()?fieldShopSellable(game.items.at(id).view()):!known;
        if(row==cursor)out.selections.push_back({x,y,columnWidth,28});
        const auto color=enabled?0xffffffffU:0x8295b2ffU;
        text(names.at(id).front(),x+11,y+3,columnWidth-107,0,color);
        if(!spells)text("x"+std::to_string(counts.at(id)),x+columnWidth-113,y+3,40,4,color);
        text(known?"Known":std::to_string(price),x+columnWidth-71,y+3,57,4,color);
    }
    if(phase==Phase::buyItem||phase==Phase::buyMagic||phase==Phase::sellItem||phase==Phase::sold) {
        const int id=rows.at(cursor);
        text(std::string(selling()?"Sell ":"Buy ")+names.at(id).front()+"  x"+std::to_string(quantity),16,325,400);
        text(std::to_string(total)+" "+currency,425,325,199,4);
        text(spells?"Enter confirm   Esc cancel":"Left/Right +/-1   Up/Down +/-10   Enter confirm   Esc cancel",16,351,608);
    } else {
        // The highlighted offer's description (system_message.msd, up to two lines) when there is no notice.
        const int id=cursor>=0&&cursor<int(rows.size())?rows[std::size_t(cursor)]:-1;
        const std::string description=notice.empty()&&id>=0&&std::size_t(id)<names.size()&&names[std::size_t(id)].size()>1?names[std::size_t(id)][1]:"";
        if(!description.empty())out.text.push_back({description,16,322,608,56,0,0xffffffffU});
        else{
            text(notice.empty()?(selling()?"Choose an item to sell.":"Choose an offer."):notice,16,325,608);
            text("Arrows select   Enter choose   Tab Buy / Sell   Esc leave",16,351,608);
        }
    }
    return out;
}
}
