#include "battle_equipment.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool b,const std::string& why){if(!b)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& b){std::uint64_t n=14695981039346656037ULL;for(auto v:b.data)n=(n^v)*1099511628211ULL;return n;}
std::uint64_t hash(const std::array<std::int32_t,640>& words){BattleImage<0xa00> b;for(unsigned i=0;i<640;++i)b.view().put32(4*i,words[i]);return hash(b.view().bytes());}
struct Case {
    int part=0,id=0,jobClass=0;BattlePersistentState game;MemberStatusImage m;FieldItemInventory bag;
    explicit Case(std::istream& in){unsigned flags=0,locks=0,types=0;int s0=0,s1=0;in>>part>>id>>jobClass>>flags>>locks>>types>>s0>>s1;
        auto v=m.view();v.put8(0x12c,flags);v.put32(0x58,locks);v.put32(0x128,types);v.put16(0x4e,s0);v.put16(0x50,s1);
        game.items.emplace(0,BattleItemImage{});
        game.items.emplace(5,BattleItemImage{}); // Original allocated, empty table cell.
        for(int i=1;i<5;++i){unsigned type=0,f=0,j=0;in>>type>>f>>j;auto it=game.items[i].view();it.put8(0x10,type);it.put16(0x26,f);it.put32(0x5c,j);}
    }
    void quantities(std::istream& in){for(unsigned k=1;k<5;++k){int q=0;in>>q;bag.counts[0][k]=q;bag.slots[0][k-1]=q?int(k):0;}}
};
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected native equipment fixture");std::ifstream input(argv[1]);std::string line;std::getline(input,line);check(line=="SERAPH_BATTLE_EQUIPMENT_ARM_V1","Equipment fixture version");unsigned p=0,s=0,l=0;
    while(std::getline(input,line)){std::istringstream in(line);char tag=0;in>>tag;Case c(in);
        if(tag=='P') {int battle=0,expected=0,part=0,partExpected=0,bothExpected=0;in>>battle>>expected>>part>>partExpected>>bothExpected;
            check(equipmentAllowed(c.game,c.m.view(),c.jobClass,c.id,c.part,battle)==bool(expected),"IsEquip native predicate "+std::to_string(p));
            check(equipmentPartSelectable(c.game,c.m.view(),part)==bool(partExpected),"IsPartEquip native predicate");
            check(equipmentTakesBothHands(c.game,c.m.view(),part)==bool(bothExpected),"IsBothHand native predicate");++p;
        }else if(tag=='S') {
            c.quantities(in);bool expected=false,full=false;std::uint64_t member=0,counts=0,slots=0;in>>expected>>full>>member>>counts>>slots;
            const auto result=equipMemberItem(c.bag,c.game,c.m,c.jobClass,c.id,c.part);
            check(result.changed==expected&&result.bagFull==full,"Equip return/bag-full native result "+std::to_string(s));
            check(hash(c.m.view().bytes())==member&&hash(c.bag.counts[0])==counts&&hash(c.bag.slots[0])==slots,"Equip complete member/inventory native image "+std::to_string(s));++s;
        }else if(tag=='L') {
            c.quantities(in);int mode=0,count=0;in>>mode>>count;BattleState b;b.actor(0).put8(0,1);b.view().put64(0x6e20,1);c.game.members.emplace(0,c.m);
            startBattleEquipmentMenu(b,c.game,c.bag,c.jobClass,c.part);const auto v=b.view();
            check(v.i32(0x6e18)==mode&&v.i32(0x6fc8)==count,"Original battle equipment hand/length "+std::to_string(l));
            for(int i=0;i<count;++i){int id=0;in>>id;check(v.i32(0x6fcc+4*i)==id,"Original battle candidate order/gaps/Remove");}
            for(int i=0;i<count;++i){int enabled=0;in>>enabled;check(v.u8(0x79cc+i)==enabled,"Original battle candidate availability");}
            for(int i=count;i<640;++i)check(v.i32(0x6fcc+4*i)==-1&&!v.u8(0x79cc+i),"Battle list untouched tail");++l;
        }else throw std::runtime_error("Unknown equipment fixture row");
        check(bool(in),"Truncated equipment fixture");
    }
    check(p==1000&&s==360&&l==100,"Equipment native coverage changed");
    std::cout<<p<<" predicates, "<<s<<" complete ordered swaps, "<<l<<" original battle candidate lists and enable passes; zero failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
