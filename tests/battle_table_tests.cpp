#include "battle_table_replay.h"
#include "battle_state_replay.h"
#include <iostream>
using namespace seraph;
using battle_test::require;
namespace {
void appendSection(Bytes& boot,unsigned header,const Bytes& section) {
    const auto begin=std::uint32_t(boot.data.size());boot.data.insert(boot.data.end(),section.data.begin(),section.data.end());const auto end=std::uint32_t(boot.data.size());
    for(unsigned k=0;k<4;++k) {boot.data[header+k]=std::uint8_t(begin>>(8*k));boot.data[header+4+k]=std::uint8_t(end>>(8*k));}
}
Bytes fixture(bool hole) {
    Bytes boot;boot.data.resize(0x40,0);
    Bytes commands;commands.data={0,0};appendSection(boot,0x10,commands);
    Bytes item;item.data={0,1,0,0};item.data.resize(4+54,0);item.data[4]=7;
    appendSection(boot,0x14,item);
    Bytes magic;magic.data={0,1,0,0};magic.data.resize(4+54,0);magic.data[4]=9;
    appendSection(boot,8,magic);
    Bytes monster;monster.data={0,2,0};monster.data.resize(3+64,0);monster.data[3]=2;monster.data[8]=43;
    if(hole) monster.data.push_back(255);else {monster.data.push_back(0);monster.data.resize(monster.data.size()+64,0);}
    appendSection(boot,0x24,monster);return boot;
}
void ownershipAndFailure() {
    BattlePersistentState s;s.members[7].at(0x118)=123;s.commands[3].at(0x18)=456;s.experienceRate=17;
    s.random.inject({99});require(s.random.rand(10)==9,"Initial RNG context");
    loadBattleTables(s,fixture(true));
    require(s.itemCount==1 && s.magicCount==1 && s.monsterCount==2 && s.monsters.size()==1 && !s.monsters.count(1),"Skipped monster must remain uninitialized/absent");
    require(s.items.at(0).view().u8(0x10)==7 && s.magic.at(0).view().u8(0x10)==9 && s.monsters.at(0).view().i32(0xc)==43,"Container names/sections/body addressing");
    require(s.members.at(7).at(0x118)==123 && s.commands.empty() && s.experienceRate==17 && s.random.used()==1,"Table load did not replace commands or mutated member/RNG lifetime");
    const auto items=s.items;const auto magic=s.magic;const auto monsters=s.monsters;auto bad=fixture(false);bad.data.pop_back();
    bool refused=false;try {loadBattleTables(s,bad);} catch(const std::runtime_error&) {refused=true;}
    require(refused && s.items.at(0).words==items.at(0).words && s.magic.at(0).words==magic.at(0).words && s.monsters.at(0).words==monsters.at(0).words && s.monsterCount==2,"Invalid destination table partially committed ownership");
    Bytes shortBody;shortBody.data.resize(53,0);refused=false;try {decodeBattleItem(shortBody);} catch(const std::runtime_error&) {refused=true;}require(refused,"Partial item body accepted");
    Bytes high;high.data.resize(54,0);high.data[21]=0xab;high.data[36]=0x80;high.data[50]=0xff;
    const auto row=decodeBattleItem(high);require(row.view().u8(0x28)==0xab && row.view().u8(0x29)==0xab && row.view().i16(0x40)==-128 && row.view().i16(0x5a)==-1,"Original element alias or signed-byte extension lost");
}
void retail(const std::filesystem::path& root) {
    const auto boot=Bytes::load(root/"boot_data.dat");BattlePersistentState state;loadBattleTables(state,boot);
    require(state.itemCount==640 && state.items.size()==640 && state.magicCount==512 && state.magic.size()==512 && state.monsterCount==645 && state.monsters.size()==645,"Actual retail table counts differ");
    const auto legacyItems=equipmentRecords(boot);const auto legacyMonsters=monsters(boot);const auto categories=magicCategories(boot);
    for(unsigned i=0;i<640;++i) for(unsigned k=0;k<5;++k) require(state.items.at(int(i)).view().i16(0x40+2*k)==legacyItems[i].attributeBonuses[k],"Existing recovered equipment fields contradicted");
    for(unsigned i=0;i<645;++i) {
        require(legacyMonsters[i].has_value(),"Actual monster hole differs from prior retail decoder");const auto v=state.monsters.at(int(i)).view();const auto& m=*legacyMonsters[i];
        require(v.u8(8)==m.level && v.i32(0xc)==m.maxHp && v.u32(0x38)==m.initialStatus && v.i16(0x46)==m.modelId && v.i8(0x48)==m.modelVariant && v.i8(0x49)==m.modelSub,"Existing recovered monster fields contradicted");
    }
    for(unsigned i=0;i<512;++i) require(state.magic.at(int(i)).view().u8(0x10)==categories[i],"Existing magic-category decoder contradicted");
    const auto enemy=state.monsters.at(48).view();require(enemy.u8(8)==2 && enemy.i32(0xc)==43 && enemy.u8(0x1d)==5 && enemy.u8(0x1e)==0,"Actual formation150 enemy48 definition");
    std::cout<<"RETAIL items="<<state.items.size()<<" magic="<<state.magic.size()<<" monsters="<<state.monsters.size()<<" enemy48_level="<<unsigned(enemy.u8(8))<<" hp="<<enemy.i32(0xc)<<" eva="<<unsigned(enemy.u8(0x1d))<<" mdef="<<unsigned(enemy.u8(0x1e))<<'\n';
}
}
int main(int argc,char** argv) {
    try {
        require(argc==3,"Expected frozen routine FOV and retail assets");const auto p=oracle::load(argv[1]);
        require(p.at("sha256").string()=="110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae","Routine fixture changed");
        unsigned count=0;for(const auto& v:p.at("document").at("loaders").array) {table_test::replay(v);++count;}
        ownershipAndFailure();retail(argv[2]);
        std::cout<<count<<" complete ARM loader records and 2 grouped container/retail cases, 0 failures\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
