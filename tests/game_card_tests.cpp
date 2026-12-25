// Custom games of the launcher's library (docs/GAME_LIBRARY.md): the card
// beside the data folder, the GAME chunk and which save loads where.
#include "game_card.h"
#include "game_data_package.h"
#include "story_save.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
void write(const fs::path& path,const std::string& text){std::ofstream(path,std::ios::binary)<<text;}
const std::string card="FFSeraph game card 1\r\nid=3f0c2b7e-hollow\nsaves=2\ntitle=The Lamp of Hollowmere\nauthor=Jack = me\n"
    "version=1.1\nbase=ffd\nruleset=ffd\ntitle-picture=title.png\nsomething-newer=1\n";
std::string refusal(const std::string& text){
    try{parseGameCard(text);}catch(const std::exception& e){return e.what();}
    return {};
}
std::string swapped(std::string text,const std::string& from,const std::string& to){return text.replace(text.find(from),from.size(),to);}
NativeSaveState blank(){
    NativeSaveState s;s.engine="test";s.gameData=1;s.gameDataContent=2;s.map=0;s.names={"Rowan"};
    s.random.fill(1);
    for(auto& g:s.groups)g.fill(-1);
    for(auto& b:s.slots)b.fill(-1);
    return s;
}
}
int main() {
    try {
        const auto read=parseGameCard(card);
        check(read.game.id=="3f0c2b7e-hollow"&&read.game.saves==2&&read.game.title=="The Lamp of Hollowmere"&&read.author=="Jack = me"&&
              read.game.version=="1.1"&&read.titlePicture=="title.png","the card reads back");
        check(refusal("hello").find("not an FFSeraph game card")!=std::string::npos,"another file is refused");
        check(refusal(swapped(card,"card 1","card 2"))=="This game needs a newer FFSeraph.","a newer card is refused");
        check(refusal(swapped(card,"ruleset=ffd","ruleset=ffd+materia")).find("other rules (ffd+materia)")!=std::string::npos,"unknown rules are named");
        check(refusal(swapped(card,"base=ffd","base=ff5")).find("another game (ff5)")!=std::string::npos,"an unknown base is named");
        check(refusal(card+"needs=draw-points\nneeds=sockets\n").find("(draw-points, sockets)")!=std::string::npos,"unknown features are named");
        for(const auto& bad:{swapped(card,"id=3f0c2b7e-hollow","id=../saves"),swapped(card,"saves=2","saves=0"),swapped(card,"saves=2","saves=x"),
                swapped(card,"title=The Lamp of Hollowmere","title="),swapped(card,"title.png","../title.png")})
            check(refusal(bad).find("damaged")!=std::string::npos,"a damaged card is refused");

        // Which save loads where.
        const GameDataIdentity ffd(1,2);
        GameDataIdentity mine(10,20);mine.game=read.game;
        auto changed=GameDataIdentity(11,21);changed.game=read.game;changed.game->version="1.2";
        auto later=changed;later.game->saves=3;
        auto other=changed;other.game->id="another-game";other.game->title="Another";
        auto ruled=changed;ruled.game->ruleset="ffd+x";
        auto save=blank();
        check(nativeSaveGameDataProblem(save,ffd).empty()&&nativeSaveGameDataProblem(save,GameDataIdentity(3,4))=="This save needs different game data.",
            "Final Fantasy Dimensions keeps its rule");
        auto twin=mine;twin.game.reset();
        GameDataIdentity pictures(1,2);pictures.game=read.game; // a game that changed only pictures has the same data
        check(nativeSaveGameDataProblem(save,pictures)=="This save belongs to Final Fantasy Dimensions.","its saves never load in a custom game");
        save.gameData=10;save.gameDataContent=20;save.game=read.game;
        check(nativeSaveGameDataProblem(save,mine).empty()&&nativeSaveGameDataProblem(save,changed).empty(),"a custom game keeps its saves when it changes");
        check(nativeSaveSameGameData(save,mine)&&!nativeSaveSameGameData(save,changed),"the change itself is still seen");
        check(nativeSaveGameDataProblem(save,twin)=="This save belongs to The Lamp of Hollowmere."&&!nativeSaveGameDataCompatible(save,other),
            "a custom game's save loads nowhere else");
        check(nativeSaveGameDataProblem(save,later).find("from version 1.1 of the game")!=std::string::npos&&!nativeSaveGameDataCompatible(save,ruled),
            "the maker can end old saves");
        auto session=save;session.suspend="x";
        check(nativeSaveGameDataProblem(session,mine).empty()&&nativeSaveGameDataProblem(session,changed).find("another version")!=std::string::npos,
            "a session needs the very same data");

        // The file: a required part, only in a custom game's save.
        const auto plain=encodeNativeSave(blank()),marked=encodeNativeSave(save);
        const auto at=[](const std::vector<std::uint8_t>& file,const std::string& id){return std::search(file.begin(),file.end(),id.begin(),id.end())-file.begin();};
        check(at(plain,"GAME")==std::ptrdiff_t(plain.size()),"Final Fantasy Dimensions' saves have no game part");
        const auto place=at(marked,"GAME");
        check(place<std::ptrdiff_t(marked.size())&&marked[std::size_t(place)+4]==1,"the game part is required, so an older FFSeraph refuses the save");
        const auto again=decodeNativeSave(marked);const auto summary=decodeNativeSaveSummary(marked);
        check(again.game&&again.game->id==save.game->id&&again.game->saves==2&&again.game->title==save.game->title&&again.game->version=="1.1"&&
              again.extensions.empty()&&encodeNativeSave(again)==marked,"the game part reads back");
        check(summary.game&&summary.game->id==save.game->id&&nativeSaveGameDataCompatible(summary,changed),"the save list knows the game");
        check(nativePersistentFingerprint(again)==nativePersistentFingerprint([&]{auto s=save;s.game.reset();return s;}()),"the game part is no gameplay state");

        check(ownGameTextWidth("Lamp")==40&&ownGameTextWidth("Λύχνος")==60&&ownGameTextWidth("“é”…")==40&&ownGameTextWidth("灯り")==40,"a line of a game of one's own is measured by its letters");

        check(parseGameCard(card+"own-picture=mc5_0.png\nown-picture=mon1_0.png\n").ownPictures==std::set<fs::path>{"mc5_0.png","mon1_0.png"},"the maker's pictures are listed");

        // The folder: found beside the data, exported with it.
        const auto work=fs::temp_directory_path()/("ffseraph-card-"+std::to_string(std::random_device{}()));
        const auto data=work/"library"/"data";fs::create_directories(data);
        write(data/"boot_data.dat",std::string(64,'\1'));write(data/"msg0.msd","hello");
        check(!gameCardBeside(data)&&!storyGameDataIdentity(data).game,"no card, no custom game");
        check(serializeGameDataPackage(describeGameData(data,"test")).find("game-card")==std::string::npos,"the manifest of Final Fantasy Dimensions is unchanged");
        write(work/"library"/gameCardName,card);write(work/"library"/"title.png","picture");
        check(storyGameDataIdentity(data).game->id==read.game.id,"the identity names the game");
        const auto package=work/"FFSeraph-data";
        check(exportGameData(data,package,"test").gameCard&&fs::is_regular_file(package/"title.png")&&gameCardBeside(package/"game")->game.saves==2,"the card goes to the device");
        check(verifyGameDataPackage(package).ok,"the package verifies");
        fs::remove(package/gameCardName);
        const auto missing=verifyGameDataPackage(package);
        check(!missing.ok&&missing.problems.front().find(gameCardName)!=std::string::npos,"a lost card is found, or its saves would mix with others");
        fs::remove_all(work);
        std::cout<<"game card, GAME part and save rule hold\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
