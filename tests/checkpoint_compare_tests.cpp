#include "checkpoint_compare.h"
#include <algorithm>
#include <iostream>

using namespace seraph;
namespace {
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
}
int main(){try{
    CheckpointComparisonState before;
    auto& base=before.persistent;
    base.gameData=123;base.map=1015;base.story=4;base.names={"Sol","Diana"};
    base.members.push_back({0,{}});base.members.push_back({1,{}});
    base.members[0].image.view().put16(0x4e,22);base.members[0].image.view().put32(0x118,45);
    for(auto& party:base.groups)party.fill(-1);
    base.groups[0][0]=0;
    check(compareCheckpoints(before,before).empty(),"Identical checkpoints must have no displayed changes");
    auto after=before;
    auto& end=after.persistent;
    end.members[0].image.view().put16(0x4e,28);end.members[0].image.view().put32(0x118,43);
    end.counts[2][28]=3;end.wallets[1]=500;end.groups[0][1]=1;
    end.flags1[2][3]|=1<<18;end.flags2[0]=2;end.vars1[2][9]=17;end.vars3[1]=51;
    end.randomDraws=5;after.formation=148;after.battleParty.push_back({0,40,45,3,8,0});
    const auto changes=compareCheckpoints(before,after);
    const auto row=[&](const std::string& group,const std::string& label,const std::string& oldValue,const std::string& newValue){
        return std::any_of(changes.begin(),changes.end(),[&](const auto& change){
            return change.group==group&&change.label==label&&change.before==oldValue&&change.after==newValue;
        });
    };
    check(row("Party","Group 1 slot 2","Empty","Diana [1]")&&row("Equipment","Sol [0] right hand","Item 22","Item 28")&&
        row("Vitals","Sol [0] HP","45","43"),"Party, item slot or persistent HP difference");
    check(row("Inventory","Bag 3 Item 28","0","3")&&row("Gil","Wallet 2","0","500"),"Inventory or wallet ownership difference");
    check(row("Story flags","Bank 1 page 2 flag 114","Clear","Set")&&row("Story variables","Bank 1 page 2 index 9","0","17")&&
        row("Map flags","Bank 2 flag 1","Clear","Set"),"Flag and variable bank or page differs");
    check(row("Battle","Formation","Field","148")&&row("Battle vitals","Sol [0]","Absent","40/45 HP, 3/8 MP, status 0x0")&&
        row("RNG","Field draws","0","5"),"Battle vitals must remain distinct from persistent HP");
    end.map=1001;
    const auto acrossMaps=compareCheckpoints(before,after);
    check(std::none_of(acrossMaps.begin(),acrossMaps.end(),[](const auto& change){return change.group=="Map flags"||change.group=="Map variables";}),
        "Map scratch values must not be compared across areas");
    end.gameData=124;bool incompatible=false;
    try{compareCheckpoints(before,after);}catch(const std::exception&){incompatible=true;}
    check(incompatible,"Different gameplay data must be refused");
    end.gameData=123;end.suspend="raw anchor";bool unverified=false;
    try{compareCheckpoints(before,after);}catch(const std::exception&){unverified=true;}
    check(unverified,"A bounded checkpoint must be reconstructed before comparison");
    std::cout<<"Checkpoint comparison covers entity ownership, gear, vitals, storage, flag scope and incompatible sources\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
