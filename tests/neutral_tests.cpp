// Game modules (docs/MODULES.md): the neutral core's readers and the rules of
// a ruleset. The module read here is made up (FFSentinel docs/modules/example,
// packed by its tools/module_check.py); no game's content is in it.
#include "game_card.h"
#include "neutral/command_line.h"
#include "neutral/module.h"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using namespace seraph;
using namespace seraph::neutral;
namespace fs=std::filesystem;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::vector<std::uint8_t> bytes(const fs::path& path){
    std::ifstream in(path,std::ios::binary);
    check(bool(in),"the fixture "+path.string()+" is not there");
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
}
std::string text(const fs::path& path){const auto b=bytes(path);return std::string(b.begin(),b.end());}
void write(const fs::path& path,const std::string& s){std::ofstream(path,std::ios::binary)<<s;}
void write(const fs::path& path,const std::vector<std::uint8_t>& b){
    std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));
}
template<class F> std::string refusal(F&& f){
    try{f();}catch(const std::exception& e){return e.what();}
    return {};
}
bool has(const std::string& sentence,const std::string& part){return sentence.find(part)!=std::string::npos;}
std::string swapped(std::string s,const std::string& from,const std::string& to){
    const auto at=s.find(from);check(at!=std::string::npos,"the card has no "+from);
    return s.replace(at,from.size(),to);
}
std::string without(std::string s,const std::string& line){return swapped(std::move(s),line+"\n","");}
}

