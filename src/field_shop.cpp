#include "field_shop.h"
#include "battle_equipment.h"
#include "battle_hud.h"
#include "field_menu.h"
#include <algorithm>
#include <iterator>

namespace seraph {
namespace {
constexpr unsigned up=0x20004,down=0x80100,left=0x10010,right=0x40040;
constexpr unsigned confirm=0x100020,cancel=0x400000;
constexpr int pageRows=8;
constexpr int stockTop=62,footerTop=317;
constexpr int comparisonRowHeight=44;
bool contains(const std::array<int,4>& r,double x,double y) {
    return x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];
}
bool equipmentType(unsigned type) {return (type>=1&&type<=14)||(type>=16&&type<=23);}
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

FieldShopComparison fieldShopCompareEquipment(int id,const std::array<int,8>& ids,
    const BattlePersistentState& game,const BattleMemberTables& tables) {
    FieldShopComparison out;
    const auto item=game.items.at(id).view();
    const unsigned type=item.u8(0x10);
    const bool weapon=type>=1&&type<=14;
    if(!equipmentType(type))return out;

    // Native Android and Mobile rank Better, Worse, Equal, Equipped, No mark.
    constexpr int priority[]{4,2,0,1,3};
    const auto ratedDelta=[weapon](const FieldShopMemberComparison& entry){return weapon?entry.attack:entry.defense;};
    const auto displaced=[](const FieldShopMemberComparison& entry){
        return int(entry.replacedItem!=0)+int(entry.removedOtherHand!=0);
    };
    for(int memberId:ids) {
        if(memberId==-1)continue;
        if(out.party.size()==5)break;
        const auto& member=game.members.at(memberId);
        const auto current=member.view();
        const auto jobClass=tables.jobs.at(current.u8(0x34)).equipClass;
        auto base=member;
        refreshBattleMemberEquipment(game,base,tables);
        const auto before=fieldEquipmentStats(base.view());
        FieldShopMemberComparison best;
        best.member=memberId;
        for(int part=0;part<5;++part) {
            if(!equipmentAllowed(game,current,jobClass,id,part,false))continue;
            FieldShopMemberComparison candidate;
            candidate.member=memberId;
            candidate.replacedItem=current.i16(0x4e + 2*part);
            if(candidate.replacedItem==id) {
                ++out.equipped;
                candidate.mark=FieldShopMark::equipped;
            } else {
                auto proposed=base;
                auto slots=proposed.view();
                slots.put16(0x4e + 2*part,id);
                if(weapon&&part<2&&(item.u16(0x26)&1U)) {
                    const unsigned other=0x4e + 2*(part^1);
                    candidate.removedOtherHand=slots.i16(other);
                    slots.put16(other,0);
                }
                refreshBattleMemberEquipment(game,proposed,tables);
                const auto after=fieldEquipmentStats(proposed.view());
                candidate.attack=std::int64_t(after[7])-before[7];
                candidate.defense=std::int64_t(after[9])-before[9];
                candidate.magicDefense=std::int64_t(after[11])-before[11];
                const auto rating=weapon?candidate.attack:candidate.defense;
                candidate.mark=rating>0?FieldShopMark::better:rating<0?FieldShopMark::worse:FieldShopMark::equal;
            }
            const int rank=priority[int(candidate.mark)],bestRank=priority[int(best.mark)];
            // Keep the native mark. For the detail, prefer the strongest option
            // at that rating and keep existing gear when the primary gain ties.
            if(rank<bestRank||(rank==bestRank&&(ratedDelta(candidate)>ratedDelta(best)||
                (ratedDelta(candidate)==ratedDelta(best)&&displaced(candidate)<displaced(best)))))best=candidate;
        }
        out.party.push_back(best);
    }
    return out;
}

FieldShopLayout fieldShopLayout(int availableWidth,bool comparison) {
    FieldShopLayout out;
    if(comparison&&availableWidth>=760) {
        out.width=std::min(availableWidth,864);
        out.x=(640-out.width)/2;
        out.listWidth=out.width-296;
        out.sideComparison=true;
    } else if(comparison) {
        out.listBottom=230;
        out.rowPitch=20;
    }
    return out;
}
std::array<int,4> FieldShopLayout::tab(bool sell) const {return {x+(sell?120:12),32,98,23};}
std::array<int,4> FieldShopLayout::stockRow(int index,int columns) const {
    const int w=(listWidth-16)/columns;
    return {x+8+w*(index%columns),stockTop+(rowPitch==20?5:8)+rowPitch*(index/columns),w,rowPitch-2};
}
std::array<int,2> FieldShopLayout::portrait(int index) const {
    return sideComparison?std::array<int,2>{x+listWidth+31,116+comparisonRowHeight*index}:
        std::array<int,2>{x+33+124*index,278};
}

int FieldShop::comparisonItem(const BattlePersistentState& game) const {
    if(selling()||definition.magic||cursor<0||cursor>=int(rows.size()))return 0;
    const int id=rows[cursor];
    return equipmentType(game.items.at(id).view().u8(0x10))?id:0;
}
bool FieldShop::hasEquipmentOffers(const BattlePersistentState& game) const {
    return !selling()&&!definition.magic&&std::any_of(rows.begin(),rows.end(),[&](int id){
        return equipmentType(game.items.at(id).view().u8(0x10));
    });
}
int FieldShop::rowAt(const FieldShopLayout& layout,double x,double y) const {
    const int columns=selling()?2:1;
    const int first=top*columns,end=std::min(int(rows.size()),first+pageRows*columns);
    for(int row=first;row<end;++row)
        if(contains(layout.stockRow(row-first,columns),x,y))return row;
    return -1;
}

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
    const BattlePersistentState& game,const FieldShopLayout& layout,const FieldShopComparison* comparison) const {
    FieldMenuPresentation out;
    const int x0=layout.x,width=layout.width;
    out.windows={{{x0,0,width,stockTop}},{{x0,stockTop,layout.listWidth,layout.listBottom-stockTop}},{{x0,footerTop,width,67}}};
    const auto text=[&](std::string label,int x,int y,int width=0,int flags=0,std::uint32_t color=0xffffffffU){
        if(!label.empty())out.text.push_back({std::move(label),x,y,width,22,flags,color});
    };
    const bool spells=definition.magic&&!selling();
    const int columns=selling()?2:1;
    const auto& names=spells?magicNames:itemNames;
    const auto& counts=bag.counts.at(bag.activeBag);
    text(title,x0+16,7,width-246);
    text(std::to_string(money.wallets.at(money.side))+" "+currency,x0+width-230,7,214,4);
    out.selections.push_back(layout.tab(selling()));
    text("Buy",x0+25,34);
    text("Sell",x0+133,34);
    text("{context}  Buy / Sell",x0+width-168,34,152,4);
    const int first=top*columns,end=std::min(int(rows.size()),first+pageRows*columns);
    for(int row=first;row<end;++row) {
        const auto rect=layout.stockRow(row-first,columns);
        const int id=rows[row],x=rect[0],y=rect[1],columnWidth=rect[2];
        const int price=spells?game.magic.at(id).view().i32(0x14):selling()?fieldShopSellPrice(game.items.at(id).view()):game.items.at(id).view().i32(0x14);
        const bool known=spells&&(game.sharedMagic.at(game.bagSide).at(id>>3)&(1U<<(id&7)));
        const bool enabled=selling()?fieldShopSellable(game.items.at(id).view()):!known;
        if(row==cursor)out.selections.push_back(rect);
        const auto color=enabled?0xffffffffU:0x8295b2ffU;
        const int icon=spells?battleSpellListIcon(game.magic.at(id).view().u8(0x10),enabled):
            battleItemListIcon(game.items.at(id).view().u8(0x10),enabled);
        if(icon>=0)out.icons.push_back({icon,x+11,y+6});
        const int inset=icon>=0?30:11;
        text(names.at(id).front(),x+inset,y+3,columnWidth-96-inset,0,color);
        if(!spells)text("x"+std::to_string(counts.at(id)),x+columnWidth-113,y+3,40,4,color);
        text(known?"Known":std::to_string(price),x+columnWidth-71,y+3,57,4,color);
    }
    if(layout.hasComparison()) {
        const int panelX=layout.sideComparison?x0+layout.listWidth:x0;
        const int panelY=layout.sideComparison?stockTop:layout.listBottom;
        const int panelWidth=layout.sideComparison?width-layout.listWidth:width;
        out.windows.push_back({panelX,panelY,panelWidth,footerTop-panelY});
        text("Compare equipment",panelX+12,panelY+6,150);
        if(!comparison)text("Select equipment to compare.",panelX+12,panelY+26,panelWidth-24,0,0xb4c2d6ffU);
    }
    if(comparison) {
        const int id=rows.at(cursor);
        const int panelX=layout.sideComparison?x0+layout.listWidth:x0;
        const int panelY=layout.sideComparison?stockTop:layout.listBottom;
        const int panelWidth=layout.sideComparison?width-layout.listWidth:width;
        text("Owned "+std::to_string(counts.at(id))+"   Equipped "+std::to_string(comparison->equipped),
            panelX+panelWidth-141,panelY+6,129,4);
        const char* marks[]{"Can't equip","Equal","Better","Worse","Equipped"};
        constexpr std::uint32_t colors[]{0xb4c2d6ffU,0xe4e8f0ffU,0x9be9b1ffU,0xffadacffU,0xffdc8effU};
        const auto delta=[](const char* stat,std::int64_t value){
            return value?std::string(stat)+(value>0?" +":" ")+std::to_string(value):std::string{};
        };
        const auto equippedName=[&](int item){
            if(item>0&&std::size_t(item)<names.size()&&!names[item].empty())return names[item].front();
            return std::string("current gear");
        };
        const bool weapon=game.items.at(id).view().u8(0x10)<=14;
        for(int i=0;i<int(comparison->party.size());++i) {
            const auto& entry=comparison->party[i];
            const auto m=game.members.at(entry.member).view();
            std::string name;
            for(unsigned c=0;c<0x30&&m.u8(c);++c)name+=char(m.u8(c));
            const int mark=int(entry.mark);
            const auto p=layout.portrait(i);
            std::string changes;
            for(const auto& part:{delta("ATK",entry.attack),delta("DEF",entry.defense),delta("MDEF",entry.magicDefense)})
                if(!part.empty()){if(!changes.empty())changes+="   ";changes+=part;}
            if(layout.sideComparison) {
                const int x=p[0]+25;
                text(name,x,p[1]-22,113);
                text(marks[mark],panelX+180,p[1]-22,104,4,colors[mark]);
                text(changes,x,p[1]-8,panelWidth-68);
                if(entry.removedOtherHand)
                    text("Other hand loses "+equippedName(entry.removedOtherHand),x,p[1]+6,panelWidth-68,0,0xffdc8effU);
                else if(entry.replacedItem&&entry.mark!=FieldShopMark::equipped)
                    text("Replaces "+equippedName(entry.replacedItem),x,p[1]+6,panelWidth-68,0,0xb4c2d6ffU);
            } else {
                const int x=p[0]+21;
                text(name,x,p[1]-25,76);
                text(marks[mark],x,p[1]-11,76,0,colors[mark]);
                text(weapon?delta("ATK",entry.attack):delta("DEF",entry.defense),x,p[1]+3,76);
                if(entry.removedOtherHand)text("Clears hand",x,p[1]+17,76,0,0xffdc8effU);
                else {
                    const auto secondary=weapon?delta("DEF",entry.defense):delta("ATK",entry.attack);
                    text(secondary.empty()?delta("MDEF",entry.magicDefense):secondary,x,p[1]+17,76);
                }
            }
        }
    }
    if(phase==Phase::buyItem||phase==Phase::buyMagic||phase==Phase::sellItem) {
        const int id=rows.at(cursor);
        text(std::string(selling()?"Sell ":"Buy ")+names.at(id).front()+"  x"+std::to_string(quantity),x0+16,325,width-240);
        text(std::to_string(total)+" "+currency,x0+width-215,325,199,4);
        text(spells?"{confirm}: buy    {cancel}: back":"{horizontal}: +/-1    {vertical}: +/-10    {confirm}: accept    {cancel}: back",x0+16,351,width-32);
    } else {
        // The highlighted offer's description (system_message.msd, up to two lines) when there is no notice.
        const int id=cursor>=0&&cursor<int(rows.size())?rows[std::size_t(cursor)]:-1;
        const std::string description=notice.empty()&&id>=0&&std::size_t(id)<names.size()&&names[std::size_t(id)].size()>1?names[std::size_t(id)][1]:"";
        if(!description.empty())out.text.push_back({description,x0+16,322,width-32,30,0,0xffffffffU});
        else text(notice.empty()?(selling()?"Choose an item to sell.":"Choose an offer."):notice,x0+16,325,width-32);
        const bool choosing=phase==Phase::buy||phase==Phase::sell;
        if(choosing)text("{confirm}: choose    {context}: buy / sell    {cancel}: leave",x0+16,358,width-32);
    }
    return out;
}
}
