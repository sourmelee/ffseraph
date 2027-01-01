#pragma once
// What a module brings of a story that runs on the event machine this
// program shares with Final Fantasy Dimensions (docs/MODULES.md, "The story
// on the shared event machine"): the files of its folder story/, found
// through its table `story` (FFSentinel docs/modules/format.md). The table
// says what a file is by a word, a number and a variant; no name of a file
// is made up here.
#include "core/tables.h"
#include "../image_assets.h"
#include "../seraph.h"
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace seraph::neutral {
class StoryFiles {
public:
    static bool in(const Tables& tables) {return tables.find("story")!=nullptr;}
    // Throws with a sentence for the player when the table is not as the format says.
    StoryFiles(std::filesystem::path moduleFolder,const Tables&);
    bool has(std::string_view what,int number=0,int variant=0) const;
    // The bytes of a file. Throws by what it is when the module has none.
    std::shared_ptr<const Bytes> bytes(std::string_view what,int number=0,int variant=0) const;
    std::filesystem::path path(std::string_view what,int number,int variant) const; // empty: there is none
    // A picture, called as the shared field asks for it; without one of that
    // variant the variant 0 is taken where the game does so.
    FieldImage picture(const std::string& what,int number,int variant,bool mayBeMissing) const;
    // A list of words of the file `system`: for each entry `fields` texts, in the language that is asked for.
    std::vector<std::vector<std::string>> words(unsigned header,int fields,int language) const;
private:
    std::filesystem::path folder_;
    std::map<std::tuple<std::string,int,int>,std::string,std::less<>> files_;
};
}
