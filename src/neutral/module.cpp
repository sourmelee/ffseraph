#include "module.h"
#include "../game_card.h"
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace seraph::neutral {
namespace fs=std::filesystem;
namespace {
[[noreturn]] void refuse(const std::string& why){throw std::runtime_error(why);}
std::string value(const std::string& card,const std::string& key){
    std::istringstream in(card);std::string line;
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.rfind(key+"=",0)==0)return line.substr(key.size()+1);
    }
    return {};
}
template<class T> T readFile(const fs::path& path,std::uintmax_t limit,const std::string& missing,const std::string& large){
    std::error_code error;
    if(!fs::is_regular_file(path,error))refuse(missing);
    if(fs::file_size(path,error)>limit||error)refuse(large);
    std::ifstream in(path,std::ios::binary);
    T out((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    if(!in.good()&&!in.eof())refuse(large);
    return out;
}
}

ModuleMap loadModuleMap(const fs::path& folder,const std::string& name){
    if(!validModuleName(name))refuse("\""+name+"\" is not a name a module can give a map.");
    const auto file="maps/"+name+".map";
    const auto bytes=readFile<std::vector<std::uint8_t>>(folder/"maps"/(name+".map"),16u<<20,
        "The module has no map \""+name+"\" ("+file+").","The module's map \""+name+"\" is damaged (too large).");
    ModuleMap map;
    try{map=ModuleMap::read(bytes);}
    catch(const std::runtime_error& error){refuse("Map \""+name+"\": "+error.what());}
    std::error_code error;
    for(const auto& sheet:map.sheets)
        if(!fs::is_regular_file(folder/"tilesets"/(sheet+".png"),error))
            refuse("Map \""+name+"\" needs tilesets/"+sheet+".png, which is not in the module.");
    return map;
}

Module loadModule(const fs::path& folder){
    Module m;m.folder=folder;
    const auto name=folder.filename().u8string();
    const auto text=readFile<std::string>(folder/gameCardName,4u<<20,
        "There is no game module in "+folder.u8string()+" (no "+gameCardName+").","The module's card is damaged. Build the module again.");
    // The same card the library and the saves read, with a module's lines.
    const auto card=parseGameCard(text);
    m.ruleset=readRuleset(text);
    checkRuleset(m.ruleset);
    m.id=card.game.id;m.title=card.game.title;m.version=card.game.version;m.saves=card.game.saves;m.author=card.author;
    m.module=value(text,"module");m.local=value(text,"local")=="1";
    if(m.module.empty()||m.id!="module-"+m.module)refuse("The module's card is damaged. Build the module again.");
    // Rule 2: a module lies in modules/ID/.
    if(folder.has_parent_path()&&folder.parent_path().filename()=="modules"&&name!=m.module)
        refuse("The module \""+m.module+"\" must lie in a folder of its own name, not in \""+name+"\".");
    const auto bytes=readFile<std::vector<std::uint8_t>>(folder/moduleTablesName,64u<<20,
        "The module \""+m.title+"\" has no tables ("+moduleTablesName+").","The module's tables are damaged (too large).");
    m.tables=Tables::read(bytes);
    if(const auto* characters=m.tables.find("characters"))
        for(const auto row:m.ruleset.startParty)
            if(std::size_t(row)>=characters->rows)refuse("The module begins with character "+std::to_string(row)+", who is not in its tables.");
    m.startMap=value(text,"start.map");
    if(!m.startMap.empty())m.start=loadModuleMap(folder,m.startMap);
    return m;
}

std::string describe(const Module& m){
    std::ostringstream out;
    out<<"Module: "<<m.title<<" ("<<m.module<<"), version "<<m.version<<(m.local?", local":"")<<'\n';
    out<<"Rules: "<<m.ruleset.name<<"; "<<m.ruleset.active<<" fight, "<<m.ruleset.reserve<<" in reserve, "<<m.ruleset.parties
       <<(m.ruleset.parties==1?" party":" parties")<<'\n';
    for(const auto& slot:slots()){
        const auto chosen=m.ruleset.of(slot.name);
        if(chosen.empty())continue;
        out<<slot.name<<':';
        for(const auto name:chosen)out<<' '<<name<<(findProvider(slot.name,name)->built?"":" (planned)");
        out<<'\n';
    }
    out<<"Tables:";
    for(const auto& t:m.tables.all())out<<' '<<t.name<<' '<<t.rows<<" rows, "<<t.columns.size()<<" columns;";
    out<<'\n';
    if(m.start){
        std::size_t blocked=0;
        for(const auto mark:m.start->levels[0].walls)blocked+=mark==ModuleMap::wallBlocked;
        out<<"Begins on: "<<m.startMap<<", "<<m.start->width<<" x "<<m.start->height<<" squares, "<<m.start->sheets.size()
           <<(m.start->sheets.size()==1?" sheet, ":" sheets, ")<<blocked<<" blocked, start "<<m.start->startX<<','<<m.start->startY<<'\n';
    }
    if(!m.ruleset.cheats.empty()){
        out<<"Cheats:";
        for(const auto& cheat:m.ruleset.cheats)out<<' '<<cheat;
        out<<'\n';
    }
    const auto missing=notBuilt(m.ruleset);
    if(!missing.empty())out<<"This FFSeraph reads the module and walks its first map (--module FOLDER), but cannot play it yet: "<<missing.size()<<" of its providers are planned.\n";
    return out.str();
}
}
