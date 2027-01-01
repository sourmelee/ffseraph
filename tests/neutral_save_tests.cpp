// Saved games of a module (docs/MODULES.md, rule 6; src/neutral/save.h). The
// modules read here are made up (FFSentinel docs/modules/example and
// the tools of each lane); no game's content is in them. With
// a folder of modules as a second argument the round trips are made with
// those too: a private run on the owner's files.
#include "neutral/menu.h"
#include "neutral/module.h"
#include "neutral/core/battle.h"
#include "neutral/core/parties.h"
#include "neutral/rules.h"
#include "neutral/save.h"
#include "neutral/settings.h"
#include "neutral/travel.h"
#include "file_replace.h"
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace seraph;
using namespace seraph::neutral;
namespace fs=std::filesystem;
namespace {
using File=std::vector<std::uint8_t>;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
bool has(const std::string& text,const std::string& part){return text.find(part)!=std::string::npos;}
File bytes(const fs::path& path){std::ifstream in(path,std::ios::binary);check(bool(in),path.string()+" is not there");return File((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());}
void write(const fs::path& path,const File& b){std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));}

std::uint32_t crc(const File& file){
    std::uint32_t c=~0u;
    for(std::size_t i=16;i<file.size();++i){c^=file[i];for(int k=0;k<8;++k)c=(c>>1)^(c&1?0xEDB88320u:0u);}
    return ~c;
}
void put32(File& file,std::size_t at,std::uint32_t v){for(int k=0;k<4;++k)file[at+std::size_t(k)]=std::uint8_t(v>>8*k);}
std::uint32_t get32(const File& file,std::size_t at){return file[at]|std::uint32_t(file[at+1])<<8|std::uint32_t(file[at+2])<<16|std::uint32_t(file[at+3])<<24;}
// A file whose size and check fit what is in it, as only a wrong program would write it.
File sealed(File file){put32(file,8,std::uint32_t(file.size()));put32(file,12,crc(file));return file;}
// Where a chunk's bytes begin.
std::size_t chunkAt(const File& file,const std::string& id){
    for(std::size_t at=16;at+12<=file.size();at+=12+get32(file,at+8))if(std::equal(id.begin(),id.end(),file.begin()+std::ptrdiff_t(at)))return at+12;
    throw std::runtime_error("the save has no "+id);
}
template<class Work> std::string refusal(Work&& work){
    try{work();}catch(const std::runtime_error& error){return error.what();}
    throw std::runtime_error("something was taken that must be refused");
}

