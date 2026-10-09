#include "battle_physical_replay.h"
#include <iostream>
int main(int argc,char** argv) {
    try {
        battle_test::require(argc==2,"Expected frozen battle vectors");unsigned pass=0,fail=0,index=0;
        const auto doc=oracle::load(argv[1]).at("document");
        for(const auto& c:doc.at("cases").array) {
            if(physical_test::supports(c.at("case").string())) {
                try {physical_test::replay(c);++pass;}
                catch(const std::exception& e) {++fail;std::cerr<<"FAIL "<<c.at("case").string()<<"["<<index<<"] "<<e.what()<<'\n';}
            }
            ++index;
        }
        std::cout<<pass<<" original physical ARM vectors passed; "<<fail<<" failures; whole action vectors remain separate\n";
        return fail?1:0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
