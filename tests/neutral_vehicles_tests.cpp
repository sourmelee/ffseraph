// What one rides, sails and flies on a module's maps (src/neutral/vehicles.*, travel.*) against FFSentinel's
// tools/module_vehicles.py: after every deed of the same route one must be on the same square of the same map, in the
// same vehicle, and every vehicle must wait at the same place.
//
//   seraph_neutral_vehicles_tests FIXTURE ROUTE          the made-up module, and what the rule leaves to this side
//   seraph_neutral_vehicles_tests --route MODULE ROUTE   a module of the owner (private run)
#include "neutral/travel.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <set>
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
void step(Traveller& t,unsigned direction){
    t.tick(std::nullopt); // the key was let go
    t.tick(direction);
    while(t.walker().walking())t.tick(std::nullopt);
    while(t.changing())t.tick(std::nullopt);
}
void deed(Traveller& t,int what){
    if(what>=10)t.call(std::size_t(what-10));
    else if(what==4){t.ask();while(t.changing())t.tick(std::nullopt);}
    else step(t,unsigned(what));
}
std::string state(const Traveller& t,const Ways& ways){
    std::ostringstream out;
    const auto& w=t.walker();
    out<<t.map()<<' '<<w.x()<<' '<<w.y()<<' '<<w.facing()<<' '<<t.remembered()<<' '<<w.level()<<' '<<t.riding();
    for(const auto& one:t.fleet().all)out<<' '<<int(one.here)<<' '<<ways.row(one.map)<<' '<<one.x<<' '<<one.y;
    return out.str();
}
struct Gone {std::size_t deeds=0,ridden=0;std::set<int> in;};
// `anew`: another traveller where the module begins, for a deed 9.
Gone route(const Module& module,const fs::path& file,std::unique_ptr<Traveller>& t,const std::function<std::unique_ptr<Traveller>()>& anew){
    std::ifstream in(file);
    if(!in)throw std::runtime_error("There is no route "+file.u8string());
    const Ways ways(module.tables);
    Gone out;
    for(std::string line;std::getline(in,line);){
        const auto space=line.find(' ');
        if(space==std::string::npos)throw std::runtime_error("The route is damaged.");
        const auto before=state(*t,ways);
        if(line.substr(0,space)=="9")t=anew();else deed(*t,std::stoi(line));
        ++out.deeds;out.ridden+=t->riding()>=0;out.in.insert(t->riding());
        if(state(*t,ways)!=line.substr(space+1))
            throw std::runtime_error("Deed "+std::to_string(out.deeds)+" ("+line+"): before "+before+", here "+state(*t,ways)+". "+t->said());
    }
    return out;
}
}
int main(int argc,char** argv){
    try{
        if(argc==4&&std::string(argv[1])=="--route"){
            const auto began=std::chrono::steady_clock::now();
            const auto module=loadModule(fs::u8path(argv[2]));
            const auto anew=[&]{auto t=std::make_unique<Traveller>(module);t->setQuick(false);return t;};
            auto t=anew();
            const auto gone=route(module,fs::u8path(argv[3]),t,anew);
            std::cout<<module.module<<": "<<gone.deeds<<" deeds, "<<gone.ridden<<" of them in "<<gone.in.size()-gone.in.count(-1)<<" vehicles, each where the reference is ("
                     <<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-began).count()<<" ms)\n";
            return 0;
        }
        if(argc!=3)throw std::runtime_error("usage: seraph_neutral_vehicles_tests FIXTURE ROUTE   or   --route MODULE ROUTE");
        const auto module=loadModule(fs::u8path(argv[1]));
        {   // The route of the reference, with and without the pace of the vehicles.
            const auto plain=[&]{auto t=std::make_unique<Traveller>(module);t->setQuick(false);return t;};
            auto t=plain();
            const auto gone=route(module,fs::u8path(argv[2]),t,plain);
            check(gone.deeds==600&&gone.ridden>300&&gone.in.size()==8,"the route of the reference, deed for deed, in every vehicle");
            Game game;
            const auto played=[&]{game=Game{};auto t=std::make_unique<Traveller>(module);t->setGame(&game);return t;};
            auto other=played();
            route(module,fs::u8path(argv[2]),other,played);
            check(game.fleet.all.size()==7&&other->fleet().in==t->fleet().in,"with a game its fleet is the game's, and a pace changes no square");
        }
        const Vehicles vehicles(module.tables);
        const Ways ways(module.tables);
        check(vehicles.all().size()==7&&vehicles.all()[1].name=="Ship"&&vehicles.all()[3].becomes==4&&vehicles.all()[4].leavesByAsking,"the rows of the table");
        check(vehicles.called()==std::vector<std::size_t>({0,1,2,3,5,6}),"what an earlier one becomes is not called by itself");
        check(ways.at(0,5,0,false)==nullptr&&ways.at(0,5,0,false,0,{},2)&&!ways.at(0,5,0,false,0,{},1),"a way for vehicles is none for who walks, nor for another vehicle");
        check(ways.at(0,14,6,false,0,{},1,true)&&!ways.at(0,14,6,false,0,{},1,false),"a way of who walks is one for a vehicle that enters");

        // The ship waits off the coast: a step on board, off it goes twice as quick, a step ashore; it stays where it was.
        Traveller t(module);
        Whereabouts there{"coast",11,7,3,{}};
        t.goOn(there);
        const auto quay=t.render(320,240).rgba;
        check(t.riding()<0&&t.offer().empty(),"on foot beside the ship");
        t.tick(3u);
        check(t.riding()<0&&t.walker().walking(),"one walks on board, and is there at the end of the step");
        while(t.walker().walking())t.tick(std::nullopt);
        check(t.riding()==1&&t.walker().x()==12&&t.walker().y()==7&&t.arrived(),"on board");
        check(t.render(320,240).rgba!=quay,"and one sees the ship");
        int ticks=0;
        const int squares=t.walker().steps();
        while(t.walker().steps()<squares+2){t.tick(1u,true);++ticks;}
        check(ticks==walkSteps,"twice as quick as on foot (dash does not alter vehicle speed)");
        check(t.walker().x()==12&&t.walker().y()==9,"over the water");
        check(t.address().person==nullptr,"nobody is spoken to from a ship");
        while(t.walker().y()>7)step(t,0);
        const auto kept=t.whereabouts();
        const Fleet sails=t.fleet();
        step(t,2);
        check(t.riding()<0&&t.walker().x()==11&&t.fleet().all[1].map=="coast"&&t.fleet().all[1].x==12&&t.fleet().all[1].y==7,"ashore, and the ship waits");
        // A saved game: where one was, in the ship, with a module whose vehicles stand in another order.
        Game game;
        game.fleet=sails;
        std::swap(game.fleet.all[0],game.fleet.all[1]);game.fleet.in=0;
        game.fleet.all.push_back({"Something that is gone",true,"coast",1,1});
        Traveller again(module);
        again.setGame(&game);
        again.goOn(kept);
        check(again.riding()==1&&again.walker().x()==12&&again.walker().y()==7&&game.fleet.all.size()==7&&game.fleet.all[1].name=="Ship"&&game.fleet.in==1,"a game goes on in the ship, by its name");
        again.goOn({"cave",2,2,0,{}});
        check(again.riding()<0&&!game.fleet.all[1].here&&again.map()==3,"on a map where the ship goes nowhere one is on foot");
        // Through walls: nothing changes for a vehicle.
        t.goOn(there);t.setThroughWalls(true);step(t,3);
        check(t.riding()==1,"with open walls one still gets on board");
        step(t,3);step(t,3);
        check(t.riding()==1||t.map()!=0,"and the ship sails on");
        // The cheat says where it put the thing, or why it did not.
        Traveller called(module);
        check(has(called.call(0),"has it with it")&&called.fleet().all[0].here,"what is carried comes along");
        check(has(called.call(1),"waits "),"the ship waits somewhere");
        called.goOn({"cave",2,2,0,{}});
        check(has(called.call(1),"no place on this map"),"no ship in a cave");
        called.goOn({"coast",6,4,0,{}});
        check(has(called.offer(),"Balloon"),"what asking would do");
        check(called.ask()&&called.riding()==2&&has(called.call(1),"Get out"),"one gets out first");
        check(has(called.offer(),"get out"),"and how");
        // Damaged tables are refused with a sentence.
        const auto damaged=[&](const char* table,const char* column,std::int64_t value){
            auto broken=loadModule(fs::u8path(argv[1]));
            for(auto& tab:const_cast<std::vector<Table>&>(broken.tables.all()))if(tab.name==table)for(auto& c:tab.columns)if(c.name==column)c.numbers[1]=value;
            return refusal([&]{Vehicles v(broken.tables);});
        };
        check(has(damaged("vehicles","gets_in",3),"no vehicle is")&&has(damaged("vehicles","quick",0),"no vehicle is")&&has(damaged("vehicle_squares","by",128),"no vehicle is"),"a wrong number is refused");
        // Fast vehicles (quick > 1, including quick >= walkSteps): animation advances once per 30 Hz game tick
        // instead of stalling on column 0 or accelerating by `quick`.
        {
            Traveller fast(module);
            fast.goOn({"coast",11,7,3,{}});
            step(fast,3); // board Ship (quick=2) at (12,7)
            check(fast.riding()==1,"on board Ship (quick=2)");
            const auto shipFig=vehicles.all()[1].figure;
            seraph::ImagePixels coded{FigureSheet::width,FigureSheet::height,std::vector<std::uint8_t>(std::size_t(FigureSheet::width*FigureSheet::height)*4,0)};
            for(int row=0;row<3;++row)for(int col=0;col<3;++col)for(int y=0;y<FigureSheet::cell;++y)for(int x=0;x<FigureSheet::cell;++x){
                const auto p=(std::size_t(FigureSheet::first+FigureSheet::pitch*row+y)*std::size_t(FigureSheet::width)+std::size_t(FigureSheet::first+FigureSheet::pitch*col+x))*4;
                coded.rgba[p]=std::uint8_t(30+col);coded.rgba[p+1]=120;coded.rgba[p+2]=210;coded.rgba[p+3]=255;
            }
            fast.party().wear(shipFig,coded);
            const auto seenCol=[](const Traveller& tr){
                const auto v=tr.render(320,240);
                // Find any pixel with G=120, B=210 (our coded vehicle sheet).
                for(std::size_t i=0;i+3<v.rgba.size();i+=4)if(v.rgba[i+1]==120&&v.rgba[i+2]==210)return int(v.rgba[i])-30;
                throw std::runtime_error("coded vehicle pixel not visible");
            };
            check(seenCol(fast)==0,"stationary ship shows column 0");
            for(int tick=1;tick<=12;++tick){
                fast.tick(1u); // sail south over open water at quick=2 (4 squares in 12 ticks)
                const int expected=shipFig.walk[std::size_t((tick/shipFig.ticks)%int(shipFig.walk.size()))];
                check(seenCol(fast)==expected,"quick=2 vehicle animates at 1.0x 30 Hz cadence at tick "+std::to_string(tick));
            }
            // Diver has quick=8 (clamped to walkSteps=6, 1 full tile per tick): must still animate smoothly at 1.0x.
            fast.goOn({"coast",12,7,1,{}});
            // Put Diver (row 5) directly under the party by calling it and boarding.
            Traveller diver(module);
            diver.goOn({"coast",12,1,1,{}});
            // Board Balloon (row 2, quick=2) or test Diver (row 5, quick=8) directly via saved fleet.
            Game g;
            g.fleet=vehicles.begun(ways.files());
            g.fleet.in=5;g.fleet.all[5].here=true;g.fleet.all[5].map.clear();
            diver.setGame(&g);
            diver.goOn({"coast",12,7,1,{}});
            check(diver.riding()==5,"in Diver (quick=8, clamped to walkSteps=6)");
            const auto diverFig=vehicles.all()[5].figure;
            diver.party().wear(diverFig,coded);
            for(int tick=1;tick<=8;++tick){
                diver.tick(1u);
                const int expected=diverFig.walk[std::size_t((tick/diverFig.ticks)%int(diverFig.walk.size()))];
                check(seenCol(diver)==expected,"quick=6 vehicle animates at 1.0x instead of freezing on column 0 at tick "+std::to_string(tick));
            }
            diver.tick(std::nullopt);
            check(seenCol(diver)==0,"vehicle returns to column 0 on idle tick");
        }
        std::cout<<checks<<" checks of vehicles passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
}