// A game in which everything that can change has changed.
Game played(const Module& module,const Rules& rules,std::uint32_t seed){
    const auto rows=[&](std::string_view name){const auto* table=module.tables.find(name);return table?table->rows:0;};
    std::mt19937 dice(seed);
    const auto below=[&](std::size_t n){return n?int(dice()%std::uint32_t(n)):0;};
    auto game=rules.newGame(seed|1);
    if(seed%3==0)rules.everything(game);
    for(std::size_t i=0;i<game.characters.size();++i){
        if(below(2))rules.join(game,int(i));
        auto& c=game.characters[i];
        if(rules.levels()){c.level=1+below(std::size_t(rules.levels()->topLevel()));c.experience=dice();}
        for(auto& v:c.own)v=below(1000)-10;
        for(auto& v:c.added)v=below(9);
        c.hp=below(9999);c.mp=below(999);c.mood=below(3);
        if(rules.equipment())for(std::size_t p=0;p<c.worn.size();++p)c.worn[p]=below(4)?below(rules.equipment()->count(p)):-1;
        if(rules.stones())for(auto& s:c.stones)s=below(2)?Stone{below(rules.stones()->count()),std::uint32_t(dice())}:Stone{};
    }
    // What only some rules have.
    game.gil=dice();
    for(auto& c:game.characters){for(auto& points:c.learned)points=below(200);for(std::size_t i=0;i<c.chosen.size();++i)c.chosen[i]=below(2)!=0;}
    if(const auto* door=rules.limit())for(auto& c:game.characters){
        c.limits.level=1+below(std::size_t(door->tiers()));c.limits.gauge=below(std::size_t(door->full())+1);c.limits.beaten=below(5000);
        for(int k=0;k<door->tiers()*door->places();++k)if(below(2))c.limits.known^=1u<<k;
        for(auto& used:c.limits.used)used=below(300);
    }
    if(const auto* door=rules.trance())if(!rules.limit())for(auto& c:game.characters)c.limits.gauge=below(3)?below(std::size_t(door->full())+1):0;
    if(const auto* jobs=rules.jobs()){
        for(std::size_t i=0;i<game.jobs.size();++i)game.jobs[i]=below(2)!=0;
        for(auto& c:game.characters){
            c.job=below(3)?below(rows(jobs->table())):-1;c.jobPoints=below(50);
            for(auto& state:c.jobs){state.most=below(std::size_t(jobs->topLevel())+1);state.level=below(std::size_t(state.most)+1);state.points=below(5000);}
            for(std::size_t i=0;i<c.abilities.size();++i)c.abilities[i]=below(3)==0;
            for(std::size_t i=0;i<c.spells.size();++i)c.spells[i]=below(3)==0;
            if(const auto* cells=rules.cells()){
                cells->clear(c);
                for(int n=below(9);n--;)if(const auto many=cells->places(c).size())cells->set(c,std::size_t(below(many)),1+below(rows(cells->table())-1));
            }
        }
    }
    if(const auto* stocks=rules.stocks())for(auto& c:game.characters){
        for(auto& held:c.heldSpells)held=below(2)?HeldSpell{below(rows(stocks->table())),1+below(std::size_t(stocks->most()))}:HeldSpell{};
        for(auto& at:c.junctions)at=below(2)?below(rows(stocks->table())):-1;
    }
    if(const auto* door=rules.guardians()){
        const auto learned=rows(door->abilities());
        for(auto& c:game.characters){
            for(auto* set:{&c.setCommands,&c.setAbilities})for(auto& at:*set)at=below(2)?below(learned):-1;
            for(auto& bond:c.bonds)bond=below(6000);
            c.guardians=0;
        }
        for(std::size_t i=0;i<game.guardians.size();++i){
            auto& one=game.guardians[i];
            one.here=below(2)!=0;one.experience=dice();one.hp=below(9999);one.learning=below(2)?below(learned):-1;one.forgotten=dice();
            for(std::size_t k=0;k<learned&&k<one.knows.size();++k)one.knows[k]=below(2)!=0;
            for(auto& points:one.points)points=below(300);
            if(below(2)&&!game.characters.empty())game.characters[std::size_t(below(game.characters.size()))].guardians|=1u<<i;
        }
    }
    if(const auto* door=rules.refining())for(std::size_t i=0;i<game.cards.size();++i)game.cards[i]=below(std::size_t(door->mostOf(int(i)))+1);
    for(auto* marks:{&game.designs,&game.visited})for(std::size_t i=0;i<marks->size();++i)(*marks)[i]=below(2)!=0;
    if(rules.actions()){ // what battles leave behind
        game.shared.resize(std::max<std::size_t>(256,game.shared.size()));for(auto& byte:game.shared)byte=std::uint8_t(below(256));
        game.fled=std::uint32_t(below(500));for(auto& c:game.characters)c.back=below(2)!=0;
    }
    if(rules.stones())for(auto& s:game.stock)if(below(3)==0)s={below(rules.stones()->count()),std::uint32_t(dice())};
    std::vector<int> who;
    for(std::size_t i=0;i<game.characters.size();++i)who.push_back(int(i));
    std::shuffle(who.begin(),who.end(),dice);
    for(std::size_t p=0;p<game.party.size();++p)game.party[p]=p<who.size()&&below(4)?who[p]:-1;
    const auto mix=[&](std::vector<BagPlace>& bag){ // the player's own order, with gaps
        std::shuffle(bag.begin(),bag.end(),dice);
        for(auto& p:bag)if(p.number>=0&&below(3)==0)p.count=1+below(std::size_t(rules.bag()->kindOf(p.number)->most));
    };
    mix(game.bag);
    if(const auto* door=rules.parties()){ // others wait, with bags of their own; which is led and which carried is chosen by chance
        for(std::size_t i=0;i<game.parties.size();++i)if(int(i)!=game.led){
            std::shuffle(who.begin(),who.end(),dice);
            for(std::size_t p=0;p<game.parties[i].size();++p)game.parties[i][p]=p<who.size()&&below(4)?who[p]:-1;
        }
        const auto full=game.bag;
        const auto learn=[&](Known& known){for(auto* all:{&known.abilities,&known.spells})for(std::size_t i=0;i<all->size();++i)(*all)[i]=below(5)==0;};
        for(std::size_t i=0;i<game.packs.size();++i)if(int(i)!=game.carried){
            auto& pack=game.packs[i];
            if(below(3)){pack.bag=full;mix(pack.bag);}
            pack.gil=dice();learn(pack.together);
        }
        learn(game.together);tell(game);
        lead(game,std::size_t(below(door->many())));carry(game,std::size_t(below(door->bags())));
        for(auto& c:game.characters)c.back=below(2)!=0;
    }
    game.chance=dice()|1;
    if(rules.choices().magicOrder>1)game.magicOrder=below(std::size_t(rules.choices().magicOrder));
    for(int mark=below(9);mark<=65535&&game.opened.size()<std::size_t(seed%40);mark+=1+below(3000))game.opened.push_back(mark); // chests
    for(auto& number:game.road)number=below(1<<20); // the way
    for(int mark=below(5);mark<=65535&&game.fought.size()<std::size_t(seed%7);mark+=1+below(9000))game.fought.push_back(mark);
    game.peace=below(4)==0;
    if(const Vehicles vehicles(module.tables);!vehicles.all().empty()){ // what one rides, sails and flies
        const Ways ways(module.tables);
        game.fleet=vehicles.begun(ways.files());
        for(auto& one:game.fleet.all){one.here=below(2)!=0;one.map=one.here&&below(3)?ways.file(below(ways.files().size())):std::string();one.x=one.map.empty()?0:below(200);one.y=one.map.empty()?0:below(200);}
        if(below(2)){game.fleet.in=below(game.fleet.all.size());auto& one=game.fleet.all[std::size_t(game.fleet.in)];one={one.name,true,{},0,0};}
    }
    return game;
}
int roundTrips(const Module& module,int many){
    const Rules rules(module.ruleset,module.tables);
    for(int k=0;k<many;++k){
        const Played before{played(module,rules,std::uint32_t(k)*7919u+3u),{module.startMap,k,2*k,unsigned(k%4),std::vector<Whereabouts::Square>(std::size_t(k%5),{"cellar",k,3})},std::uint32_t(k)*61u,"Somewhere"};
        const auto file=encodeSave(module,rules,before,1000000000u+std::uint32_t(k));
        const auto after=decodeSave(module,rules,file);
        check(sameGame(before.game,after.game)&&after.spot==before.spot&&after.seconds==before.seconds,module.title+": a game does not come back as it was saved");
        check(encodeSave(module,rules,after,1000000000u+std::uint32_t(k))==file,module.title+": the same game is not the same file again");
        const auto card=decodeSaveCard(module,file);
        std::vector<int> party,jobs;
        for(std::size_t p=0;p<rules.fighting(before.game);++p)if(const int who=before.game.party[p];who>=0){party.push_back(who);jobs.push_back(before.game.characters[std::size_t(who)].job);}
        check(card.party==party&&card.jobs==jobs&&card.seconds==before.seconds&&card.savedAt==1000000000u+std::uint32_t(k)&&card.place=="Somewhere"&&
              card.leader==(party.empty()?std::string():rules.name("characters",party[0])),module.title+": the list of saves shows something else");
    }
    return many;
}
}

