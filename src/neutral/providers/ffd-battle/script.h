#pragma once
#include "../../core/battle.h"
#include <array>

namespace seraph::neutral::ffdcombat {
struct Script {
    int main=-1,init=-1,counter=-1;
    std::vector<std::array<int,5>> code;
};
struct Decision {
    int target=0,spell=-1,message=-1;
    bool attack=false;
    Battle::End result=Battle::End::no;
};
struct Subject {
    int turns=0,hpPercent=0;
    bool down=false,noDeath=false;
};
struct Mind {
    int variable=0;
    bool hit=false;
    std::vector<Decision> run(const Script&,int entry,const std::function<int(int)>& dice,const std::function<Subject*(int,int)>& select);
};
}
