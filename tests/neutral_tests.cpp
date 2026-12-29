// Game modules (docs/MODULES.md): the neutral core's readers and the rules of
// a ruleset. The module read here is made up (FFSentinel docs/modules/example,
// packed by its tools/module_check.py); no game's content is in it.
#include "game_card.h"
#include "neutral/command_line.h"
#include "neutral/field_map.h"
#include "neutral/walk.h"
#include "neutral/module.h"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <array>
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
        check(tables.all().size()==4&&tables.all()[0].name=="characters"&&tables.all()[1].name=="figures"&&tables.all()[2].name=="items"&&tables.all()[3].name=="shops",
            "four tables in the order of their names");
        const auto& items=tables.table("items");
        check(items.rows==3&&items.column("name",ColumnKind::text).text(1)=="Test Blade"&&items.column("kind",ColumnKind::u8).number(2)==2&&
              items.column("price",ColumnKind::u32).number(2)==600,"plain columns");
        const auto& characters=tables.table("characters");
        const auto& weapon=characters.column("weapon",ColumnKind::ref);
        check(characters.rows==3&&weapon.number(0)==1&&weapon.number(1)==noRow&&weapon.target==2,"a ref names a row of another table, or none");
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

        // --- A map of the module: read as written, and walked by the field's own rule.
        const auto packedMap=bytes(fixture/"maps"/"room.map");
        const auto room=ModuleMap::read(packedMap);
        check(room.width==8&&room.height==6&&room.dots==32&&room.sheets==std::vector<std::string>({"room-1"})&&room.layers.size()==2&&
              room.under==1&&room.startX==1&&room.startY==3&&room.facing==3,"the room as it was written");
        check(room.blocked(0,0)&&!room.blocked(1,1)&&room.blocked(2,2)&&room.blocked(4,4)&&room.blocked(-1,3)&&room.blocked(8,3)&&
              room.layers[0][1*8+1]==1&&room.layers[1][1*8+3]==7&&room.layers[1][0]==0,"its walls and tiles");
        const auto field=fieldMap(room);
        check(field.map.start.width==8&&field.map.start.height==6&&field.map.start.x==1&&field.map.start.y==3&&field.map.start.direction==3&&
              field.map.start.layer==0&&field.map.overhead==0&&field.map.layers.size()==2&&field.map.images.ids[0]==0&&field.map.images.ids[1]==-1,
            "the field's own map, built from it");
        // Every free square, every direction: the field lets a figure step exactly where no wall stands.
        constexpr int stepX[]{0,0,-1,1},stepY[]{-1,1,0,0};
        int steps=0,stopped=0;
        for(int y=0;y<room.height;++y)for(int x=0;x<room.width;++x)if(!room.blocked(x,y))for(unsigned d=0;d<4;++d){
            const bool may=mayStep(field,x,y,d);
            check(may==!room.blocked(x+stepX[d],y+stepY[d]),"the field stops at walls and nowhere else");
            ++(may?steps:stopped);
        }
        check(steps>0&&stopped>0&&mayStep(field,1,3,3)&&!mayStep(field,1,3,2)&&!mayStep(field,1,1,0)&&!mayStep(field,3,2,2),"from the start: right is free, left is the wall");
        std::size_t refusedMaps=0;
        for(std::size_t at=0;at<packedMap.size();++at)for(const std::uint8_t flip:{0x01,0x80,0xFF}){
            auto bad=packedMap;bad[at]^=flip;
            try{ModuleMap::read(bad);}catch(const std::runtime_error& e){
                check(has(e.what(),"The module's map is damaged"),"a damaged map has its own sentence");++refusedMaps;
            }
        }
        check(refusedMaps>packedMap.size()/2,"much damage to a map is noticed");
        for(std::size_t size=0;size<packedMap.size();++size)
            check(!refusal([&]{ModuleMap::read(std::vector<std::uint8_t>(packedMap.begin(),packedMap.begin()+std::ptrdiff_t(size)));}).empty(),"a cut-off map is refused");
        {auto longer=packedMap;longer.push_back(0);check(!refusal([&]{ModuleMap::read(longer);}).empty(),"bytes after a map's end are refused");}
        { // A map of three sheets is read, and refused by the field by name: it loads two.
            auto three=packedMap;
            const std::string names("a\0b\0c\0\0\0",8); // three names, filled up to a multiple of 4
            three.erase(three.begin()+28,three.begin()+28+8); // "room-1" and its zeros
            three.insert(three.begin()+28,names.begin(),names.end());
            three[20]=3;
            check(ModuleMap::read(three).sheets.size()==3&&has(refusal([&]{fieldMap(ModuleMap::read(three));}),"names 3 sheets of tiles; the field holds 2"),
                "more sheets than the field holds");
        }
        check(validModuleName("md1stin")&&validModuleName("nmkin_1")&&validModuleName("guard-scorpion")&&!validModuleName("Cloud")&&
              !validModuleName("")&&!validModuleName("-a")&&!validModuleName("two words")&&!validModuleName("a/b"),"the names a module may give");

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
              module.version=="1"&&module.saves==1&&!module.local&&module.tables.all().size()==4,"a module is read");
        const auto said=describe(module);
        check(has(said,"Module: Example room (example), version 1\n")&&has(said,"Rules: example; 3 fight, 6 in reserve, 1 party\n")&&
              has(said,"abilities: ff7-materia (planned)\n")&&has(said,"Tables: characters 3 rows, 6 columns; figures 1 rows, 7 columns; items 3 rows, 3 columns; shops 1 rows, 3 columns;\n")&&
              has(said,"Begins on: room, 8 x 6 squares, 1 sheet, 27 blocked, start 1,3\n")&&
              has(said,"Cheats: everything party\n")&&has(said,"cannot play it yet"),"what a module is, in words");
        check(module.startMap=="room"&&module.start&&module.start->width==8,"its first map is read with it");
        const auto root=fs::temp_directory_path()/"seraph-neutral-tests";
        fs::remove_all(root);
        const auto make=[&](const std::string& name,const std::string& cardText,const std::vector<std::uint8_t>* tableBytes){
            const auto folder=root/name;fs::create_directories(folder);
            for(const char* part:{"maps","tilesets","figures"})fs::copy(fixture/part,folder/part,fs::copy_options::recursive);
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
        check(has(refusal([&]{loadModule(make("no-map",swapped(card,"start.map=room","start.map=cellar"),&packed));}),"has no map \"cellar\" (maps/cellar.map)"),
            "a map that is not there is named");
        check(has(refusal([&]{loadModule(make("bad-name",swapped(card,"start.map=room","start.map=../room"),&packed));}),"not a name a module can give"),
            "a map is named by a name, never by a path");
        {const auto folder=make("no-sheet",card,&packed);fs::remove(folder/"tilesets"/"room-1.png");
         check(has(refusal([&]{loadModule(folder);}),"needs tilesets/room-1.png, which is not in the module"),"a sheet that is not there is named");}
        {const auto folder=make("bad-map",card,&packed);auto bad=packedMap;bad[21]=9;write(folder/"maps"/"room.map",bad);
         check(has(refusal([&]{loadModule(folder);}),"Map \"room\": The module's map is damaged"),"a damaged map is named");}

        // --- Walking: the module's own map, sheets and figure; the field's rules.
        {
            const auto walkerFigure=figureOfCharacter(module.tables,0);
            check(walkerFigure.name=="walker"&&walkerFigure.cellWidth==32&&walkerFigure.cellHeight==48&&walkerFigure.footX==16&&walkerFigure.footY==48&&
                  walkerFigure.ticks==3&&walkerFigure.walk==std::vector<int>({1,0,2,0}),"a figure from the module's tables");
            check(walkerFigure.column(false,0)==0&&walkerFigure.column(true,0)==1&&walkerFigure.column(true,3)==0&&walkerFigure.column(true,6)==2&&
                  walkerFigure.column(true,12)==1,"which cell of its sheet a walking figure shows");
            check(has(refusal([&]{figureOfCharacter(module.tables,2);}),"Character 2 of the module has no figure"),"a character without a figure is named");
            Walker walker(module);
            check(walker.x()==1&&walker.y()==3&&walker.facing()==3&&walker.pixelX()==48&&walker.pixelY()==112&&!walker.walking(),"the walker stands on the map's start");
            // A square in six steps, by the field's own way between two squares.
            constexpr int way[]{5,10,16,21,26,32};
            for(int step=0;step<6;++step){
                walker.tick(3u);
                check(walker.pixelX()==48+way[step]&&walker.pixelY()==112&&walker.walking()==(step<5),"the way from one square to the next");
            }
            check(walker.x()==2&&walker.y()==3&&walker.steps()==1,"one square walked");
            const auto go=[&](unsigned direction,int squares){for(int i=0;i<squares*walkSteps;++i)walker.tick(direction);};
            go(2,1);check(walker.x()==1&&walker.steps()==2,"and back");
            walker.tick(2u);
            check(walker.x()==1&&walker.facing()==2&&walker.blocked()&&!walker.walking()&&walker.steps()==2,"a wall stops the figure, which turns to it");
            for(int i=0;i<40;++i)walker.tick(2u);
            check(walker.x()==1&&walker.pixelX()==48&&walker.steps()==2,"however long the key is held");
            walker.tick(std::nullopt);check(!walker.blocked()&&walker.facing()==2,"it stays turned");
            go(3,9);check(walker.x()==6&&walker.y()==3&&walker.steps()==7,"along the row to the far wall and no further");
            go(2,5);go(0,2);check(walker.x()==1&&walker.y()==1,"round the block of walls");
            go(3,2);check(walker.x()==3&&walker.y()==1&&walker.facing()==3,"under the beam");
            // The view: 640 x 384 dots; the room is smaller and stands in its middle (192, 96).
            const auto view=walker.render(640,384);
            const auto dot=[&](int x,int y){const auto* p=&view.rgba[(std::size_t(y)*640+std::size_t(x))*4];return std::array<int,4>{p[0],p[1],p[2],p[3]};};
            check(view.width==640&&view.height==384&&dot(0,0)==std::array<int,4>{0,0,0,255}&&dot(639,383)==std::array<int,4>{0,0,0,255},"black where the map ends");
            check(dot(192+32+16,96+96+16)==std::array<int,4>{70,90,120,255}&&dot(192+64+16,96+96+16)==std::array<int,4>{90,110,140,255}&&
                  dot(192+16,96+16)==std::array<int,4>{120,120,120,255},"the map's own tiles, from its own sheet");
            check(dot(192+96+16,96+44)==std::array<int,4>{180,180,200,255},"the layer over the figures hides the figure's body");
            check(dot(192+96+16,96+28)==std::array<int,4>{210,170,50,255},"and the figure stands over the layer under it");
            std::uint64_t print=1469598103934665603ull;
            for(const auto byte:view.rgba){print^=byte;print*=1099511628211ull;}
            check(print==615005371439117603ull,"the whole view, dot for dot: "+std::to_string(print));
            go(1,1);
            check(walker.y()==1&&walker.blocked(),"the wall below the beam");
            const auto small=walker.render(96,64); // a view smaller than the room follows the figure and stops at the edges
            check(small.width==96&&small.height==64,"a small view");
            auto bare=module;bare.start.reset();
            check(has(refusal([&]{Walker w(bare);}),"names no map to begin on"),"a module without a first map cannot be walked");
            const auto noFigure=make("no-figure",card,&packed);fs::remove(noFigure/"figures"/"walker.png");
            check(has(refusal([&]{Walker w(loadModule(noFigure));}),"has no figures/walker.png"),"a figure's sheet that is not there is named");
            const auto badSheet=make("bad-sheet",card,&packed);write(badSheet/"tilesets"/"room-1.png",std::string("not a picture"));
            check(has(refusal([&]{Walker w(loadModule(badSheet));}),"tilesets/room-1.png is not a picture"),"a sheet that is no picture is named");
        }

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
        std::cout<<"neutral core: tables, ruleset, card, map and module read; "<<refused<<" damaged tables and "<<refusedMaps<<" damaged maps refused; "
                 <<steps<<" steps let pass and "<<stopped<<" stopped by the field's own rule\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAILED: "<<error.what()<<'\n';
        return 1;
    }
}
