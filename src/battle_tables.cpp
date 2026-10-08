#include "battle_tables.h"
namespace seraph {
namespace {
void width(const Bytes& b,std::size_t n) {
    if(b.data.size()!=n) throw std::runtime_error("Battle record body has the wrong width");
}
int signedByte(std::uint8_t n) {return n<128?int(n):int(n)-256;}
template<class Image,class Decode> std::pair<unsigned,std::map<int,Image>> table(
    const Bytes& boot,unsigned header,unsigned bodySize,unsigned strings,bool holes,Decode decode) {
    const auto begin=std::size_t(boot.le32(header)),end=std::size_t(boot.le32(header+4));
    if(begin<header+8 || end<begin) throw std::runtime_error("Invalid battle table section");
    boot.require(begin,end-begin);
    auto require=[&](std::size_t p,std::size_t n) {if(p>end || n>end-p) throw std::runtime_error("Truncated battle table record");};
    require(begin,2);const auto count=boot.sbe16(begin);
    if(count<0) throw Unsupported("Negative battle table count is outside the validated container contract");
    if(header==0x14 && count>640) throw Unsupported("Item table exceeds original 640 slots");
    std::map<int,Image> rows;auto p=begin+2;
    for(int id=0;id<count;++id) {
        require(p,1);
        if(holes && boot.u8(p)==0xff) {++p;continue;}
        for(unsigned i=0;i<strings;++i) {require(p,1);const auto length=boot.u8(p++);require(p,length);p+=length;}
        require(p,bodySize);Bytes body;body.data.assign(boot.data.begin()+p,boot.data.begin()+p+bodySize);
        rows.emplace(id,decode(body));p+=bodySize;
    }
    return {unsigned(count),std::move(rows)};
}
}
BattleItemImage decodeBattleItem(const Bytes& b) {
    width(b,54);BattleItemImage item;auto v=item.view();
    v.put8(0x10,b.u8(0));v.put32(0x14,b.be32(1));v.put8(0x18,b.u8(5));v.put8(0x19,b.u8(6));
    v.put16(0x1a,b.be16(7));v.put16(0x1c,b.be16(9));v.put8(0x1e,b.u8(11));v.put8(0x1f,b.u8(12));
    for(unsigned k=0;k<4;++k) v.put16(0x20+2*k,b.be16(13+2*k));
    v.put8(0x28,b.u8(21));v.put8(0x29,b.u8(21)); // Weapon element and armour weakness alias in source.
    for(unsigned k=0;k<3;++k) v.put8(0x2a+k,b.u8(22+k));
    v.put16(0x2e,b.be16(25));v.put8(0x30,b.u8(27));v.put8(0x31,b.u8(28));
    v.put32(0x34,b.be16(29)|(std::uint32_t(b.u8(31))<<16));
    for(unsigned k=0;k<4;++k) v.put16(0x38+2*k,b.u8(32+k));
    for(unsigned k=0;k<5;++k) v.put16(0x40+2*k,std::uint64_t(signedByte(b.u8(36+k))));
    v.put16(0x4a,b.u8(41));for(unsigned k=0;k<6;++k) v.put16(0x4c+2*k,b.u8(42+k));
    v.put16(0x58,b.be16(48));v.put16(0x5a,std::uint64_t(signedByte(b.u8(50))));
    v.put32(0x5c,b.be16(51)|(std::uint32_t(b.u8(53))<<16));return item;
}
BattleMagicImage decodeBattleMagic(const Bytes& b) {
    width(b,54);BattleMagicImage magic;auto v=magic.view();
    v.put8(0x10,b.u8(0));v.put8(0x11,b.u8(1));v.put32(0x14,b.be32(2));
    for(unsigned k=0;k<3;++k) v.put8(0x18+k,b.u8(6+k));
    v.put16(0x1c,b.be16(9));v.put16(0x1e,b.be16(11));v.put8(0x20,b.u8(13));v.put8(0x44,b.u8(14));
    for(unsigned k=0;k<7;++k) v.put8(0x22+2*k,b.u8(15+k));
    v.put32(0x38,b.be32(22));v.put8(0x32,b.u8(26));v.put8(0x34,b.u8(27));v.put16(0x36,b.be16(28));
    for(unsigned k=0;k<3;++k) v.put8(0x3c+k,b.u8(30+k));
    v.put16(0x40,b.be16(33));v.put16(0x42,b.be16(35));v.put16(0x46,b.be16(37));
    v.put8(0x4e,b.u8(39));v.put16(0x48,b.be16(40));v.put8(0x4f,b.u8(42));
    v.put16(0x4a,b.be16(43));v.put8(0x50,b.u8(45));v.put8(0x4c,b.u8(46));v.put8(0x51,b.u8(47));
    for(unsigned k=0;k<4;++k) v.put8(0x52+k,b.u8(48+k));v.put16(0x56,b.be16(52));return magic;
}
BattleMonsterImage decodeBattleMonster(const Bytes& b) {
    width(b,64);BattleMonsterImage monster;auto v=monster.view();
    v.put8(8,b.u8(0));v.put8(9,b.u8(1));for(unsigned k=0;k<3;++k) v.put32(0x0c+4*k,b.be32(2+4*k));
    v.put8(0x18,b.u8(14));for(unsigned k=0;k<18;++k) v.put8(0x19+k,b.u8(15+k));
    v.put16(0x2c,b.be16(33));v.put8(0x2e,b.u8(35));v.put16(0x30,b.be16(36));
    v.put32(0x34,b.be32(38));v.put32(0x38,b.be32(42));v.put8(0x3c,b.u8(46));v.put8(0x3d,b.u8(47));
    v.put16(0x40,b.be16(48));v.put8(0x3e,b.u8(50));v.put16(0x42,b.be16(51));v.put8(0x3f,b.u8(53));
    v.put16(0x44,b.be16(54));v.put16(0x46,b.be16(56));v.put8(0x48,b.u8(58));v.put8(0x49,b.u8(59));
    v.put16(0x4a,b.be16(60));v.put16(0x4c,b.be16(62));return monster;
}
BattleCommandImage decodeBattleCommand(const Bytes& b) {
    width(b,25);BattleCommandImage command;auto v=command.view();
    v.put16(0x10,b.be16(0));v.put8(0x12,b.u8(2));v.put16(0x14,b.be16(3));v.put8(0x16,b.u8(5));
    v.put16(0x18,b.be16(6));v.put16(0x1a,b.be16(8));v.put8(0x1c,b.u8(10));v.put16(0x1e,b.be16(11));
    v.put32(0x20,b.be32(13));v.put16(0x24,b.be16(17));v.put8(0x26,b.u8(19));v.put16(0x28,b.be16(20));
    v.put8(0x2a,b.u8(22));v.put8(0x2b,b.u8(23));v.put8(0x2c,b.u8(24));return command;
}
void loadBattleTables(BattlePersistentState& state,const Bytes& boot) {
    auto items=table<BattleItemImage>(boot,0x14,54,2,false,decodeBattleItem);
    auto magic=table<BattleMagicImage>(boot,8,54,2,false,decodeBattleMagic);
    auto monsters=table<BattleMonsterImage>(boot,0x24,64,1,true,decodeBattleMonster);
    auto commands=table<BattleCommandImage>(boot,0x10,25,2,false,decodeBattleCommand);
    state.items=std::move(items.second);state.itemCount=items.first;
    state.magic=std::move(magic.second);state.magicCount=magic.first;
    state.monsters=std::move(monsters.second);state.monsterCount=monsters.first;
    state.commands=std::move(commands.second);
}
}
