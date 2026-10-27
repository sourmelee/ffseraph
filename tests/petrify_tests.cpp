#include "battle_petrification.h"
#include "battle_enemy_transform.h"
#include "battle_poison.h"
#include "battle_appearance.h"
#include "battle_action_request.h"
#include "battle_spells.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned p,unsigned width,std::int64_t n){if(width==1)v.put8(p,n);else if(width==2)v.put16(p,n);else if(width==4)v.put32(p,n);else if(width==8)v.put64(p,n);else throw std::runtime_error("Fixture width");}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original automatic-command fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_PETRIFY_ARM_V1","Automatic fixture format");
    BattleState b;BattlePersistentState game;char kind=0;unsigned slot=0,cases=0,party=0;int mode=0;int chosen=-1;bool hook=false,guest=false;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot>>mode>>chosen>>party;b={};game={};hook=guest=false;++cases;++counts[unsigned(kind)];auto m=game.monsters[0].view();m.put16(0x46,12);m.put8(0x48,3);}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="P"){unsigned p,k;row>>p>>k;b.view().put64(p,battleActorHandle(int(k)));}
        else if(tag=="O"){unsigned k;row>>k;b.actor(k).put64(0x648,k+1);}
        else if(tag=="M"){unsigned k;row>>k;b.actor(k).put64(8,k+1);b.actor(k).put32(0x10,k);game.members[k];}
        else if(tag=="D"){unsigned all,action;row>>all>>action;for(int id:{1,2,3}){auto c=game.commands[id].view();c.put8(0x1c,all*8);c.put8(0x26,action);}}
        else if(tag=="H")row>>hook>>guest;
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);game.random.inject(raw);row.clear();}
        else if(tag=="E"){unsigned expected,n,draws;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<std::int64_t> calls(n);for(auto& k:calls)row>>k;std::vector<std::int64_t> actual;
            BattleDeathServices services;services.clearWaitEffect=[&](unsigned k){actual.insert(actual.end(),{1,k});};
            services.clearGuard=[&](unsigned k){clearBattleGuard(b,k,services);};
            services.setMagicStatus=[&](unsigned k,unsigned type,int time){actual.insert(actual.end(),{2,k,type,time});};
            BattleAutoCommandServices automatic;automatic.cancelMenu=[&]{actual.push_back(5);};
            automatic.setCommand=[&](unsigned k,int id){actual.insert(actual.end(),{4,k,id});};
            automatic.startGuestScript=[&](unsigned k,int id){actual.insert(actual.end(),{6,k,id});return guest;};
            automatic.hasConfusedScript=[&](int id){check(id==2,"Original miniature BSC entry");actual.push_back(7);return hook;};
            BattleActionServices actions;actions.hideStatus=[&](unsigned k){hideBattleStatusDisplay(b.actor(k));};
            actions.waitAnimation=[&](unsigned k){actual.insert(actual.end(),{4,k});};actions.restoreStatusPalette=[&](unsigned k){actual.insert(actual.end(),{6,k});};actions.reserveSecondarySE=[&](int id){actual.insert(actual.end(),{10,id});};
            BattleEnemyTransformServices transform;transform.model=[&](unsigned k,int image,int palette){actual.insert(actual.end(),{9,k,image,palette,1});};
            transform.disposeTexture=[&](int id){actual.insert(actual.end(),{7,id,8,id});};transform.copyController=[&](unsigned k,unsigned bank){actual.insert(actual.end(),{11,k,bank});};
            const auto dead=[&](unsigned k,bool hook){actual.insert(actual.end(),{5,k,hook});};
            const auto gradual=[&](unsigned k,int step){return addBattleGradualStone(b,k,step,services,dead);};
            int result=0;
            if(kind=='S')result=gradual(slot,mode);
            else if(kind=='A')result=addBattlePetrificationStatus(b,game,slot,services,[&](unsigned k){actual.insert(actual.end(),{3,k});return true;},gradual);
            else if(kind=='I'){BattleControlServices control;control.deadCharacter=dead;control.gradualStone=gradual;control.clearWaitEffect=services.clearWaitEffect;result=advanceBattlePoisonInterval(b,actions.waitAnimation,control,&game.random);}
            else if(kind=='F')setBattleEnemyTransformStatus(b,game,slot,bool(mode),actions,transform);
            else if(kind=='X')execBattleEnemyTransform(b,slot,actions,transform);
            else throw std::runtime_error("Unknown petrification fixture phase");
            if(result!=int(expected)||game.random.used()!=draws||hash(b.view().bytes())!=image||actual!=calls){std::cerr<<"CASE "<<cases<<" "<<kind<<" result="<<result<<" expected="<<expected<<" RNG="<<game.random.used()<<"/"<<draws<<" hash="<<hash(b.view().bytes())<<"/"<<image<<" calls=";for(auto c:actual)std::cerr<<c<<',';std::cerr<<" expectedcalls=";for(auto c:calls)std::cerr<<c<<',';std::cerr<<'\n';throw std::runtime_error("Original automatic full-image/result/service comparison");}
        }else throw std::runtime_error("Unknown automatic fixture row");
        check(bool(row),"Truncated automatic fixture row");std::string extra;check(!(row>>extra),"Unexpected automatic fixture columns");
    }
    check(counts['S']==512&&counts['A']==512&&counts['I']==128&&counts['F']==512&&counts['X']==512,"Complete original petrification/transform matrix");
    std::cout<<"3072 original gradual Stone/status/interval/transform calls matched whole images, RNG and ordered services\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
