#pragma once
// The modules beside the program (docs/MODULES.md, rule 2: modules/ID/): what
// a player can choose from when the program is started without arguments.
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace seraph::neutral {
struct ShelfEntry {
    std::filesystem::path folder;
    std::string name;               // the folder's
    std::string title;              // the module's, or the folder's name where the module cannot be read
    std::vector<std::string> about; // what is known of it, a line each
    std::string wrong;              // why it cannot be opened, a sentence for the player; empty: it can
};
// Every folder of `modules` that holds a module or was meant to (its card, its
// tables or module.json is there), in the order of the folders' names. Never
// throws: a folder that cannot be read is an entry that says why. Folders whose
// name begins with '_' or '.' are left out, and so is a folder with none of the
// three.
std::vector<ShelfEntry> readShelf(const std::filesystem::path& modules);
}
