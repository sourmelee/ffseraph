#pragma once
// A game module as FFSeraph reads it (docs/MODULES.md, rules 2 and 7): its own
// folder with the card (ffseraph-game.txt) and the packed tables
// (tables.ffmd). Maps, scenes, pictures and sounds lie beside them under the
// module's own names and are read when they are needed.
#include "core/map.h"
#include "core/ruleset.h"
#include "core/tables.h"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace seraph::neutral {
inline constexpr char moduleTablesName[]="tables.ffmd";
struct Module {
    std::filesystem::path folder;
    std::string id;      // the card's id: names the save folder and the saves
    std::string module;  // the module's own id: the name of its folder
    std::string title,author,version;
    std::uint32_t saves=1;
    bool local=false;    // built from the owner's own files: never given on
    Ruleset ruleset;
    Tables tables;
    std::string startMap;          // the map a new game begins on (maps/NAME.map), if the module names one
    std::optional<ModuleMap> start; // read and checked, with its sheets found in tilesets/
};
// A map of the module by name. Throws by name when it is not there, is damaged, or names a sheet that is not in tilesets/.
ModuleMap loadModuleMap(const std::filesystem::path& moduleFolder,const std::string& name);
// Throws std::runtime_error with a sentence for the player: no card, a card
// this FFSeraph cannot take, rules that do not fit together, damaged tables.
Module loadModule(const std::filesystem::path& folder);
// What a loaded module is, in lines of text.
std::string describe(const Module&);
}
