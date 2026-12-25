#pragma once
// The card of a custom game (docs/GAME_LIBRARY.md): a small text file beside
// the game's data folder, as the music loop table is. The launcher writes it
// from game.json in the game's .ffgame file. Final Fantasy Dimensions has none.
//
//   FFSeraph game card 1
//   id=3f0c...            names the save folder and the saves
//   saves=1               the maker raises it when old saves cannot go on
//   title=...  author=...  version=...
//   base=ffd  ruleset=ffd  the game's files and rules it stands on
//   needs=...             a feature the player must have, one per line
//   title-picture=...     a PNG beside the card, else the title is written
//   own-picture=...       a picture of the data folder that is the maker's
#include "native_save.h"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <set>
#include <string>

namespace seraph {
inline constexpr char gameCardName[]="ffseraph-game.txt";
struct GameCard {
    NativeSaveGame game; // what saves record: id, saves, ruleset, title, version
    std::string author,base="ffd",titlePicture;
    std::set<std::filesystem::path> ownPictures; // the maker's: a Mobile texture never covers them
};
// Throws with a sentence for the player: a damaged card, or one that asks
// for something this build does not have.
GameCard parseGameCard(const std::string&);
std::optional<GameCard> gameCardBeside(const std::filesystem::path& dataFolder);
bool validGameId(const std::string&);
}
