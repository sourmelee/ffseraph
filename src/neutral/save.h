#pragma once
// Saved games of a module (docs/MODULES.md, rule 6): what the neutral core
// keeps of a game, in a file of its own kind. It is not a save of Final
// Fantasy Dimensions (*.ffsave), and neither loads as the other.
//
// Values, places of equipment and tables are written by name, so a save goes
// on when a later FFSeraph brings another value or orders them differently:
// what the file does not know begins as the module's record has it. A module
// whose maker raised `saves` does not take the older ones.
//
//   0   "FFMS", version (u16), number of chunks (u16), size of the file
//       (u32), CRC-32 of everything behind these sixteen bytes
//   ..  a chunk: four letters, flags (u32; 1: who does not know it must not
//       load the file), size (u32), its bytes. All little-endian; a text is
//       its length (u16) and UTF-8.
//
//   GAME  the module: id, `saves`, ruleset; title and version to be shown
//   META  when (Unix seconds), seconds played, FFSeraph's version
//   CARD  what a list of saves shows: the leader, the party, the place
//   SPOT  the map by name, the square, the way one looks, and the squares
//         one can come back to
//   LEVL  (only when one of them is not on the first level of its map) with a
//         version (u16) first: the level of each, a byte
//   RULE  the names of the values and of the places of equipment, and
//         whether levels were at work
//   CHAR  every character
//   GAMS  the party, who is known, the bag, the gil, the choices, the throws
//   and, where the rules have any of it, each with a version (u16) first:
//   STON  the stones in the sockets, and the stock
//   JOBS  jobs, their levels, what is learned for good, what is set in cells (since its version 2)
//   HELD  spells held by number, where they stand, what the player has set
//   GRDN  guardians, and with whom they go
//   LIMT  limit breaks: what is known, the level chosen, the gauge
//   TRNC  the gauge of Trance, where there are no limit breaks
//   LRND  what is learned from what is worn, and what of it is set
//   CHST  the chests that are opened, by their marks
//   MADE  the cards, what the player knows how to make, the shops visited
//   BTLS  what battles leave behind, and who stands in the back row
//   STRY  how far the story has come: its number, its marks, its countdown
//   RIDE  what one rides, sails and flies, and where it waits
//   TALE  names the player gave, and what a story on the shared event machine
//         keeps in its own form (story_field.h)
//   PRTS  the parties and the bags that wait, and what everybody knows who carries a bag
#include "core/whereabouts.h"
#include "module.h"
#include "rules.h"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace seraph::neutral {
inline constexpr std::uint16_t savedGameFormat=1;
inline constexpr const char* savedGameExtension=".ffmsave";
inline constexpr std::size_t savedGameMostBytes=4*1024*1024;
inline constexpr int savedGameSlots=30; // as many as Dimensions has

bool operator==(const Whereabouts&,const Whereabouts&);
// All of a game that goes on when it is loaded.
struct Played {
    Game game;
    Whereabouts spot;
    std::uint32_t seconds=0;
    std::string place; // what the place is called, for the list of saves alone
};
// What a list of saves shows. It is read without the module's rules.
struct SaveCard {
    std::string title,leader;
    std::string place;        // what it is called; empty: it has no name
    int level=0;              // 0: the rules give none
    std::vector<int> party;   // rows of `characters`
    std::vector<int> jobs;    // of the same, -1 none: their pictures go by it
    std::uint64_t savedAt=0;  // Unix seconds
    std::uint32_t seconds=0;
    bool assisted=false;      // true if boosts/gifts were used on this save (ASST chunk)
};

std::vector<std::uint8_t> encodeSave(const Module&,const Rules&,const Played&,std::uint64_t savedAt);
// Throws std::runtime_error with a sentence for the player: another kind of
// file, damage, another module, saves the module no longer takes, a newer
// FFSeraph's file, or something in it that these tables do not have.
Played decodeSave(const Module&,const Rules&,const std::vector<std::uint8_t>&);
SaveCard decodeSaveCard(const Module&,const std::vector<std::uint8_t>&);
// Whether two games are the same in everything that is saved.
bool sameGame(const Game&,const Game&);

// The places for saved games, as the menu's page `save` uses them.
class Saves {
public:
    struct Slot {
        bool there=false;
        std::optional<SaveCard> card; // empty with `there`: the file does not load, `problem` says why
        std::string problem;
    };
    virtual ~Saves()=default;
    virtual std::vector<Slot> slots()=0;
    // Empty when it is done, else a sentence for the player; then nothing has changed.
    virtual std::string save(std::size_t slot,const Rules&,const Game&)=0;
    virtual std::string load(std::size_t slot,const Rules&,Game&)=0;
    virtual std::string erase(std::size_t slot)=0;
};
// A folder of files, one a slot (save-01.ffmsave ...). A file is replaced as a
// whole and the one before it is kept as .bak, which stands in for a file that
// is missing or damaged (file_replace.h). The folder is made with the first save.
class SaveFolder final:public Saves {
public:
    // The module must outlive the folder. `where` says where the party stands
    // and how long it has been played; `loaded` hears of it when a game goes on.
    struct Now {Whereabouts spot;std::uint32_t seconds=0;std::string place;};
    SaveFolder(const Module&,std::filesystem::path folder,std::function<Now()> where,std::function<void(const Now&)> loaded,
               std::function<std::uint64_t()> clock={});
    std::vector<Slot> slots() override;
    std::string save(std::size_t slot,const Rules&,const Game&) override;
    std::string load(std::size_t slot,const Rules&,Game&) override;
    std::string erase(std::size_t slot) override;
    std::filesystem::path file(std::size_t slot) const;
    // Quick Save and Auto-Save (map-entry recovery) live beside manual slots 1..30 without colliding with them.
    std::filesystem::path quickFile() const {return folder_/("quick"+std::string(savedGameExtension));}
    std::filesystem::path recoveryFile() const {return folder_/("recovery"+std::string(savedGameExtension));}
    Slot specialSlot(const std::filesystem::path&) const;
    Slot quickSlot() const {return specialSlot(quickFile());}
    Slot recoverySlot() const {return specialSlot(recoveryFile());}
    std::string saveTo(const std::filesystem::path&,const Rules&,const Game&);
    std::string loadFrom(const std::filesystem::path&,const Rules&,Game&);
    std::string saveQuick(const Rules& rules,const Game& game){return saveTo(quickFile(),rules,game);}
    std::string loadQuick(const Rules& rules,Game& game){return loadFrom(quickFile(),rules,game);}
    std::string saveRecovery(const Rules& rules,const Game& game){return saveTo(recoveryFile(),rules,game);}
    std::string loadRecovery(const Rules& rules,Game& game){return loadFrom(recoveryFile(),rules,game);}
    // Path of the most recently saved file across slots 1..30, quick, and recovery (for Resume on launch).
    std::optional<std::filesystem::path> newestFile() const;
private:
    const Module& module_;
    std::filesystem::path folder_;
    std::function<Now()> where_;
    std::function<void(const Now&)> loaded_;
    std::function<std::uint64_t()> clock_;
};
}
