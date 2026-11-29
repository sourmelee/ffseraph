#include "field_menu.h"
#include "field_shop.h"
#include "oracle_data.h"
#include <algorithm>
#include <iostream>

using namespace seraph;
namespace {
using oracle::Node;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int number(const Node& row,const char* key){return int(row.at(key).number());}
int at(const Node& row,unsigned i){return int(row.at(i).number());}
std::vector<int> ints(const Node& row) {
    std::vector<int> out;
    for(const auto& value:row.array)out.push_back(int(value.number()));
    return out;
}
Bytes unhex(const std::string& text) {
    Bytes out;
    for(std::size_t i=0;i<text.size();i+=2)out.data.push_back(std::uint8_t(std::stoi(text.substr(i,2),nullptr,16)));
    return out;
}
std::array<std::int32_t,640> sparse(const Node& rows) {
    std::array<std::int32_t,640> out{};
    for(const auto& row:rows.array)out.at(at(row,0))=at(row,1);
    return out;
}
void checkArm(const Node& row) {
    const auto kind=row.at("kind").string();
    if(kind=="scriptshop") {
        const auto definition=fieldShopDefinition(unhex(row.at("packet").string()));
        require(definition.magic==bool(number(row,"magic"))&&definition.title==number(row,"title")&&
            definition.ids==ints(row.at("ids")),"Original ScriptShop packet");
        return;
    }
    if(kind=="sellprice") {
        BattleItemImage item;
        item.view().put32(0x14,number(row,"price"));item.view().put16(0x26,number(row,"flags"));
        require(fieldShopSellPrice(item.view())==number(row,"result"),"Original unit sale price");
        return;
    }
    if(kind=="itemnum") {
        require(fieldShopQuantity(number(row,"quantity"),number(row,"limit"),number(row,"repeat"))==number(row,"result"),
            "Original quantity selection");
        return;
    }
    const unsigned side=number(row,"side");
    FieldMoney money{{at(row.at("money"),0),at(row.at("money"),1)},side};
    FieldItemInventory inventory;
    inventory.activeBag=side;
    inventory.slots[side]=sparse(row.at("bag"));
    inventory.counts[side]=sparse(row.at("counts"));
    BattlePersistentState game;
    game.bagSide=side;
    for(const auto& item:row.at("items").array) {
        auto v=game.items[at(item,0)].view();
        v.put32(0x14,at(item,1));v.put8(0x10,at(item,2));v.put16(0x26,at(item,3));
    }
    for(const auto& spell:row.at("spells").array)game.magic[at(spell,0)].view().put32(0x14,at(spell,1));
    const auto shared=unhex(row.at("shared").string());
    std::copy(shared.data.begin(),shared.data.end(),game.sharedMagic.at(side).begin());
    FieldShop shop;
    shop.definition={bool(number(row,"magic")),0,ints(row.at("offers"))};
    shop.rows=ints(row.at("rows"));
    const auto& before=row.at("before");
    shop.phase=FieldShop::Phase(number(before,"phase"));
    shop.cursor=number(before,"cursor");shop.quantity=number(before,"quantity");shop.total=number(before,"total");
    std::vector<int> sounds;
    const auto close=shop.step(number(row,"trigger"),number(row,"repeat"),money,inventory,game,[&](int id){sounds.push_back(id);});
    const auto& after=row.at("after");
    require(close==bool(number(row,"closed"))&&int(shop.phase)==number(after,"phase")&&
        shop.cursor==number(after,"cursor")&&shop.quantity==number(after,"quantity")&&shop.total==number(after,"total"),
        "Original shop phase, selection and quote");
    require(sounds==ints(row.at("sounds")),"Original shop sound trace");
    require(money.wallets==std::array<std::int32_t,2>{at(row.at("expected_money"),0),at(row.at("expected_money"),1)}&&
        inventory.counts[side]==sparse(row.at("expected_counts"))&&inventory.slots[side]==sparse(row.at("expected_bag")),
        "Original wallet and bag");
    const auto learned=unhex(row.at("expected_shared").string());
    require(std::equal(learned.data.begin(),learned.data.end(),game.sharedMagic.at(side).begin()),"Original shared magic");
}

void playShop() {
    constexpr unsigned ok=0x100000,back=0x400000,up=0x20000,right=0x40000;
    using Phase=FieldShop::Phase;
    FieldMoney money{{17,35},1};
    FieldItemInventory bag;
    bag.activeBag=1;
    BattlePersistentState game;
    game.bagSide=1;
    game.items[1].view().put32(0x14,10);
    game.items[2].view().put16(0x26,8);
    game.items[3].view().put32(0x14,30);
    game.items[3].view().put16(0x26,0x10);
    game.magic[4].view().put32(0x14,15);
    FieldShop shop;
    shop.definition.ids={1,3};
    shop.open();
    auto key=[&](unsigned k){return shop.step(k,k,money,bag,game,{});};
    key(ok);key(up);
    require(shop.phase==Phase::buyItem&&shop.quantity==3&&shop.total==30,"Quantity uses actual affordability");
    key(back);
    require(shop.phase==Phase::buy&&money.wallets[1]==35&&bag.counts[1][1]==0,"Cancelled buy leaves all owners intact");
    key(ok);key(up);key(ok);
    require(shop.phase==Phase::boughtItem&&money.wallets[1]==5&&bag.counts[1][1]==3&&bag.slots[1][0]==1,
        "Item buy pays once, creates a stack and preserves bag order");
    key(0);key(fieldShopTabKey);key(ok);key(up);key(ok);
    require(shop.phase==Phase::sold&&money.wallets[1]==5&&bag.counts[1][1]==3,"Sale waits until the next frame");
    key(0);
    require(shop.phase==Phase::buy&&money.wallets[1]==20&&bag.counts[1][1]==0&&bag.slots[1][0]==0,
        "Depleted sale clears the slot and returns to Buy");
    bag.counts[1][2]=1;bag.slots[1][0]=2;
    bag.counts[1][3]=2;bag.slots[1][1]=3;
    key(fieldShopTabKey);key(ok);
    require(shop.phase==Phase::sell&&money.wallets[1]==20&&bag.counts[1][2]==1,"Unsellable item never charges or removes stock");
    key(right);key(ok);key(up);key(ok);key(0);
    require(shop.phase==Phase::sell&&shop.cursor==0&&shop.rows==std::vector<int>{2}&&money.wallets[1]==22,
        "One-gil sale uses bag order and clamps after removal");
    require(key(back),"Back leaves the sell screen");
    shop=FieldShop{};
    shop.definition={true,0,{4}};
    shop.open();
    key(ok);key(ok);key(0);key(ok);
    require(shop.phase==Phase::buy&&money.wallets==std::array<std::int32_t,2>{17,7}&&
        game.sharedMagic[1][0]==16&&game.sharedMagic[0][0]==0,"Magic purchase teaches its own side and refuses repeats");
}

void compareShopEquipment() {
    using Mark=FieldShopMark;
    BattlePersistentState game;
    BattleMemberTables tables;
    tables.jobs.resize(1);
    tables.jobs[0].base.flags=0xffffffffU;
    tables.initial.passives.resize(2);
    const auto item=[&](int id,int type,int stat,int magic=0,int flags=0){
        auto v=game.items[id].view();
        v.put8(0x10,type);
        v.put32(0x14,10);
        v.put16(0x26,flags);
        v.put16(0x38,stat);
        v.put16(0x3c,magic);
    };
    item(1,20,10,3);
    item(2,20,4,6);
    item(3,20,16,3);
    item(4,20,10,1);
    item(5,2,20);
    item(6,4,35,0,1);
    item(7,16,3);
    item(8,24,0);
    const std::array<int,8> party{0,1,-1,2,3,4,-1,-1};
    const std::array<int,5> worn{2,3,4,1,0};
    std::array<MemberStatusImage,5> before;
    for(int id=0;id<5;++id){
        auto& m=game.members[id];
        initMemberStatus(m);
        setBattleMemberName(m,"Member "+std::to_string(id));
        auto v=m.view();
        v.put32(0x128,0xffffffffU);
        v.put16(0x54,worn[id]);
        v.put32(0x58,id==4?8:0);
        v.put32(0x118,17);
        v.put32(0x11c,13);
        before[id]=m;
    }
    const auto armor=fieldShopCompareEquipment(1,party,game,tables);
    require(armor.equipped==1&&armor.party.size()==5,"All five active members, skipping empty aliases");
    constexpr std::array<Mark,5> marks{Mark::better,Mark::worse,Mark::equal,Mark::equipped,Mark::unable};
    for(int id=0;id<5;++id){
        const auto& m=armor.party[id];
        require(m.member==id&&m.mark==marks[id],"Retail comparison categories and party order");
        require(before[id].words==game.members.at(id).words,
            "Comparison leaves every byte of each persistent member unchanged");
    }
    require(armor.party[0].defense==6&&armor.party[0].magicDefense==-3&&
        armor.party[1].defense==-6&&armor.party[2].magicDefense==2,"Primary Defense rating and secondary tradeoffs");

    auto fighter=game.members[0].view();
    fighter.put16(0x4e,5);
    fighter.put16(0x50,7);
    const auto weapon=fieldShopCompareEquipment(6,party,game,tables).party[0];
    require(weapon.mark==Mark::better&&weapon.attack==15&&weapon.defense==-3&&weapon.removedOtherHand==7,
        "Two-handed shop preview clears the shield and compares displayed Attack");
    require(fighter.u16(0x50)==7,"Preview does not remove the shield");
    fighter.put16(0x50,0);
    const auto shield=fieldShopCompareEquipment(7,party,game,tables).party[0];
    require(shield.mark==Mark::better&&shield.replacedItem==0&&shield.defense==3&&shield.attack==0,
        "Tied shield ratings show the empty hand and preserve the currently equipped weapon");
    fighter.put8(0x12c,4);
    tables.initial.passives[1].body[16]=4;
    require(fieldShopCompareEquipment(5,party,game,tables).party[0].mark==Mark::better,
        "Original better mark takes priority over the already equipped copy");
    require(fieldShopCompareEquipment(8,party,game,tables).party.empty(),"Consumables have no equipment comparison");

    FieldMoney money{{80,0},0};
    FieldItemInventory bag;
    bag.counts[0][1]=2;
    FieldShop shop;
    shop.definition.ids={1,2,3,4,5,6,7,8,1};
    shop.itemNames.resize(9,{"Item","Description"});
    shop.open();
    require(shop.hasEquipmentOffers(game)&&shop.comparisonItem(game)==1,"Buy highlight owns the comparison");
    shop.step(0x100000,0x100000,money,bag,game,{});
    shop.step(0x40000,0x40000,money,bag,game,{});
    for(int available:{640,840}) {
        const auto layout=fieldShopLayout(available,shop.hasEquipmentOffers(game));
        const auto panel=shop.presentation(money,bag,game,layout,&armor);
        const auto hasLabel=[&](const std::string& s){
            return std::any_of(panel.text.begin(),panel.text.end(),[&](const auto& t){return t.text==s;});
        };
        const auto stock=layout.stockRow(7,1);
        const auto last=layout.portrait(4);
        require(layout.sideComparison==(available==840)&&panel.windows.size()==4,"Shop reflows into a rail or sidebar");
        require(shop.rowAt(layout,stock[0]+10,stock[1]+1)==7&&shop.rowAt(layout,last[0],last[1])==-1,
            "Every visible stock row is hittable and the party panel never selects stock");
        require(hasLabel("Owned 2   Equipped 1")&&hasLabel("Can't equip")&&hasLabel("Buy Item  x2"),
            "Comparison and quote survive reflow during quantity selection");
    }
    shop.phase=FieldShop::Phase::buy;
    shop.cursor=7;
    require(shop.hasEquipmentOffers(game)&&shop.comparisonItem(game)==0,"Mixed stock retains geometry on a consumable");
    shop.phase=FieldShop::Phase::sell;
    require(!shop.hasEquipmentOffers(game)&&shop.comparisonItem(game)==0,"Sell uses the original list");
}
}

int main(int argc,char** argv) {try{
    require(argc==2,"Expected projected original shop fixture");
    const auto fixture=oracle::load(argv[1]);
    require(fixture.at("authority_sha256").string()=="dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7",
        "Pinned original shop vectors");
    const auto& cases=fixture.at("cases").array;
    for(const auto& row:cases)try{checkArm(row);}catch(const std::exception& e){
        throw std::runtime_error(row.at("kind").string()+" "+std::to_string(number(row,"index"))+": "+e.what());
    }
    playShop();
    compareShopEquipment();
    std::cout<<cases.size()<<" original ARM shop projections plus transactions and comparison passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
