// The ways between a module's maps (src/neutral/travel.*) against FFSentinel's
// tools/module_ways.py: the same route must stand on the same square of the
// same map after every step.
//
//   seraph_neutral_ways_tests FIXTURE ROUTE     the made-up module, and what the rule leaves to this side
//   seraph_neutral_ways_tests --route MODULE ROUTE   a module of the owner (private run)
#include "neutral/travel.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace seraph::neutral;
namespace fs=std::filesystem;
namespace {
int checks=0;
void check(bool ok,const std::string& what){++checks;if(!ok)throw std::runtime_error(what);}
template<class F> std::string refusal(F f){try{f();}catch(const std::exception& e){return e.what();}return {};}
bool has(const std::string& text,const std::string& part){return text.find(part)!=std::string::npos;}
// One step as the reference counts them: the direction is held until the square is reached or refused, then the way is walked out.
void step(Traveller& t,unsigned direction){
    t.tick(std::nullopt); // the key was let go
    t.tick(direction);
    while(t.walker().walking())t.tick(std::nullopt);
    while(t.changing())t.tick(std::nullopt);
}
void question(Traveller& t){t.ask();while(t.changing())t.tick(std::nullopt);}
struct Walked {std::size_t steps=0,ways=0;};
Walked route(const Module& module,const fs::path& file){
    std::ifstream in(file);
    if(!in)throw std::runtime_error("There is no route "+file.u8string());
    Traveller t(module);
    Walked out;
    for(std::string line;std::getline(in,line);){
        std::istringstream words(line);
        int what=0,map=0,x=0,y=0;unsigned facing=0;std::size_t kept=0;
        if(!(words>>what>>map>>x>>y>>facing>>kept))throw std::runtime_error("The route is damaged.");
        if(what==4)question(t);else step(t,unsigned(what));
        ++out.steps;
        const auto& w=t.walker();
        if(t.map()!=map||w.x()!=x||w.y()!=y||w.facing()!=facing||t.remembered()!=kept)
            throw std::runtime_error("Step "+std::to_string(out.steps)+" ("+line+"): here map "+std::to_string(t.map())+" "+std::to_string(w.x())+","+std::to_string(w.y())+
                " facing "+std::to_string(w.facing())+", "+std::to_string(t.remembered())+" remembered. "+t.said());
    }
    out.ways=std::size_t(t.arrivals());
    return out;
}
}
int main(int argc,char** argv){
    try{
        if(argc==4&&std::string(argv[1])=="--route"){
            const auto began=std::chrono::steady_clock::now();
            const auto module=loadModule(fs::u8path(argv[2]));
            const auto walked=route(module,fs::u8path(argv[3]));
            std::cout<<module.module<<": "<<walked.steps<<" steps through "<<walked.ways<<" ways, each where the reference stands ("
                     <<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-began).count()<<" ms)\n";
            return 0;
        }
        if(argc!=3)throw std::runtime_error("usage: seraph_neutral_ways_tests FIXTURE ROUTE   or   --route MODULE ROUTE");
        const fs::path fixture=fs::u8path(argv[1]);
        const auto module=loadModule(fixture);
        const auto walked=route(module,fs::u8path(argv[2]));
        check(walked.steps==400&&walked.ways>60,"the route of the reference, square for square");

        const Ways ways(module.tables);
        check(ways.size()==10,"the ways that are there in a new game");
        check(ways.row("town")==1&&ways.row("")==-1&&ways.row("elsewhere")==-1&&ways.file(1)=="town"&&ways.file(4).empty()&&ways.file(9).empty()&&ways.place(4)=="A far island","maps by their rows");
        check(ways.at(0,2,4,false)&&ways.at(0,2,4,false)->toMap==1,"a way that is not there yet hides none that is");
        check(ways.at(2,4,1,true)&&!ways.at(2,4,1,false),"a way one asks for is not stepped on");
        check(ways.into(2)&&ways.into(2)->map==1&&ways.into(4),"the way into a place, for who has never come in");

        Traveller t(module);
        check(t.map()==2&&t.walker().x()==2&&t.walker().y()==3&&t.place().empty()&&!t.changing(),"it begins where the module begins");
        // Through the door: dark within `fade` steps, the next map, light again; nobody walks meanwhile.
        t.tick(1u);
        while(t.walker().walking())t.tick(1u);
        check(t.changing()&&t.map()==2,"stepping on a way begins the change");
        const auto sum=[&]{std::size_t n=0;const auto v=t.render(192,160);for(std::size_t i=0;i<v.rgba.size();i+=4)n+=v.rgba[i]+v.rgba[i+1]+v.rgba[i+2];return n;};
        std::size_t last=sum();
        for(int i=1;i<Traveller::fade;++i){t.tick(1u);const auto now=sum();check(now<last&&t.map()==2,"the picture goes dark");last=now;}
        t.tick(1u);
        check(t.map()==1&&t.arrivals()==1&&t.changing(),"in the dark the map changes");
        const int arrivedX=t.walker().x(),arrivedY=t.walker().y();
        for(int i=1;i<Traveller::fade;++i){t.tick(1u);check(t.changing()&&t.walker().x()==arrivedX&&t.walker().y()==arrivedY&&!t.walker().walking(),"nobody walks in the dark");}
        t.tick(1u);
        check(!t.changing()&&t.place()=="A town","and it is light again");
        t.tick(1u);
        check(t.walker().walking(),"who holds the key walks on");
        while(t.walker().walking())t.tick(std::nullopt);

        // A way to a place the module does not have is told and not taken.
        Traveller far(module);
        const auto go=[](Traveller& who,const std::string& path){for(const char c:path){if(c=='a')question(who);else step(who,unsigned(std::string("udlr").find(c)));}};
        go(far,"d");check(far.map()==1&&far.walker().x()==2&&far.walker().y()==1,"before the house's door, which is a closed square");
        go(far,"dldddrdd");check(far.map()==0&&far.walker().x()==2&&far.walker().y()==4,"past the town's edge to where one would have come in");
        const int ways0=far.arrivals();
        go(far,"rrrrrrdd");
        check(far.walker().x()==8&&far.walker().y()==6&&far.map()==0&&far.arrivals()==ways0&&has(far.said(),"A far island, which is not in the module yet"),"a place that is not there is named");
        far.setThroughWalls(true);
        check(far.throughWalls()&&far.walker().throughWalls(),"walls stop nobody");
        go(far,"r");check(far.said().empty()&&far.walker().x()==9,"it is said once; and through a wall");
        go(far,"r");check(far.walker().x()==9&&far.walker().blocked(),"but not past the edge of the map");
        go(far,"llllll");go(far,"uuuu");
        check(far.walker().x()==3&&far.walker().map().blocked(3,2),"on top of a wall");
        far.setThroughWalls(false);
        step(far,3u);check(far.walker().x()==3,"from one wall into another one no longer walks");
        step(far,2u);check(far.walker().x()==2&&far.walker().y()==2,"but out of it");

        // A map that is damaged or gone changes nothing.
        const auto copy=fs::temp_directory_path()/"seraph-neutral-ways";
        fs::remove_all(copy);fs::copy(fixture,copy,fs::copy_options::recursive);
        const auto hurt=loadModule(copy);
        Traveller stays(hurt);
        {std::ofstream(copy/"maps"/"town.map",std::ios::binary)<<"no map";}
        step(stays,1u);
        check(stays.map()==2&&stays.arrivals()==0&&has(stays.said(),"Map \"town\""),"a damaged map is named and not entered");
        step(stays,0u);check(stays.walker().y()==3,"and one walks on where one is");
        fs::remove_all(copy);

        // The table itself.
        const auto changed=[&](const char* column,std::int64_t v){
            auto bytes=[&]{std::ifstream in(fixture/moduleTablesName,std::ios::binary);return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)),{});}();
            auto tables=Tables::read(bytes);
            const_cast<Column*>(tables.find("exits")->find(column))->numbers[1]=v;
            return refusal([&]{Ways w(tables);});
        };
        check(changed("way",0).empty()&&has(changed("way",3),"in row 1")&&has(changed("map",5),"in row 1")&&has(changed("to_map",5),"in row 1")&&has(changed("wide",0),"in row 1")&&has(changed("facing_to",5),"in row 1"),
            "a way that is none is refused");
        check(Ways(Tables{}).size()==0,"a module without ways has none");
        std::cout<<"neutral_ways_contracts: "<<checks<<" checks, "<<walked.steps<<" steps of the reference through "<<walked.ways<<" ways\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"FAILED: "<<error.what()<<'\n';return 1;}
}
