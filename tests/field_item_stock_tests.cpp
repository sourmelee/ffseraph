#include "field_story.h"
#include "oracle_data.h"
#include <iostream>
using namespace seraph;
namespace {
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
int word(std::int64_t n) {const auto b=std::uint32_t(n);return b<=0x7fffffffU?int(b):int(std::int64_t(b)-0x100000000LL);}
int portable(const std::filesystem::path& path) {
    const auto data=oracle::load(path);int count=0;
    for(const auto& v:data.at("document").at("vectors").array) {
        const auto& s=v.at("state");const auto& call=s.at("call").array;
        if(call[0].number()!=7 || call[2].number()!=3) continue;
        FieldBanks banks(0);banks.inventory=std::make_shared<FieldItemInventory>();auto& inv=*banks.inventory;inv.catalog.resize(640);
        for(std::size_t i=0;i<s.at("bag_slot").array.size();++i) inv.slots[0][i]=word(s.at("bag_slot").at(i).number());
        for(std::size_t i=0;i<s.at("bag_count").array.size();++i) inv.counts[0][i]=word(s.at("bag_count").at(i).number());
        require(std::uint32_t(fieldReference(banks,7,int(call[1].number()),3,word(call[3].number())))==std::uint32_t(v.at("expect").at("ret").number()),"Stock return projection differs from frozen ARM vector");++count;
    }
    require(count==10,"Portable stock projection inventory");return count;
}
void ownership(const std::filesystem::path& root) {
    const auto boot=Bytes::load(root/"boot_data.dat");const auto scenario=scenarioStarts(boot).at(0);auto items=newGameFieldItems(scenario,boot);
    require(items.catalog.size()==640 && items.activeBag==0 && items.activeBag==scenario.tail[8],"Real New Game item catalog/bag provenance");
    for(unsigned b=0;b<3;++b) for(unsigned i=0;i<640;++i) require(items.counts[b][i]==0 && items.slots[b][i]==0,"New Game original memset scope");
    FieldBanks banks(0);banks.inventory=std::make_shared<FieldItemInventory>(std::move(items));
    for(unsigned b=0;b<3;++b) {banks.inventory->activeBag=b;banks.inventory->counts[b][418]=int(b)+3;banks.inventory->slots[b][418]=int(b)+5;}
    for(unsigned b=0;b<3;++b) {banks.inventory->activeBag=b;require(fieldReference(banks,7,418,3,-123)==int(b)+3,"Active item bag/index semantics");}
    banks.inventory->slots[2][418]=-1;require(fieldReference(banks,7,418,3,0)==0,"Absent bag slot returns0 regardless of stale count");
    banks.inventory->slots[2][418]=0;banks.inventory->counts[2][418]=-17;require(fieldReference(banks,7,418,3,99)==-17,"Stock word must not clamp/sign-normalize");
    banks.resetForMapSelect();require(fieldReference(banks,7,418,3,99)==-17 && banks.inventory->activeBag==2,"MapSelect reset changed inventory ownership");
    auto badScenario=scenario;badScenario.tail[8]=3;bool stopped=false;try {newGameFieldItems(badScenario,boot);} catch(const Unsupported&) {stopped=true;}require(stopped,"Unknown scenario bag accepted");
    const auto before=banks.inventory->counts;
    for(int item:{-1,640}) {stopped=false;try {fieldReference(banks,7,item,3,0);} catch(const Unsupported&) {stopped=true;}require(stopped && banks.inventory->counts==before,"Invalid item mutated stock");}
    banks.inventory.reset();stopped=false;try {fieldReference(banks,7,418,3,0);} catch(const Unsupported&) {stopped=true;}require(stopped,"Unknown inventory guessed as empty");
    banks.inventory=std::make_shared<FieldItemInventory>();stopped=false;try {fieldReference(banks,7,418,3,0);} catch(const Unsupported&) {stopped=true;}require(stopped,"Unknown catalog guessed as loaded");
    stopped=false;try {fieldReference(banks,7,418,2,0);} catch(const Unsupported&) {stopped=true;}require(stopped,"Unsupported item record semantics acknowledged");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;try {require(argc==3,"Expected frozen subref transport and retail root");pass+=portable(argv[1]);ownership(argv[2]);++pass;}
    catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" field-item stock checks, "<<fail<<" failures (10 return projections; full subref family pending)\n";return fail?1:0;
}
