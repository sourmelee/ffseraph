#include "battle_spells.h"
#include <fstream>
#include <sstream>
#include <iostream>
using namespace seraph;
namespace {void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original ARM fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_BATTLE_SPELLS_ARM_V1","Fixture version");unsigned cases=0;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;std::vector<std::int64_t> x;std::int64_t n;while(row>>n)x.push_back(n);
        BattleState b;BattlePersistentState g;auto a=b.actor(0),t=b.actor(5),v=b.view();auto m=g.magic[1].view(),p=g.members[0].view();a.put8(0,1);a.put64(8,1);a.put32(0xa8,100);a.put32(0x150,100);t.put32(0x150,100);t.put32(0x14c,32);a.put32(0x46c,1);a.put32(0x468,1);t.put8(0,1);t.put32(4,5);
        const auto set=[&](BattleImageView view,unsigned at,std::int64_t value){view.put32(at,value);};
        if(tag=='C'){check(x.size()==9,"Cost fixture width");a.put8(0,x[0]);set(a,0x14,x[1]);m.put8(0x18,x[2]);m.put8(0x19,x[3]);m.put8(0x10,x[4]);set(p,0x190,x[5]);set(p,0x154,x[6]);set(p,0x194,x[7]);check(battleMagicCost(g,a,m)==x[8],"Native MP cost");}
        else if(tag=='H'||tag=='D'){
            set(a,0x14,x[0]);set(t,0x14,x[1]);set(a,0x28,x[2]);set(a,0x44,x[3]);set(a,0x48,x[4]);set(t,0x44,x[5]);set(t,0x48,x[6]);set(t,0x60,x[7]);set(t,0x64,x[8]);set(a,0xb4,x[9]);set(t,0xb4,x[10]);set(t,0xb8,x[11]);m.put16(0x42,x[12]);m.put8(0x3d,x[13]);set(t,0x70,x[14]);set(t,0x74,x[15]);set(t,0x78,x[16]);set(t,0x7c,x[17]);set(p,0x198,x[18]);set(p,0x188,x[19]);set(t,0x150,x[20]);set(v,0x7f08,x[21]);m.put16(0x28,x[22]);g.random.inject({std::uint32_t(x[23])});
            m.put8(0x10,1);m.put8(0x1a,100);m.put16(0x2a,20);m.put16(0x24,2);for(int i=0;i<x[21];++i)v.put64(0x7f10+8*i,6);
            const int actual=tag=='H'?battleMagicHit(b,g,0,5):calcBattleMagicDamage(b,g,0,5);
            if(actual!=x[24]){std::cerr<<"CASE "<<cases<<" "<<tag<<" expected="<<x[24]<<" actual="<<actual<<'\n';throw std::runtime_error("Native spell numeric result");}
            check(g.random.used()==x[25],"Native spell random draw count");if(tag=='D')check(a.u32(0xb8)==x[26]&&a.u32(0xc0)==x[27]&&t.u32(0xbc)==x[28],"Native spell numeric side effects");
        }else if(tag=='P'){set(a,0xb4,x[0]);set(a,0xdc,x[1]);set(a,0x1d8,991);clearBattlePoisonStatus(b,0);check(a.u32(0xb4)==x[2]&&a.u32(0x1d8)==x[3],"Native poison pair clearing and timer preservation");}
        else if(tag=='E'){set(a,0xb4,x[0]);m.put8(0x10,x[1]);m.put8(0x20,x[2]);m.put8(0x18,x[3]);set(a,0x38,x[4]);m.put8(0x19,x[5]);p.put8(0x2b4,x[6]?2:0);set(a,0xc0,x[7]?0x40000000U:0);v.put64(0x6e20,1);set(v,0x6e18,2);set(v,0x6fc8,1);set(v,0x6fcc,1);checkBattleSpellMenu(b,g);check(v.u8(0x79cc)==x[8],"Native spell castable/sealed/cost enable");}
        else if(tag=='N'){BattleMemberTables tables;g.magicCount=32;g.commands[1].view().put16(0x1e,x[0]);g.commands[1].view().put32(0x20,x[1]);g.commands[1].view().put8(0x2c,x[2]);p.put32(0x5c,x[3]);p.put32(0x2b4,x[4]);
            for(int i=0;i<32;++i){g.magic[i].view().put8(0x10,x[6+i]);tables.initial.categories.push_back(std::uint8_t(x[6+i]));}
            const auto list=battleSpellCommandList(g,tables,0,1,{},[](int){return 0;},x[5]!=0);check(list.size()==x[38],"Native category list count");for(unsigned i=0;i<list.size();++i)check(list[i]==x[39+i],"Native category list placeholders/order/padding");
        }
        else throw std::runtime_error("Fixture row type");++cases;
    }
    check(cases==1280,"Complete native fixture");
    // Unsupported removals remain explicit, and do not clear an unrelated ailment.
    BattleState b;b.actor(0).put32(0xb4,8);b.actor(0).put32(0xdc,8);bool stopped=false;try{clearBattlePoisonStatus(b,0);}catch(const Unsupported&){stopped=true;}check(stopped&&b.actor(0).u32(0xb4)==8,"Unowned status clearing boundary");
    std::cout<<cases<<" original ARM spell costs, hits, healing, enables and poison-clear profiles matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
