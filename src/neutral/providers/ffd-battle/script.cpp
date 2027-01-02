#include "script.h"
#include <stdexcept>

namespace seraph::neutral::ffdcombat {
// Normalized bank 0 from FFOracle/tools/ffd_module_combat.py. A turn can
// issue more than one action. Each hook has its own instruction budget.
std::vector<Decision> Mind::run(const Script& script,int entry,const std::function<int(int)>& dice,const std::function<Subject*(int,int)>& select){
    std::vector<Decision> actions;
    if(entry<0)return actions;
    int pc=entry,target=0;
    auto* selected=select(0,0);
    auto result=Battle::End::stopped;
    const auto value=[&](int bank,int key){
        if(bank==0)return key;
        if(bank==2)return selected?(key==9?selected->hpPercent:selected->turns):0;
        if(bank==3)return variable;
        if(bank==5){
            const int low=int(unsigned(key)>>16),high=key&65535;
            return high<low?low:low+dice(high-low+1);
        }
        throw std::runtime_error("Unsupported battle variable.");
    };
    for(int steps=0;steps<1024;++steps){
        const auto [op,a,b,c,branch]=script.code.at(std::size_t(pc++));
        switch(op){
        case 0:break;
        case 1:pc=branch;break;
        case 7:if(a==-32768&&selected)selected->noDeath=true;break;
        case 70:
            if(a==4104)result=Battle::End::won;
            if(a==4105)result=Battle::End::lost;
            break;
        case 8:variable=value(a,b);break;
        case 20:if(value(a,b)!=c)pc=branch;break;
        case 22:if(value(a,b)>=c)pc=branch;break;
        case 23:if(value(a,b)>c)pc=branch;break;
        case 25:if(value(a,b)<c)pc=branch;break;
        case 90:if(!hit)pc=branch;hit=false;break;
        case 91:if(!selected||!selected->down)pc=branch;break;
        case 94:if(!select(a,b))pc=branch;break;
        case 10:target=a;break;
        case 11:selected=select(a,b);break;
        case 12:actions.push_back({0,-1,a});break;
        case 100:actions.push_back({target,a?b:-1,-1,!a});break;
        case 101:{
            if(a<1||b<1||a>255||b>255)throw std::runtime_error("Invalid battle action weights.");
            const bool attack=dice(a+b)<=a;
            actions.push_back({target,attack?-1:c,-1,attack});
            break;
        }
        case 240:actions.push_back({0,-1,-1,false,result});return actions;
        case 255:return actions;
        default:throw std::runtime_error("Unsupported monster instruction.");
        }
    }
    throw std::runtime_error("Monster script did not finish its turn.");
}
}
