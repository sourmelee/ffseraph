// The providers of the Pixel Remasters (src/neutral/providers/ff4-pixel-*)
// against the reference rules of FFSentinel, tools/pr_module_vectors.py: each
// line is a rule, what goes in, "=", what must come out.
//
//   seraph_neutral_pixel_tests FIXTURE_FOLDER VECTORS          the example with made-up tables, and what is refused
//   seraph_neutral_pixel_tests --vectors MODULE_FOLDER VECTORS  any module (the owner's built one, on his machine)
#include "neutral/module.h"
#include "neutral/rules.h"
#include <array>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace seraph::neutral;
namespace {
void check(bool ok,const std::string& what){if(!ok)throw std::runtime_error(what);}
std::string text(const std::string& path){
    std::ifstream in(path,std::ios::binary);
    check(bool(in),"cannot read "+path);
    return {std::istreambuf_iterator<char>(in),{}};
}
template<class F> std::string refusal(F&& f){
    try{f();}catch(const std::exception& e){return e.what();}
    return {};
}
std::map<std::string,int> equalToVectors(const Rules& rules,const std::string& lines){
    static const std::array<const char*,7> grown{"strength","vitality","agility","intelligence","spirit","hp","mp"};
    static const std::array<const char*,9> brought{"attack","blows","accuracy","defence","dodges","evasion","magic_defence","guards","magic_evasion"};
    const auto& values=rules.values();
    const auto at=[&](const char* name){const int v=values.find(name);check(v>=0,std::string("the rules bring no value ")+name);return std::size_t(v);};
    const auto *levels=rules.levels();const auto* equipment=rules.equipment();
    check(levels&&equipment,"the rules lack the door levels or equipment");
    std::map<std::string,int> equal;
    std::istringstream in(lines);
    for(std::string line;std::getline(in,line);){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream words(line);
        std::string provider,rule,word;
        words>>provider>>rule;
        std::vector<long long> given,wanted,got;
        for(bool after=false;words>>word;){if(word=="=")after=true;else(after?wanted:given).push_back(std::stoll(word));}
        const auto g=[&](std::size_t i){check(i<given.size(),"a vector is too short: "+line);return int(given[i]);};
        const std::string which=provider+" "+rule;
        if(which=="ff4-pixel-levels start"){
            const auto c=rules.begin(g(0));
            got={c.level,c.experience};
            for(const char* name:grown)got.push_back(c.own[at(name)]);
            check(c.hp==c.own[at("hp")]&&c.mp==c.own[at("mp")],"a character does not join with full HP and MP: "+line);
        }else if(which=="ff4-pixel-levels experience")got={levels->experience(g(0),g(1))};
        else if(which=="ff4-pixel-levels level")got={levels->levelAt(g(0),std::uint32_t(given.at(1)))};
        else if(which=="ff4-pixel-levels after")got={levels->after(g(0),int(at(grown.at(std::size_t(g(1))))),g(2),g(3),g(4))};
        else if(which=="ff4-pixel-equipment start"){const auto c=rules.begin(g(0));got.assign(c.worn.begin(),c.worn.end());}
        else if(which=="ff4-pixel-equipment wears"){
            const auto place=std::size_t(g(1));
            for(std::size_t row=0;row<equipment->count(place);++row)if(equipment->mayWear(g(0),place,int(row)))got.push_back(int(row));
        }else if(which=="ff4-pixel-equipment worth"){
            auto c=rules.blank();
            c.row=g(0);c.level=g(1);
            for(std::size_t i=0;i<grown.size();++i)c.own[at(grown[i])]=g(2+i);
            for(std::size_t i=0;i<5;++i)c.worn.at(i)=g(9+i);
            const auto w=rules.worth(c);
            for(const char* name:grown)got.push_back(w.values[at(name)]);
            for(const char* name:brought)got.push_back(w.values[at(name)]);
        }else if(which=="ff4-pixel-magic commands"){
            const auto w=rules.worth(rules.begin(g(0)));
            for(const auto& command:w.abilities.menu)if(command)got.push_back(command->number);
        }else if(which=="ff4-pixel-magic knows"){
            auto c=rules.begin(g(0));
            c.level=g(1);
            const auto w=rules.worth(c);
            for(const auto& list:w.abilities.lists){
                got.push_back((long long)list.places.size());
                for(const auto& spell:list.places){check(bool(spell),"a hole in a list of spells");got.push_back(spell->number);got.push_back(spell->cost);}
            }
        }else check(false,"a rule these tests do not know: "+which);
        if(got!=wanted){
            std::string said="not what the reference rule gives: "+line+"\n  here:";
            for(const auto v:got)said+=" "+std::to_string(v);
            throw std::runtime_error(said);
        }
        ++equal[which];
    }
    return equal;
}
}

int main(int argc,char** argv){
    try{
        const bool any=argc==4&&std::string(argv[1])=="--vectors";
        check(any||argc==3,"usage: seraph_neutral_pixel_tests FIXTURE_FOLDER VECTORS   or   --vectors MODULE_FOLDER VECTORS");
        const auto module=loadModule(argv[any?2:1]);
        const Rules rules(module.ruleset,module.tables);
        const auto equal=equalToVectors(rules,text(argv[any?3:2]));
        for(const auto& [rule,cases]:equal)std::cout<<rule<<": "<<cases<<" cases equal\n";
        if(any)return 0;
        for(const char* rule:{"ff4-pixel-levels start","ff4-pixel-levels experience","ff4-pixel-levels level","ff4-pixel-levels after","ff4-pixel-equipment start",
                              "ff4-pixel-equipment wears","ff4-pixel-equipment worth","ff4-pixel-magic commands","ff4-pixel-magic knows"})
            check(equal.count(rule)==1,std::string("no vectors for ")+rule);
        // A new game: the party of the card, everybody as recorded, and the cheats' everything can be worn and taken off again.
        auto game=rules.newGame();
        check(game.characters.size()==4&&game.party.size()==3&&game.party[2]==2,"the party of the example is not the card's");
        rules.everything(game);
        int worn=0;
        for(int who=0;who<4;++who)for(std::size_t place=0;place<rules.equipment()->places().size();++place)
            for(std::size_t row=0;row<rules.equipment()->count(place);++row)if(rules.equipment()->mayWear(who,place,int(row))){
                check(rules.wear(game,who,place,int(row)).empty(),"something that may be worn was refused");
                check(rules.wear(game,who,place,-1).empty(),"it could not be taken off");
                ++worn;
            }
        check(worn>20,"too little to wear in the example");
        check(!rules.equipment()->mayWear(0,0,0)&&!rules.equipment()->mayWear(0,0,1)&&!rules.equipment()->mayWear(9,0,2),"nothing, an empty hand or somebody who is not there may be worn");
        // A row that is not there is refused in words.
        auto broken=module.tables;
        for(const auto& table:broken.all())if(table.name=="characters")const_cast<Column*>(table.find("status"))->numbers[0]=200;
        check(refusal([&]{Rules r(module.ruleset,broken);}).find("character_status")!=std::string::npos,"a character without a record was not refused by name");
        std::cout<<"the providers of the Pixel Remasters are what their reference rules say\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
