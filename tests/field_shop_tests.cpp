#include "field_menu.h"
#include "field_shop.h"
#include "oracle_data.h"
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
    std::cout<<cases.size()<<" original ARM shop projections plus keyboard transaction flows passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