int main(int argc,char** argv){
    try{
        check(argc==2,"usage: seraph_neutral_tests FIXTURE_FOLDER");
        const fs::path fixture=argv[1];
        const auto packed=bytes(fixture/moduleTablesName);
        const auto card=text(fixture/gameCardName);

        // --- The packed tables come back as they were written.
        const auto tables=Tables::read(packed);
        check(tables.all().size()==3&&tables.all()[0].name=="characters"&&tables.all()[1].name=="items"&&tables.all()[2].name=="shops",
            "three tables in the order of their names");
        const auto& items=tables.table("items");
        check(items.rows==3&&items.column("name",ColumnKind::text).text(1)=="Test Blade"&&items.column("kind",ColumnKind::u8).number(2)==2&&
              items.column("price",ColumnKind::u32).number(2)==600,"plain columns");
        const auto& characters=tables.table("characters");
        const auto& weapon=characters.column("weapon",ColumnKind::ref);
        check(characters.rows==3&&weapon.number(0)==1&&weapon.number(1)==noRow&&weapon.target==1,"a ref names a row of another table, or none");
        const auto& carries=characters.column("carries",ColumnKind::list);
        check(carries.element==ColumnKind::ref&&carries.listSize(0)==3&&carries.listValue(0,2)==2&&carries.listSize(1)==0&&carries.listSize(2)==1,
            "a list of refs");
        const auto& curve=characters.column("curve",ColumnKind::list);
        check(curve.element==ColumnKind::i16&&curve.listValue(0,1)==-3&&curve.listSize(2)==0,"a list of numbers, with a negative one");
        check(tables.table("shops").column("percent",ColumnKind::i16).number(0)==100,"the third table");
        check(tables.find("nothing")==nullptr&&has(refusal([&]{tables.table("nothing");}),"no table \"nothing\""),"a missing table is named");
        check(has(refusal([&]{items.column("weight",ColumnKind::u8);}),"\"items\" has no column \"weight\""),"a missing column is named");
        check(has(refusal([&]{items.column("price",ColumnKind::u8);}),"holds u32, not u8"),"another kind of column is named");

        // --- Damage is refused or read as something else; it never faults.
        std::size_t refused=0;
        for(std::size_t at=0;at<packed.size();++at)for(const std::uint8_t flip:{0x01,0x80,0xFF}){
            auto bad=packed;bad[at]^=flip;
            try{Tables::read(bad);}catch(const std::runtime_error& e){
                check(has(e.what(),"The module's tables are damaged"),"damage has its own sentence");++refused;
            }
        }
        check(refused>packed.size(),"most damage is noticed");
        for(std::size_t size=0;size<packed.size();++size)
            check(!refusal([&]{Tables::read(std::vector<std::uint8_t>(packed.begin(),packed.begin()+std::ptrdiff_t(size)));}).empty(),"a cut-off file is refused");
        {auto longer=packed;longer.push_back(0);check(!refusal([&]{Tables::read(longer);}).empty(),"bytes after the end are refused");}

        // --- The list of slots, doors and providers.
        check(slots().size()==10&&doors().size()==14&&cheats().size()==2,"ten slots, fourteen doors, two cheats");
        for(const auto& p:providers()){
            check(findProvider(p.slot,p.name)==&p,"a provider is listed once");
            bool slot=false;
            for(const auto& s:slots())slot=slot||s.name==p.slot;
            check(slot,"a provider fills a slot that is listed");
            for(const auto& list:{doorList(p.offers),doorList(p.needs)})for(const auto door:list){
                bool known=false;
                for(const auto d:doors())known=known||d==door;
                check(known,"a provider names doors that are listed");
            }
        }
        check(has(listProviders(),"provider abilities ff7-materia offers [materia spells commands] needs [sockets mp] scale ff7 planned\n"),"the list as text");

        // --- A ruleset: the card's lines, and what makes one wrong.
        const auto rules=readRuleset(card);
        check(rules.name=="example"&&rules.active==3&&rules.reserve==6&&rules.parties==1&&rules.cheats.size()==2&&
              rules.startParty==std::vector<int>({0,1})&&rules.of("menus").size()==10&&rules.of("menus")[2]=="materia"&&
              rules.of("resources").size()==2&&rules.offers("sockets")&&!rules.offers("junction"),"the card's lines of a module");
        checkRuleset(rules);
        const auto wrong=[&](const std::string& changed){return refusal([&]{checkRuleset(readRuleset(changed));});};
        check(has(wrong(swapped(card,"slot.equipment=ff7-equipment","slot.equipment=ff8-weapons")),"\"ff7-materia\" needs \"sockets\""),
            "a need that nothing offers names both");
        check(has(wrong(without(card,"slot.resources=mp")),"needs \"mp\""),"so does a resource that is not there");
        check(has(wrong(swapped(card,"slot.turns=ff7-atb","slot.turns=ff8-atb")),"mix the scales of ff7 and ff8"),"two scales are refused");
        check(has(wrong(swapped(card,"slot.menus=limit","slot.menus=junction")),"\"junction\" needs \"junction\""),
            "a page of the menu needs its system");
        check(has(wrong(without(card,"slot.battle=ff7-battle")),"leave the slot battle empty"),"an empty slot is named");
        check(has(wrong(card+"slot.battle=ff8-battle\n"),"takes one provider"),"a slot for one takes one");
        check(has(wrong(card+"slot.menus=save\n"),"twice"),"a provider is named once");
        check(has(wrong(swapped(card,"slot.turns=ff7-atb","slot.turns=made-up")),"\"made-up\" in the slot turns"),"an unknown provider is named");
        check(has(wrong(card+"slot.weather=rain\n"),"does not know (weather)"),"an unknown slot is named");
        check(has(wrong(swapped(card,"party=3 6 1","party=0 6 1")),"party"),"a party of nobody is refused");
        check(has(wrong(swapped(card,"cheat=party","cheat=godmode")),"(godmode)"),"an unknown cheat is named");
        check(has(wrong(swapped(card,"start.party=0 1","start.party=0 1 2 0 1 2 0 1 2 0")),"more characters"),"more characters than the party holds");
        for(const auto& bad:{swapped(card,"party=3 6 1","party=3 6"),swapped(card,"party=3 6 1","party=3 x 1"),swapped(card,"party=3 6 1","party=3 6 1 "),
                without(card,"party=3 6 1"),swapped(card,"slot.look=ffseraph","slot.look="),card+"start.party=1\n",card+"party=3 6 1\n"})
            check(has(wrong(bad),"card is damaged"),"a damaged line of the card is refused");
        check(has(wrong(without(card,"content=module/1")),"not the card of a game module"),"another game's card is no module");

        // --- The card's switch: other rules pass only on the card of a module.
        const auto read=parseGameCard(card);
        check(read.game.id=="module-example"&&read.game.ruleset=="example"&&read.game.title=="Example room","the card of a module is taken");
        check(has(refusal([&]{parseGameCard(without(card,"content=module/1"));}),"other rules (example)"),"other rules without a module are refused as before");
        check(has(refusal([&]{parseGameCard(swapped(card,"content=module/1","content=module/2"));}),"other rules (example)"),"a later format is not taken");
        check(has(refusal([&]{parseGameCard(swapped(card,"base=ffd","base=ff7"));}),"another game (ff7)"),"the base stays Final Fantasy Dimensions");

        // --- A module from its folder.
        const auto module=loadModule(fixture);
        check(module.module=="example"&&module.id=="module-example"&&module.title=="Example room"&&module.author=="FFSentinel"&&
              module.version=="1"&&module.saves==1&&!module.local&&module.tables.all().size()==3,"a module is read");
        const auto said=describe(module);
        check(has(said,"Module: Example room (example), version 1\n")&&has(said,"Rules: example; 3 fight, 6 in reserve, 1 party\n")&&
              has(said,"abilities: ff7-materia (planned)\n")&&has(said,"Tables: characters 3 rows, 5 columns; items 3 rows, 3 columns; shops 1 rows, 3 columns;\n")&&
              has(said,"Cheats: everything party\n")&&has(said,"cannot play it yet"),"what a module is, in words");
        const auto root=fs::temp_directory_path()/"seraph-neutral-tests";
        fs::remove_all(root);
        const auto make=[&](const std::string& name,const std::string& cardText,const std::vector<std::uint8_t>* tableBytes){
            const auto folder=root/name;fs::create_directories(folder);
            if(!cardText.empty())write(folder/gameCardName,cardText);
            if(tableBytes)write(folder/moduleTablesName,*tableBytes);
            return folder;
        };
        check(has(refusal([&]{loadModule(make("empty","",nullptr));}),"There is no game module in"),"a folder without a card is no module");
        check(has(refusal([&]{loadModule(make("no-tables",card,nullptr));}),"has no tables"),"a module without tables is refused");
        {auto bad=packed;bad[0]='X';check(has(refusal([&]{loadModule(make("bad-tables",card,&bad));}),"tables are damaged"),"damaged tables are refused");}
        check(has(refusal([&]{loadModule(make("rules",swapped(card,"slot.turns=ff7-atb","slot.turns=ff8-atb"),&packed));}),"mix the scales"),
            "rules that do not fit are refused before the tables are read");
        check(has(refusal([&]{loadModule(make("member",swapped(card,"start.party=0 1","start.party=0 7"),&packed));}),"character 7"),
            "a character who is not in the tables is named");
        check(has(refusal([&]{loadModule(make("id",swapped(card,"module=example","module=another"),&packed));}),"card is damaged"),
            "the card's id and the module's id belong together");
        check(has(refusal([&]{loadModule(make("modules/other",card,&packed));}),"must lie in a folder of its own name"),"modules/ID/ is named as the module");
        check(loadModule(make("modules/example",card,&packed)).title=="Example room","and is read from there");
        fs::remove_all(root);

        // --- The command line.
        const auto run=[&](std::vector<std::string> words){
            std::vector<char*> args;
            for(auto& word:words)args.push_back(word.data());
            return commandLine(int(args.size()),args.data());
        };
        const auto fixtureText=fixture.u8string();
        check(!run({"game"})&&!run({"game","data"})&&!run({"game","--version"}),"other arguments are not the neutral core's");
        check(run({"game","--list-providers"})==0&&run({"game","--check-module",fixtureText})==0&&
              run({"game","--check-module",(fixture/"nothing").u8string()})==1,"its own are answered");
        std::cout<<"neutral core: tables, ruleset, card and module read; "<<refused<<" damaged tables refused\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAILED: "<<error.what()<<'\n';
        return 1;
    }
}