int main(int argc,char** argv){
    try{
        check(argc>=2,"usage: seraph_neutral_save_tests FIXTURES [MODULES | --freeze FOLDER]");
        const fs::path fixtures=fs::u8path(argv[1]);
        const auto first=loadModule(fixtures/"module_example"),second=loadModule(fixtures/"module_example_pixel");
        int trips=0,modules=0;
        // Every made-up module there is: whoever adds rules with a fixture has them saved here as well.
        std::vector<fs::path> examples;
        for(const auto& entry:fs::directory_iterator(fixtures))if(fs::is_regular_file(entry.path()/"ffseraph-game.txt")&&fs::is_regular_file(entry.path()/"tables.ffmd"))examples.push_back(entry.path());
        std::sort(examples.begin(),examples.end());
        check(examples.size()>=6,"the made-up modules are there");
        if(argc==4&&std::string(argv[2])=="--freeze"){
            // The files that later versions must go on reading (tests/fixtures/saves/), written once for each version of a chunk.
            for(const auto& example:examples){
                const auto module=loadModule(example);
                const Rules rules(module.ruleset,module.tables);
                Played now{played(module,rules,9),{module.startMap,3,4,2,{{"cellar",1,2}}},3600,"Somewhere"};
                now.game.gil=123456;now.game.chance=77;
                write(fs::u8path(argv[3])/(example.filename().u8string()+savedGameExtension),encodeSave(module,rules,now,1700000000));
            }
            return 0;
        }
        for(const auto& example:examples)trips+=roundTrips(loadModule(example),400);
        if(argc>2)for(const auto& entry:fs::directory_iterator(fs::u8path(argv[2])))if(fs::is_regular_file(entry.path()/"ffseraph-game.txt")){
            trips+=roundTrips(loadModule(entry.path()),60);++modules;
        }

        // Files of earlier versions go on, whatever was added since.
        int old=0;
        for(const auto& example:examples)for(const char* again:{"","-2","-3"}){ // -2, -3: written anew when a chunk had another version, or another chunk had come
            const auto path=fixtures/"saves"/(example.filename().u8string()+again+savedGameExtension);
            if(!fs::exists(path))continue;
            const auto module=loadModule(example);
            const Rules rules(module.ruleset,module.tables);
            const auto then=decodeSave(module,rules,bytes(path));
            check(then.game.gil==123456&&then.game.chance==77&&then.seconds==3600&&then.place=="Somewhere"&&then.spot==Whereabouts{module.startMap,3,4,2,{{"cellar",1,2}}},"a file of an earlier version says something else now");
            check(sameGame(decodeSave(module,rules,encodeSave(module,rules,then,0)).game,then.game)&&!sameGame(then.game,rules.newGame(77)),"a game of an earlier version is saved again as it is");
            ++old;
        }
        check(old>=10,"the files of earlier versions are there");

        const Rules rules(first.ruleset,first.tables),others(second.ruleset,second.tables);
        const Played now{played(first,rules,9),{first.startMap,3,4,2,{{"cellar",1,2}}},3600,"Somewhere"};
        const auto file=encodeSave(first,rules,now,1700000000);

        // Any damage is noticed: every bit of the file turned over, every length it can be cut to.
        int refused=0;
        for(std::size_t at=0;at<file.size();++at)for(int bit=0;bit<8;++bit){
            auto bad=file;bad[at]=std::uint8_t(bad[at]^1u<<bit);
            refusal([&]{decodeSave(first,rules,bad);});refusal([&]{decodeSaveCard(first,bad);});++refused;
        }
        for(std::size_t size=0;size<file.size();++size){refusal([&]{decodeSave(first,rules,File(file.begin(),file.begin()+std::ptrdiff_t(size)));});++refused;}
        {auto more=file;more.push_back(0);refusal([&]{decodeSave(first,rules,more);});}
        // With a check that fits, as a wrong program would write it: never a crash, never something the rules do not have.
        int taken=0;
        for(const auto& example:examples){
        const auto module=loadModule(example);
        const Rules rules(module.ruleset,module.tables);
        const auto file=encodeSave(module,rules,{played(module,rules,9),{module.startMap,3,4,2,{{"cellar",1,2}}},3600,"Somewhere"},1700000000);
        std::mt19937 dice(5);
        for(int k=0;k<10000;++k){
            auto bad=file;
            for(int n=1+int(dice()%3);n--;)bad[16+dice()%(bad.size()-16)]=std::uint8_t(dice());
            if(k%5==0)bad.resize(16+dice()%(bad.size()-16));
            bad=sealed(std::move(bad));
            try{
                const auto game=decodeSave(module,rules,bad).game;
                ++taken;
                for(std::size_t i=0;i<game.characters.size();++i)try{rules.worth(game,int(i));}catch(const std::runtime_error&){}
                encodeSave(module,rules,{game,{},0},0);
            }catch(const std::runtime_error&){++refused;}
        }
        }

        // What belongs somewhere else says so.
        check(has(refusal([&]{decodeSave(second,others,file);}),"belongs to \""+first.title+"\""),"another module's save says whose it is");
        check(has(refusal([&]{decodeSaveCard(second,file);}),first.title),"in the list too");
        {auto older=first;older.saves=2;check(has(refusal([&]{decodeSave(older,rules,file);}),"whose saves this one cannot take"),"a raised `saves` leaves the older ones behind");}
        {auto changed=first;changed.version="99";changed.title="A new name";check(sameGame(decodeSave(changed,rules,file).game,now.game),"a new version or title alone does not");}
        {auto ffd=file;ffd[2]='S';ffd[3]='V';check(has(refusal([&]{decodeSave(first,rules,ffd);}),"Final Fantasy Dimensions"),"a save of Dimensions says so");}
        {auto newer=file;newer[4]=2;check(has(refusal([&]{decodeSave(first,rules,newer);}),"newer FFSeraph"),"a newer kind of file says so");}
        check(has(refusal([&]{decodeSave(first,rules,File{'P','K',3,4});}),"no saved game"),"any other file says so");
        {
            const auto with=[&](const std::string& name,std::uint8_t flags){
                auto more=file;more[6]=std::uint8_t(more[6]+1);
                more.insert(more.end(),name.begin(),name.end());more.insert(more.end(),{flags,0,0,0,2,0,0,0,7,7});
                return sealed(std::move(more));
            };
            check(sameGame(decodeSave(first,rules,with("LATE",0)).game,now.game),"a chunk of a later FFSeraph that may be left out is left out");
            check(has(refusal([&]{decodeSave(first,rules,with("LATE",1));}),"newer FFSeraph"),"one that may not is refused");
            check(has(refusal([&]{decodeSave(first,rules,with("GAME",1));}),"twice"),"a chunk that is there twice is refused");
            auto stones=file;stones[chunkAt(stones,"STON")]=9;
            check(has(refusal([&]{decodeSave(first,rules,sealed(stones));}),"newer FFSeraph"),"a newer kind of chunk is refused");
        }
        {
            bool there=true;
            try{chunkAt(encodeSave(second,others,{others.newGame(),{},0},0),"STON");}catch(const std::runtime_error&){there=false;}
            check(!there,"rules without stones write no chunk for them");
        }
        {   // A value the file does not name begins as the record has it, one the rules no longer have is left out.
            auto renamed=file;
            const auto at=chunkAt(renamed,"RULE");
            check(rules.values()[0].name.size()==std::size_t(renamed[at+2]),"the first name of the file is the first value's");
            renamed[at+4]='?';
            const auto game=decodeSave(first,rules,sealed(renamed)).game;
            const auto fresh=rules.newGame();
            check(game.characters[0].own[0]==fresh.characters[0].own[0]&&game.characters[0].own[1]==now.game.characters[0].own[1],"values are found by name");
        }

        {   // What is set in cells came with the second version of its chunk: a save from before begins with none set.
            const auto jobs=loadModule(fixtures/"module_example_jobs");
            const Rules rules(jobs.ruleset,jobs.tables);
            auto game=played(jobs,rules,4);
            const auto file=encodeSave(jobs,rules,{game,{},0},0);
            const auto start=chunkAt(file,"JOBS");
            const std::size_t end=start+get32(file,start-4);
            check(file[start]==2&&std::any_of(game.characters.begin(),game.characters.end(),[](const Character& c){return std::any_of(c.cells.begin(),c.cells.end(),[](int v){return v>0;});}),"something is set");
            File older(file.begin(),file.begin()+std::ptrdiff_t(start));
            std::size_t at=start,cell=0;
            const auto keep=[&](std::size_t n){older.insert(older.end(),file.begin()+std::ptrdiff_t(at),file.begin()+std::ptrdiff_t(at+n));at+=n;};
            keep(2);older[start]=1;
            keep(4+get32(file,at)); // the jobs one can take
            const auto many=get32(file,at);keep(4);
            for(std::uint32_t i=0;i<many;++i){
                keep(8);keep(4+12*get32(file,at));
                for(int k=0;k<2;++k)keep(4+get32(file,at));
                cell=at+4;at+=4+4*get32(file,at); // the cells, which the first version did not have
            }
            check(at==end,"the whole chunk is read");
            put32(older,start-4,std::uint32_t(older.size()-start));
            older.insert(older.end(),file.begin()+std::ptrdiff_t(end),file.end());
            const auto back=decodeSave(jobs,rules,sealed(older)).game;
            for(auto& c:game.characters)rules.cells()->clear(c);
            check(sameGame(back,game),"a save from before the cells is taken, with none set");
            for(const int wrong:{-1,30000}){auto bad=file;put32(bad,cell,std::uint32_t(wrong));check(has(refusal([&]{decodeSave(jobs,rules,sealed(bad));}),"an ability set"),"an ability that cannot stand there is refused");}
        }

        {   // Several parties came later still: a save from before goes on with the others as in a new game, and the places behind those who fight empty.
            const auto jobs=loadModule(fixtures/"module_example_jobs");
            const Rules rules(jobs.ruleset,jobs.tables);
            auto game=rules.newGame(5);
            rules.lead(game,1);rules.carry(game,1);
            game.gil=77;rules.learnTogether(game,Lesson::Kind::spell,3);
            const auto file=encodeSave(jobs,rules,{game,{},0},0);
            check(sameGame(decodeSave(jobs,rules,file).game,game)&&decodeSave(jobs,rules,file).game.characters[0].together.spells[3],"another party is led in the saved game, and everybody knows what is known together");
            const auto start=chunkAt(file,"PRTS");
            for(const auto& [at,why]:{std::pair(6,"nobody leads"),std::pair(2,"has parties that")}){auto bad=file;bad[start+std::size_t(at)]=9;check(has(refusal([&]{decodeSave(jobs,rules,sealed(bad));}),why),"a party that is not there is refused");}
            {   // Behind the number of parties and who leads stand the parties, each a row; then the bags and which is carried.
                auto at=start+10,led=at;
                for(int i=0;i<3;++i){if(i==1)led=at;at+=4+4*std::size_t(get32(file,at));}
                check(get32(file,at)==3&&get32(file,at+4)==1&&get32(file,led)==0,"where the bags stand in the chunk");
                auto bad=file;put32(bad,at+4,3);
                check(has(refusal([&]{decodeSave(jobs,rules,sealed(bad));}),"nobody carries"),"a bag that is not there is refused");
                bad=file;put32(bad,led,1);put32(bad,start-4,get32(bad,start-4)+4);
                bad.insert(bad.begin()+std::ptrdiff_t(led+4),4,0xff);
                check(has(refusal([&]{decodeSave(jobs,rules,sealed(bad));}),"a party of another size"),"a party that waits and is led is refused");
            }
            auto older=file;
            const std::size_t end=start+get32(file,start-4);
            older.erase(older.begin()+std::ptrdiff_t(start-12),older.begin()+std::ptrdiff_t(end));
            older[6]=std::uint8_t(older[6]-1);
            const auto first=chunkAt(older,"GAMS"),size=std::size_t(get32(older,first));
            check(size==6,"six places in the example");
            put32(older,first,4);put32(older,first-4,get32(older,first-4)-8);
            older.erase(older.begin()+std::ptrdiff_t(first+4+16),older.begin()+std::ptrdiff_t(first+4+24));
            const auto back=decodeSave(jobs,rules,sealed(older)).game;
            const auto fresh=rules.newGame(5);
            check(back.party.size()==6&&back.led==0&&back.carried==0&&back.parties==fresh.parties&&back.gil==77&&back.party[0]==game.party[0]&&back.party[5]==-1,"a save from before the parties is taken");
        }

        // The folder.
        const auto root=fs::temp_directory_path()/("seraph-neutral-saves-"+std::to_string(std::random_device{}()));
        struct Clean {fs::path at;~Clean(){std::error_code e;fs::remove_all(at,e);}} clean{root};
        SaveFolder::Now here{{first.startMap,5,6,3,{{"cellar",1,2}}},75,"Somewhere"},heard;
        std::uint64_t clock=1700000000;
        bool refuses=false;
        SaveFolder folder(first,root/"library"/first.id/"saves",[&]{return here;},[&](const SaveFolder::Now& n){if(refuses)throw std::runtime_error("No such map.");heard=n;},[&]{return clock;});
        check(folder.slots().size()==std::size_t(savedGameSlots)&&!folder.slots()[0].there&&!fs::exists(root),"an empty folder is not made before something is saved");
        check(folder.save(0,rules,now.game).empty()&&folder.save(11,rules,rules.newGame()).empty(),"saved");
        check(fs::exists(root/"library"/first.id/"saves"/"save-01.ffmsave")&&fs::exists(folder.file(11)),"under a name of its own");
        {
            const auto slots=folder.slots();
            check(slots[0].card&&slots[0].card->seconds==75&&slots[0].card->place=="Somewhere"&&slots[0].card->savedAt==clock&&!slots[1].there&&slots[11].card&&slots[11].card->party==std::vector<int>({0,1}),"the list shows them");
        }
        Game game=rules.newGame();
        game.savePoint=true;
        check(folder.load(0,rules,game).empty()&&sameGame(game,now.game)&&game.savePoint&&heard.spot==here.spot&&heard.seconds==75,"loaded, with where the party stands");
        {const auto kept=game;refuses=true;check(has(folder.load(11,rules,game),"No such map")&&sameGame(game,kept),"a game that cannot go on leaves the one that is played");refuses=false;}
        // A second save keeps the first beside it, which stands in when the file is damaged or gone.
        check(folder.save(0,rules,rules.newGame(77)).empty(),"saved over");
        {auto bad=bytes(folder.file(0));bad[40]^=1;write(folder.file(0),bad);}
        check(folder.slots()[0].card&&folder.load(0,rules,game).empty()&&sameGame(game,now.game),"the copy stands in for a damaged file");
        fs::remove(folder.file(0));
        check(folder.slots()[0].there&&folder.load(0,rules,game).empty()&&sameGame(game,now.game),"and for a file that is gone");
        {const auto good=bytes(folder.file(0));fs::remove(replaceBackupPath(folder.file(0)));write(folder.file(0),File(good.begin(),good.begin()+50));}
        {const auto slot=folder.slots()[0];check(slot.there&&!slot.card&&has(slot.problem,"damaged"),"without one the list says that it is damaged");}
        {const auto kept=game;check(has(folder.load(0,rules,game),"damaged")&&sameGame(game,kept),"and the game goes on as it was");}
        // A stop while it is written leaves what was there.
        const auto before=bytes(folder.file(11));
        for(const auto stop:{ReplaceStep::temporaryWritten,ReplaceStep::backupWritten}){
            setReplaceFaultForTesting([&](ReplaceStep step){if(step==stop)throw std::runtime_error("the power went");});
            check(has(folder.save(11,rules,now.game),"Not saved"),"a stop is told");
            setReplaceFaultForTesting({});
            check(bytes(folder.file(11))==before,"and changes nothing");
        }
        check(folder.save(11,rules,now.game).empty()&&folder.erase(11).empty()&&!folder.slots()[11].there,"deleted, with its copy");

        // The menu's page: saved, played on, loaded again, and the menu is left.
        {
            using Key=Menu::Key;
            Menu menu(first);
            menu.saves=&folder;
            const auto open=[&]{for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]=="save")menu.stand(i);menu.press(Key::ok);return menu.page()=="save";};
            check(open(),"the page is there");
            for(int k=0;k<4;++k)menu.press(Key::down);
            const auto at=menu.cursor();
            check(menu.press(Key::ok)&&has(menu.said(),"Saved")&&menu.event()==Menu::Event::used&&menu.slots()[at].card,"an empty place is saved to");
            const auto kept=menu.game();
            menu.game()=played(first,rules,21);menu.game().savePoint=true;
            menu.press(Key::back);
            check(open()&&menu.cursor()==at,"the place used last is chosen");
            check(menu.press(Key::ok)&&menu.listOpen()&&menu.offered().size()==3,"what to do with it is asked");
            menu.press(Key::down);
            check(!menu.press(Key::ok)&&sameGame(menu.game(),kept)&&menu.page().empty()&&!menu.listOpen(),"loaded, and the menu is left");
            check(menu.press(Key::up),"the menu opens again as before");
            // The game is over: nothing but a saved game can be chosen, and nothing of the lost one is kept.
            menu.game()=played(first,rules,22);
            const auto files=folder.slots();
            menu.toLoad();
            check(menu.loads()&&menu.page()=="save"&&menu.cursor()==at,"the page of saved games opens");
            check(menu.press(Key::down)&&menu.press(Key::ok)&&!menu.listOpen()&&has(menu.said(),"Nothing is saved")&&!folder.slots()[menu.cursor()].there,"an empty place takes nothing");
            check(!menu.press(Key::back)&&!menu.loads()&&menu.page().empty(),"the page is left without the menu");
            menu.toLoad();
            check(!menu.press(Key::ok)&&!menu.loads()&&sameGame(menu.game(),kept)&&menu.page().empty()&&folder.slots().size()==files.size(),"a saved one is loaded at once");
            check(open()&&menu.press(Key::ok)&&menu.offered().size()==3,"afterwards the page is as before");
            menu.press(Key::back);menu.press(Key::back);
            Menu without(first);
            check(!without.built("save"),"a window that keeps no saves has no such page");
            check(Menu::clock(3725)=="1:02"&&Menu::date(1700000000).size()==16,"times are written out");
        }
        write(root/"a file",{1});
        SaveFolder nowhere(first,root/"a file"/"saves",[&]{return here;},[](const SaveFolder::Now&){});
        check(has(nowhere.save(0,rules,now.game),"Not saved"),"a folder that cannot be made is told");

        // What Config chooses, by name, for the next run.
        {
            const auto at=root/"kept"/"module-settings.txt";
            const std::vector<std::string> looks{"FFD","Classic (Advance)","Pixel Remaster style"},fewer{"Pixel Remaster style","FFD"};
            Settings one(at);
            check(one.chosen("look",looks,1)==1&&one.write()&&!fs::exists(at),"nothing chosen, nothing written");
            one.choose("look",looks[2]);one.choose("look:other",looks[0]);one.choose("bad","two\nlines");
            check(one.write()&&fs::exists(at),"written");
            const Settings two(at);
            check(two.chosen("look",looks,0)==2&&two.chosen("look",fewer,1)==0&&two.chosen("look:other",looks,1)==0,"found by name, whatever the order");
            check(two.chosen("bad",{"two"},0)==0&&two.chosen("look",{"FFD"},0)==0&&two.chosen("size",looks,1)==1,"what is no longer offered, or never was chosen, is as at first");
            write(at,File{'n','o'});
            check(Settings(at).chosen("look",looks,0)==0,"another file is an empty one");
            Settings none;none.choose("look",looks[1]);
            check(none.write()&&none.chosen("look",looks,0)==1,"without a file it is kept as long as it lives");
        }
        { // A voyage goes on from a save where it was, in the same vehicle, with every other where it was left.
            const auto module=loadModule(fixtures/"module_vehicles");
            const Rules rules(module.ruleset,module.tables);
            const Vehicles vehicles(module.tables);
            std::mt19937 dice(5);
            auto game=rules.newGame(1);
            Traveller one(module);
            one.setGame(&game);
            int rode=0;
            for(int k=0;k<1500;++k){
                if(dice()%9==0)one.call(vehicles.called()[dice()%vehicles.called().size()]);
                if(dice()%7==0)one.ask();
                const auto way=dice()%4;
                for(int step=int(dice()%30);step>=0;--step)one.tick(way);
                while(one.changing()||one.walker().walking())one.tick({});
                one.tick({}); // settle to standing idle before comparing against a freshly loaded save
                if(k%100==0)one.goOn({"coast",5,3,1,{}});
                const auto file=encodeSave(module,rules,{game,one.whereabouts(),0,{}},0);
                auto then=decodeSave(module,rules,file);
                check(sameGame(then.game,game),"the vehicles come back as they were saved");
                Traveller other(module);
                other.setGame(&then.game);
                other.goOn(then.spot);
                check(other.whereabouts()==one.whereabouts()&&other.riding()==one.riding()&&sameGame(then.game,game),"a voyage goes on where it was");
                check(other.render(200,160).rgba==one.render(200,160).rgba,"and looks as it did");
                if(one.riding()>=0){
                    ++rode;
                    auto bad=file;bad[chunkAt(file,"RIDE")+2]=std::uint8_t(vehicles.all().size());
                    refusal([&]{decodeSave(module,rules,sealed(bad));});
                }
            }
            check(rode>200,"the party sat in something often enough: "+std::to_string(rode));
        }
        // Where the party stands: on from every point of FFSentinel's route a second traveller, sent there by the first one's
        // whereabouts, walks the rest of it to the same squares. The way back out of a house is part of that.
        for(const char* walked:{"module_ways","module_seams"}){ // the second has maps one walks round, and one with two levels
            const auto ways=loadModule(fixtures/walked);
            const Rules rules(ways.ruleset,ways.tables);
            std::mt19937 dice(7);
            Traveller one(ways);
            int came=0,behind=0,above=0;
            for(int k=0;k<4000;++k){
                const auto way=std::optional<unsigned>(dice()%4);
                for(int step=0;step<walkSteps*2+Traveller::fade*2+2;++step)one.tick(step<int(dice()%3+1)*walkSteps?way:std::nullopt);
                if(dice()%2)one.ask();
                while(one.changing()||one.walker().walking())one.tick({});
                if(k%40)continue;
                Traveller other(ways),first(ways);
                const auto spot=one.whereabouts();
                const auto file=encodeSave(ways,rules,{rules.newGame(1),spot,0,{}},0);
                const bool levels=spot.level||std::any_of(spot.behind.begin(),spot.behind.end(),[](const auto& square){return square.level!=0;});
                const std::string part="LEVL";
                check((std::search(file.begin(),file.end(),part.begin(),part.end())!=file.end())==levels,"a save speaks of levels only when somebody is on one");
                above+=levels;
                if(levels){ // a level no map can have, and a part that says nothing, are refused
                    auto bad=file;bad[chunkAt(file,"LEVL")+2]=4;refusal([&]{decodeSave(ways,rules,sealed(bad));});
                    bad=file;for(auto at=chunkAt(file,"LEVL")+2,end=at+1+spot.behind.size();at<end;++at)bad[at]=0;
                    refusal([&]{decodeSave(ways,rules,sealed(bad));});
                }
                other.goOn(decodeSave(ways,rules,file).spot);
                check(other.whereabouts()==one.whereabouts(),"goes on where it was");
                behind+=int(other.remembered());
                first.goOn(one.whereabouts());
                for(int step=0;step<600;++step){const auto to=step%23<18?std::optional<unsigned>(unsigned(step/23*7%4)):std::nullopt;other.tick(to);first.tick(to);if(step%50==0){other.ask();first.ask();}}
                check(other.whereabouts()==first.whereabouts(),"two that go on from one save walk alike");
                came+=other.arrivals();
            }
            check(came&&behind,"ways were taken after going on, and squares to come back to were kept");
            check((above>5)==(walked==std::string("module_seams")),"levels were saved");
            auto gone=one.whereabouts();
            gone.map="a-map-that-is-gone";
            one.goOn(gone);
            const Traveller fresh(ways);
            check(one.whereabouts()==fresh.whereabouts(),"a map the module no longer has: where it begins");
            gone=fresh.whereabouts();gone.x=gone.y=-5;
            one.goOn(gone);
            check(!one.walker().map().blocked(one.walker().x(),one.walker().y())&&one.whereabouts().map==gone.map,"a square that is none: the nearest");
        }

        // --- ASST (Assisted) chunk round-trip, Quick Save, Auto-Save (Recovery), and newestFile().
        {
            const auto example=loadModule(fixtures/"module_example");
            const Rules exRules(example.ruleset,example.tables);
            auto plainGame=exRules.newGame(42);
            const auto plainBytes=encodeSave(example,exRules,{plainGame,{"room",1,3,1,{}},100,"Room"},1700000100);
            const std::string asstTag="ASST";
            check(std::search(plainBytes.begin(),plainBytes.end(),asstTag.begin(),asstTag.end())==plainBytes.end(),"unassisted save omits ASST chunk");
            check(!decodeSaveCard(example,plainBytes).assisted,"unassisted SaveCard reports assisted=false");

            auto assistedGame=plainGame;
            assistedGame.assisted=true;
            const auto asstBytes=encodeSave(example,exRules,{assistedGame,{"room",2,3,3,{}},120,"Room"},1700000200);
            check(std::search(asstBytes.begin(),asstBytes.end(),asstTag.begin(),asstTag.end())!=asstBytes.end(),"assisted save writes ASST chunk");
            check(decodeSaveCard(example,asstBytes).assisted,"assisted SaveCard reports assisted=true");
            const auto decodedAsst=decodeSave(example,exRules,asstBytes);
            check(decodedAsst.game.assisted&&sameGame(decodedAsst.game,assistedGame),"ASST chunk round-trips cleanly");

            // Quick Save and Auto-Save recovery never collide with manual slots 1..30 and newestFile() picks latest.
            std::uint64_t fakeClock=1700001000;
            SaveFolder::Now current{{"room",1,3,1,{}},50,"Room"};
            SaveFolder::Now restored{};
            SaveFolder folder(example,root/"special-saves",[&]{return current;},[&](const SaveFolder::Now& n){restored=n;},[&]{return fakeClock;});
            check(!folder.newestFile().has_value(),"empty folder has no newest file");
            check(folder.save(0,exRules,plainGame).empty(),"manual slot 0 saved");
            fakeClock+=10;
            current.spot.x=2;
            check(folder.saveRecovery(exRules,plainGame).empty(),"recovery auto-save written");
            check(folder.recoverySlot().card.has_value(),"recoverySlot readable");
            check(folder.newestFile()==folder.recoveryFile(),"newestFile picks recovery when newer than manual slot");
            fakeClock+=10;
            current.spot.x=3;
            check(folder.saveQuick(exRules,assistedGame).empty(),"quick save written");
            check(folder.quickSlot().card.has_value()&&folder.quickSlot().card->assisted,"quickSlot readable and Assisted");
            check(folder.newestFile()==folder.quickFile(),"newestFile picks quick save when newest");
            // Manual slot 0..29 unaffected by quick & recovery.
            const auto allSlots=folder.slots();
            check(allSlots[0].there&&!allSlots[1].there,"quick and recovery saves do not touch manual slots");
            Game loaded=exRules.newGame(1);
            loaded.boosts.expRate=10;
            check(folder.loadQuick(exRules,loaded).empty(),"loadQuick succeeds");
            check(loaded.assisted&&restored.spot.x==3&&loaded.boosts.expRate==10,"loadQuick restores game/spot and preserves player boosts preference");
        }

        std::cout<<"saved games: "<<trips<<" came back as they were"<<(modules?" ("+std::to_string(modules)+" modules of the owner's among them)":"")<<", "
                 <<refused<<" damaged files refused, "<<taken<<" changed ones that still make sense taken, "<<old<<" files of earlier versions read\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"FAILED: "<<error.what()<<'\n';return 1;}
}
