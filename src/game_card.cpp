#include "game_card.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace seraph {
namespace fs=std::filesystem;
namespace {
constexpr char header[]="FFSeraph game card ";
void require(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
}
bool validGameId(const std::string& id) {
    return id.size()>=8&&id.size()<=64&&id.front()!='-'&&
        std::all_of(id.begin(),id.end(),[](char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-';});
}
GameCard parseGameCard(const std::string& text) {
    std::istringstream in(text);std::string line;
    const auto next=[&]{if(!std::getline(in,line))return false;if(!line.empty()&&line.back()=='\r')line.pop_back();return true;};
    require(next()&&line.rfind(header,0)==0,"This is not an FFSeraph game card.");
    require(line.substr(sizeof(header)-1)=="1","This game needs a newer FFSeraph.");
    GameCard card;card.game.saves=0;std::string needs;
#ifdef SERAPH_MODULES
    bool module=false; // a game module (docs/MODULES.md): content=module/1
#endif
    while(next()) {
        const auto eq=line.find('=');if(eq==std::string::npos)continue;
        const auto key=line.substr(0,eq),value=line.substr(eq+1);
        if(key=="id")card.game.id=value;
        else if(key=="saves"&&!value.empty()&&value.size()<=9&&value.find_first_not_of("0123456789")==std::string::npos)card.game.saves=std::uint32_t(std::stoul(value));
        else if(key=="title")card.game.title=value;
        else if(key=="version")card.game.version=value;
        else if(key=="ruleset")card.game.ruleset=value;
        else if(key=="author")card.author=value;
        else if(key=="base")card.base=value;
#ifdef SERAPH_MODULES
        else if(key=="content")module=value=="module/1";
#endif
        else if(key=="title-picture")card.titlePicture=value;
        else if(key=="own-picture")card.ownPictures.emplace(value);
        else if(key=="needs")needs+=(needs.empty()?"":", ")+value;
        // Unknown keys are information a newer launcher adds; what a game
        // cannot do without stands under needs.
    }
    auto& g=card.game;
    require(validGameId(g.id)&&g.saves>0&&!g.title.empty(),"The game card is damaged. Add the game again.");
    require(g.title.size()<=NativeSaveGame::textLimit&&g.version.size()<=NativeSaveGame::textLimit&&g.ruleset.size()<=NativeSaveGame::textLimit,
        "The game card is damaged. Add the game again.");
    require(card.titlePicture.find_first_of("/\\:")==std::string::npos,"The game card is damaged. Add the game again.");
    require(card.base=="ffd","\""+g.title+"\" stands on another game ("+card.base+") and needs a newer FFSeraph.");
#ifdef SERAPH_MODULES
    // A game module names rules of its own; the neutral core judges them.
    if(!(module&&g.ruleset!="ffd"))
#endif
    require(g.ruleset=="ffd","\""+g.title+"\" uses other rules ("+g.ruleset+") and needs a newer FFSeraph.");
    require(needs.empty(),"\""+g.title+"\" needs a newer FFSeraph ("+needs+").");
    return card;
}
std::optional<GameCard> gameCardBeside(const fs::path& dataFolder) {
    std::error_code error;
    const auto path=dataFolder.parent_path()/gameCardName;
    if(!fs::is_regular_file(path,error))return std::nullopt;
    std::ifstream in(path,std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    require(in.good()||in.eof(),"The game card could not be read.");
    require(text.size()<=(4u<<20),"The game card is damaged. Add the game again.");
    return parseGameCard(text);
}
}
