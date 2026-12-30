#include "parties.h"
#include <stdexcept>
#include <utility>

namespace seraph::neutral {
void lead(Game& game,std::size_t party){
    if(party>=game.parties.size()||std::size_t(game.led)>=game.parties.size())throw std::logic_error("lead: no such party");
    if(party==std::size_t(game.led))return;
    game.parties[std::size_t(game.led)]=std::exchange(game.party,std::move(game.parties[party]));
    game.parties[party].clear();
    game.led=int(party);
}
void carry(Game& game,std::size_t bag){
    if(bag>=game.packs.size()||std::size_t(game.carried)>=game.packs.size())throw std::logic_error("carry: no such bag");
    if(bag==std::size_t(game.carried))return;
    auto& old=game.packs[std::size_t(game.carried)];
    auto& now=game.packs[bag];
    old.bag=std::exchange(game.bag,std::move(now.bag));
    old.gil=std::exchange(game.gil,now.gil);
    old.together=std::exchange(game.together,std::move(now.together));
    now=Pack{};
    game.carried=int(bag);
    tell(game);
}
void tell(Game& game){for(auto& c:game.characters)c.together=game.together;}
int leader(const Game& game){
    for(const int who:game.party)if(who>=0)return who;
    return -1;
}
}
