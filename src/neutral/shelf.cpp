#include "shelf.h"
#include "module.h"
#include "../game_card.h"
#include <algorithm>
#include <exception>
#include <system_error>

namespace seraph::neutral {
namespace fs=std::filesystem;
std::vector<ShelfEntry> readShelf(const fs::path& modules){
    std::vector<ShelfEntry> shelf;
    std::error_code error;
    fs::directory_iterator each(modules,error);
    for(const fs::directory_iterator end;!error&&each!=end;each.increment(error)){
        std::error_code quiet;
        if(!each->is_directory(quiet))continue;
        ShelfEntry entry;
        entry.folder=each->path();
        entry.name=entry.folder.filename().u8string();
        if(entry.name.empty()||entry.name[0]=='_'||entry.name[0]=='.')continue;
        const auto holds=[&](const char* file){std::error_code none;return fs::is_regular_file(entry.folder/file,none);};
        const bool card=holds(gameCardName),written=holds("module.json");
        if(!card&&!written&&!holds(moduleTablesName))continue;
        entry.title=entry.name;
        if(!card){
            entry.wrong=std::string("It has no ")+gameCardName+", the card FFSeraph reads. "+
                (written?"Its builder was older than the card. Build the module again.":"Build the module again.");
        }else try{
            const auto module=loadModule(entry.folder);
            entry.title=module.title;
            entry.about.push_back("Rules: "+module.ruleset.name);
            entry.about.push_back(module.startMap.empty()?std::string("It names no map to begin on"):"Begins on: "+module.startMap);
            if(const auto missing=notBuilt(module.ruleset).size())
                entry.about.push_back(std::to_string(missing)+" parts of its rules are not written yet");
            if(module.startMap.empty())entry.wrong="It names no map to begin on, so there is nothing to walk yet.";
        }catch(const std::exception& failure){entry.wrong=failure.what();}
        shelf.push_back(std::move(entry));
    }
    std::sort(shelf.begin(),shelf.end(),[](const ShelfEntry& a,const ShelfEntry& b){return a.name<b.name;});
    return shelf;
}
}
