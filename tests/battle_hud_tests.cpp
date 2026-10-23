#include "battle_hud.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace seraph;
void check(bool b,const std::string& why){if(!b)throw std::runtime_error(why);}
std::string encode(const BattleHudDraw& d){std::ostringstream s;s<<int(d.kind);for(int n:d.rect)s<<' '<<n;s<<' '<<d.value<<' '<<d.flags<<' '<<d.color<<' '<<std::quoted(d.text);return s.str();}
int main(int argc,char** argv){try{
    check(argc==3,"Expected native HUD traces and assets");const auto assets=prepareBattleHudAssets(argv[2]);
    const std::array<unsigned,26> offsets{0,4,0x10,0x2c,0x30,0x38,0xb4,0xb8,0xbc,0x138,0x140,0x144,0x14c,0x1b0,0x1b4,0x1b8,0x1bc,0x1c0,0x1cc,0x1e0,0x220,0x224,0x408,0x40c,0x410,0x414};
    std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_BATTLE_HUD_ARM_V1","HUD fixture format");unsigned profiles=0,commands=0;
    while(std::getline(in,line)){std::istringstream header(line);char tag;int mode,count,selected,active,clock,threshold,language;header>>tag>>mode>>count>>selected>>active>>clock>>threshold>>language;check(tag=='P',"Expected profile");
        BattleState b;auto v=b.view();v.put8(0x6e0d,active);v.put64(0x6e20,battleActorHandle(selected));v.put32(0x7dbc,clock);v.put32(0x7de0,threshold);
        for(int i=0;i<(mode==2?8:count);++i)for(auto off:offsets){std::int64_t n;check(bool(header>>n),"Incomplete actor profile");b.actor(mode==2?i+5:i).put32(off,n);}
        const auto before=b.words;const auto name=[](int id){return "NAME"+std::to_string(id);};const auto msg=[](int id){return "MSG"+std::to_string(id);};
        const auto out=mode==2?battleEnemyHud(b,[](int id){return "ENEMY"+std::to_string(id);}):battlePartyHud(b,count,assets.animation,mode==1,name,msg,language);
        check(before==b.words,"HUD drawing mutated original battle state");unsigned at=0;
        while(std::getline(in,line)&&line!="E"){check(line.compare(0,2,"D ")==0,"Expected draw trace");check(at<out.size(),"Native has more draw commands at profile"+std::to_string(profiles));
            const auto actual=encode(out[at]);check(actual==line.substr(2),"HUD profile"+std::to_string(profiles)+" command"+std::to_string(at)+"\n expected "+line.substr(2)+"\n actual   "+actual);++at;++commands;}
        check(at==out.size(),"Native has fewer draw commands at profile"+std::to_string(profiles));++profiles;
    }
    check(profiles==480&&commands>10000,"Incomplete original HUD coverage");
    BattleState b;auto v=b.view();check(!battlePartyHudVisible(b),"State0 is white");v.put32(0x6de8,2);check(battlePartyHudVisible(b),"Idle party panel");
    v.put8(0x6e0d,1);for(int phase=1;phase<=6;++phase){v.put32(0x6e18,phase);check(battlePartyHudVisible(b)==(phase==1||phase==6),"Skill information replaces party panel");}
    v.put8(0x7c4c,1);check(battlePartyHudVisible(b),"Targets show full-width party panel");v.put8(0x7d78,1);check(!battlePartyHudVisible(b),"Bottom messages replace party panel");
    for(unsigned id=0x58;id<=0x89;++id){BattleHudDraw d;d.kind=BattleHudKind::icon;d.value=id;d.rect={422,284,0,0};const auto cmd=battleHudIcon(assets,d);
        ImagePixels pixels{640,384,std::vector<std::uint8_t>(640*384*4)};drawBattleRectangle(pixels,assets.images.at(cmd.texture).pixels,cmd);}
    std::cout<<profiles<<" native panel profiles; "<<commands<<" ordered draw commands; visibility, original icon raster and read-only state checks passed\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
