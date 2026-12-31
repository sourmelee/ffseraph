// Run seraph_neutral_prism_tests PATH_TO_PRISM_HALL. No files are written.
#include "neutral/core/battle.h"
#include "neutral/fights.h"
#include "neutral/menu.h"
#include "neutral/save.h"
#include "neutral/travel.h"
#include <iostream>
#include <stdexcept>

using namespace seraph::neutral;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void win(const Rules& rules,Game& game,const Waits& match,unsigned ap){
    auto battle=rules.fight(game,std::size_t(match.battle),17);
    for(int tick=0;tick<30000&&battle->end()==Battle::End::no;++tick){
        battle->tick(false);
        for(int i=0;i<200&&battle->act();++i)battle->take();
        if(battle->end()!=Battle::End::no)break;
        for(int who:battle->ready()){
            Order order;
            order.who=who;
            order.command=1; // Attack
            for(std::size_t i=0;i<battle->places();++i){
                auto foe=battle->at(i);
                if(foe.there&&foe.foe&&foe.hp>0){order.at=1u<<i;break;}
            }
            if(order.at)check(battle->order(order),"attack rejected");
        }
    }
    check(battle->end()==Battle::End::won,"sparring victory");
    check(battle->settle(game).points==ap,"battle AP");
    check(!battle->settle(game).points,"repeated settlement");
    Fights::win(game,match.mark);
    check(Fights::waits(game,match),"rematch");
    auto once=match;
    once.repeat=false;
    check(!Fights::waits(game,once),"ordinary battle repeated");
    std::cout<<"Win, "<<ap<<" AP and rematch available\n";
}
}
int main(int argc,char** argv){
    try{
        if(argc==3&&std::string(argv[1])=="--slate"){
            const auto m=loadModule(std::filesystem::u8path(argv[2]));
            Menu menu(m);
            const auto& r=menu.rules();
            auto& g=menu.game();
            Traveller visit(m);
            visit.setGame(&g);
            auto step=[&](unsigned direction){
                while(visit.changing())visit.tick(std::nullopt);
                visit.tick(direction);
                while(visit.walker().walking()||visit.changing())visit.tick(std::nullopt);
            };
            const Fights fights(m.tables);
            check(fights.all().size()==6&&visit.address().fight,"starting challenge");
            check(r.shops()&&r.shops()->count()==3,"shops");
            check(visit.go(0,4,6,0),"merchant");
            while(visit.changing())visit.tick(std::nullopt);
            const auto seller=visit.address().person;
            check(seller&&seller->shop==0&&menu.openShop(0),"no merchant");
            check(r.buy(g,r.shops()->goods(0).at(0),1).empty()&&g.gil==229,"buy fruit");
            check(visit.go(0,4,6,2),"chest");
            while(visit.changing())visit.tick(std::nullopt);
            const auto chest=visit.address().chest;
            check(chest&&!openChest(g,r,*chest).empty(),"chest contents");
            for(int i=1;i<=2;++i){
                check(visit.go(0,i==1?4:10,7,1),"side hall");
                step(1);
                check(visit.map()==i,"enter hall");
                step(1);
                check(visit.map()==0,"return home");
            }
            auto hero=[&]() -> Character& {return g.characters.at(0);};
            hero().hp=40;hero().mp=0;
            check(r.use(g,0,0).empty()&&hero().mp==40&&hero().hp==40,"MP remedy");
            check(r.use(g,1,0).empty()&&hero().hp==160,"HP remedy");
            hero().hp=0;
            check(!r.use(g,1,0).empty()&&r.use(g,6,0).empty()&&hero().hp==100,"revival");
            const auto stats=r.worth(g,0);
            bool mended=false;
            for(const auto& list:stats.abilities.lists)if(list.name=="magic"){
                for(const auto& spell:list.places)if(spell&&spell->number==2){
                    const int before=hero().mp;
                    check(r.cast(g,0,*spell,2,0,false).empty()&&hero().hp==240&&hero().mp==before-4,"field magic");
                    mended=true;
                }
            }
            check(mended,"initial healing materia");
            const auto practice=r.fight(g,0,17);
            Order pact;
            pact.who=1;pact.command=3;
            check(!practice->choices(1,pact).empty(),"pact command");
            r.heal(g,7);
            check(r.junction(g,0,0,0,hero()).empty()&&r.change(g,0,1).empty(),"junction and job");
            check(r.turn(g,0,0).empty(),"gear lesson");
            const unsigned ap[]={12,18,24,30,34,55};
            for(int i=0;i<6;++i){
                r.heal(g,7);
                win(r,g,fights.all()[i],ap[i]);
                if(i==0){
                    check(hero().learned.at(0)==12&&hero().jobs.at(1).level==1,"rank and lesson");
                    check(r.wear(g,0,1,3).empty()&&hero().chosen.at(0),"persistent lesson");
                }
            }
            check(hero().stones.at(0).points>=100&&hero().jobs.at(1).level==3,"stone and mastery");
            Played play;
            play.spot=visit.whereabouts();play.game=g;
            check(sameGame(g,decodeSave(m,r,encodeSave(m,r,play,1)).game),"slate save");
            std::cout<<"Slatewatch passed\n";
            return 0;
        }
        if(argc==3&&std::string(argv[1])=="--preset"){
            const auto m=loadModule(std::filesystem::u8path(argv[2]));
            Menu menu(m);
            const auto& r=menu.rules();
            auto& g=menu.game();
            check(!g.party.empty()&&g.party.front()>=0,"missing party");
            check(r.look()&&r.look()->others.size()==4,"courtyard styles");
            (void)menu.screen();
            Traveller visit(m);
            visit.setGame(&g);
            const bool slate=m.ruleset.name=="prism-slate";
            auto step=[&](unsigned direction){
                while(visit.changing())visit.tick(std::nullopt);
                visit.tick(std::nullopt);
                visit.tick(direction);
                while(visit.walker().walking()||visit.changing())visit.tick(std::nullopt);
            };
            for(int room=1;room<=2;++room){
                check(visit.go(0,slate?(room==1?4:10):(room==1?3:15),slate?7:9,1),"courtyard entry");
                step(1);
                check(visit.map()==room,"side room");
                step(1);
                check(visit.map()==0,"side room return");
            }
            for(int i=3;i<int(m.tables.table("maps").rows);++i){
                const int x=slate?(i==3?5:i==4?6:9):6+3*(i-3);
                check(visit.go(0,x,5,0),"portal entry");
                step(0);
                check(visit.map()==i,"visit imported map");
                check(visit.address().way,"return from imported map");
                while(visit.changing())visit.tick(std::nullopt);
                check(visit.map()==0&&visit.walker().x()==x&&visit.walker().y()==6,"portal landing");
            }
            if(m.tables.find("prism_jobs")){
                check(bool(r.jobs())==bool(m.tables.table("prism_jobs").rows),"jobs switch");
                check(bool(r.abilities())==bool(m.tables.table("prism_skills").rows),"learning switch");
                check(bool(r.junction())==bool(m.tables.table("prism_spells").rows),"junction switch");
                check(bool(r.stocks())==bool(r.junction()),"stocks switch");
                Played play;
                play.spot.map=m.startMap;
                play.game=g;
                if(r.jobs())r.jobs()->gain(play.game.characters.front(),10);
                const auto saved=decodeSave(m,r,encodeSave(m,r,play,1));
                check(sameGame(play.game,saved.game),"preset save");
            }
            if(r.actions()){
                const Fights fights(m.tables);
                for(const auto& fight:fights.all())
                    check(bool(r.fight(g,std::size_t(fight.battle),17)),"unavailable trainer");
            }
            std::cout<<"Preset launched, combat "<<bool(r.actions())<<"\n";
            return 0;
        }
        check(argc==2,"pass the Prism Hall module folder");
        const auto m=loadModule(std::filesystem::u8path(argv[1]));
        const Rules r(m.ruleset,m.tables);
        const Fights fights(m.tables);
        check(r.jobs()&&r.abilities()&&r.stones()&&r.junction()&&fights.all().size()>=2,"missing systems");
        Played play;
        play.spot.map=m.startMap;
        play.spot.x=9;play.spot.y=8;
        auto& g=play.game;
        g=r.newGame(1);
        auto hero=[&]() -> const Character& {return g.characters.at(0);};
        auto stat=[&](const char* name){return r.worth(g,0).values.at(std::size_t(r.values().need(name,"test")));};
        const auto initial=hero();
        const int hp=stat("hp");
        check(r.junction(g,0,0,0,initial).empty()&&stat("hp")==hp+180,"HP junction");
        check(r.automatic(g,0,0,hero()).empty()&&hero().junctions.at(2)==1,"automatic junction");
        check(r.change(g,0,1).empty()&&hero().job==1,"job selection");
        check(hero().worn==initial.worn&&hero().stones.at(0).kind==initial.stones.at(0).kind,"job changed gear");
        check(r.turn(g,0,0).empty()&&!r.turn(g,0,3).empty(),"worn and locked skills");
        win(r,g,fights.all()[0],4);
        check(hero().jobs.at(1).level==1&&hero().learned.at(0)==4,"job level and gear AP");
        check(hero().stones.at(0).points==initial.stones.at(0).points+4,"Materia AP");
        check(r.wear(g,0,1,1).empty()&&hero().chosen.at(0),"learned skill lost on equipment change");
        win(r,g,fights.all()[1],6);
        check(hero().jobs.at(1).level==2&&r.turn(g,0,3).empty(),"mastery skill");
        check(!r.turn(g,0,1).empty(),"Focus cap");
        check(r.change(g,0,2).empty()&&hero().chosen.at(3),"job mastery not retained");
        const auto restored=decodeSave(m,r,encodeSave(m,r,play,1));
        check(sameGame(g,restored.game)&&play.spot==restored.spot,"mixed save round trip");
        std::cout<<"Prism Hall progression and save passed\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
