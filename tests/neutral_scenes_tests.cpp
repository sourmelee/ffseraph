// Scenes on a module's maps (src/neutral/scenes.*, core/story.h) against
// FFSentinel's tools/module_scenes.py: after every step of the game everybody
// stands on the same square, the story is the same, the same scene has come as
// far and has asked for the same.
//
//   seraph_neutral_scenes_tests FIXTURE ROUTE          the made-up module, and what the rule leaves to this side
//   seraph_neutral_scenes_tests --route MODULE ROUTE   a module of the owner (private run)
#include "neutral/module.h"
#include "neutral/rules.h"
#include "neutral/save.h"
#include "neutral/scenes.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
using namespace seraph::neutral;
namespace fs=std::filesystem;
namespace {
int checks=0;
void check(bool ok,const std::string& what){++checks;if(!ok)throw std::runtime_error(what);}
bool has(const std::string& text,const std::string& part){return text.find(part)!=std::string::npos;}
template<class F> std::string refusal(F f){try{f();}catch(const std::exception& e){return e.what();}return {};}
std::uint32_t crc(const std::string& text){
    std::uint32_t c=~0u;
    for(const char letter:text){c^=std::uint8_t(letter);for(int k=0;k<8;++k)c=(c>>1)^(c&1?0xEDB88320u:0u);}
    return ~c;
}
int px(int square,int dots){return square*dots+dots/2;}
std::string numbers(const std::vector<int>& all){
    std::string out;
    for(const int n:all)out+=(out.empty()?"":" ")+std::to_string(n);
    return out;
}
struct Walked {std::size_t steps=0,inScenes=0,asked=0;std::set<int> scenes;Story story;};
Walked route(const Module& module,const fs::path& file){
    std::ifstream in(file);
    if(!in)throw std::runtime_error("There is no route "+file.u8string());
    Story story;
    Traveller t(module);
    std::set<int> marks;
    t.setOpened([&](int mark){return marks.count(mark)!=0;});
    StoryStage stage(module,t,story);
    Walked out;
    for(std::string line;std::getline(in,line);){
        std::istringstream words(line);
        int what=0,heard=0,map=0,x=0,y=0,walking=0,dark=0,number=0,clock=0,scene=0;unsigned facing=0;std::size_t kept=0,at=0,many=0;std::uint32_t sum=0,marked=0,log=0;
        if(!(words>>what>>heard>>map>>x>>y>>facing>>walking>>dark>>kept>>sum>>number>>clock>>scene>>at>>many>>marked>>log))throw std::runtime_error("The route is damaged.");
        int answer=-1;
        if(what==4){
            const auto found=stage.address();
            if(found.person)answer=found.person->row;
            if(found.chest){answer=-2-found.chest->row;marks.insert(found.chest->mark);}
        }else stage.tick(what<4?std::optional<unsigned>(unsigned(what)):std::nullopt);
        ++out.steps;
        out.inScenes+=stage.playing();out.asked+=stage.asked().size();
        if(stage.playing())out.scenes.insert(stage.row());
        const auto& w=t.walker();
        if(answer!=heard||t.map()!=map||w.x()!=x||w.y()!=y||w.facing()!=facing||w.progress()!=walking||t.darkness()!=dark||t.remembered()!=kept||crc(t.crowd().state())!=sum||
           story.number!=number||story.clock!=clock||stage.row()!=scene||stage.at()!=at||story.marks.size()!=many||crc(numbers(story.marks))!=marked||crc(stage.log())!=log)
            throw std::runtime_error("Step "+std::to_string(out.steps)+" ("+line+"): here "+std::to_string(answer)+" map "+std::to_string(t.map())+" "+std::to_string(w.x())+","+std::to_string(w.y())+
                " facing "+std::to_string(w.facing())+" "+std::to_string(w.progress())+" "+std::to_string(t.darkness())+", "+std::to_string(t.remembered())+" remembered; story "+std::to_string(story.number)+", clock "+
                std::to_string(story.clock)+", scene "+std::to_string(stage.row())+" at "+std::to_string(stage.at())+", marks "+numbers(story.marks)+", \""+stage.log()+"\"; everybody: "+t.crowd().state());
    }
    out.story=story;
    return out;
}
}
int main(int argc,char** argv){
    try{
        if(argc==4&&std::string(argv[1])=="--route"){
            const auto module=loadModule(fs::u8path(argv[2]));
            const auto walked=route(module,fs::u8path(argv[3]));
            std::cout<<module.module<<": "<<walked.steps<<" steps of the game, "<<walked.inScenes<<" of them in "<<walked.scenes.size()<<" scenes, which asked for "<<walked.asked<<" things; the story comes to "<<walked.story.number<<", everybody where the reference has them\n";
            return 0;
        }
        if(argc!=3)throw std::runtime_error("usage: seraph_neutral_scenes_tests FIXTURE ROUTE   or   --route MODULE ROUTE");
        const auto module=loadModule(fs::u8path(argv[1]));
        const auto walked=route(module,fs::u8path(argv[2]));
        check(walked.steps==4000&&walked.scenes==std::set<int>({0,1,2,3,4,5})&&walked.story.number==3&&walked.asked>25,"the route of the reference, everybody square for square, every scene as far");

        // The story in a saved game, and who is there when it goes on.
        const Rules rules(module.ruleset,module.tables);
        auto game=rules.newGame();
        check(!game.story.begun(),"a new game has no story yet");
        const auto without=encodeSave(module,rules,{game,{},0,""},0);
        game.story.number=2;game.story.mark(20);game.story.mark(3);game.story.mark(20);game.story.clock=95;
        check(game.story.marks==std::vector<int>({3,20}),"marks once and in their order");
        const auto back=decodeSave(module,rules,encodeSave(module,rules,{game,{},0,""},0)).game;
        check(back.story==game.story&&sameGame(back,game)&&!sameGame(back,decodeSave(module,rules,without).game),"the story is saved");
        {
            auto bad=game;bad.story.marks={5,5};
            check(has(refusal([&]{decodeSave(module,rules,encodeSave(module,rules,{bad,{},0,""},0));}),"story cannot be right"),"a list of marks that is none is refused");
        }
        Traveller t(module);
        t.setGame(&game);
        StoryStage stage(module,t,game.story);
        t.goOn({"village",6,5,1,{}});stage.goOn();
        check(!stage.playing()&&t.crowd().where(5)&&!t.crowd().where(4)&&!t.crowd().where(0)&&t.crowd().where(6)&&!t.crowd().where(12),"whom the story has on the map");
        stage.tick(std::nullopt);
        check(!stage.playing()&&game.story.clock==94,"a game that goes on comes to no map, its countdown goes on");
        for(int k=0;k<93;++k)stage.passes();
        check(game.story.clock==1&&clockWords(1)=="0:01"&&clockWords(30)=="0:01"&&clockWords(31)=="0:02"&&clockWords(600*30)=="10:00","while others play the countdown goes on");
        stage.passes();
        check(stage.runOut(),"it has run out");
        stage.tick(std::nullopt);
        check(stage.playing()&&stage.row()==5&&!stage.runOut()&&game.story.clock==-1,"and a scene is told, once");

        // A pose: a cell of the sheet, until who holds it looks or stands again.
        {
            const Residents residents(module.tables);
            Crowd crowd(module.folder,module.tables,residents,0,1,t.walker().map(),[](int,int,unsigned,int){return true;},[](int,int,int){return false;});
            crowd.stand(10,3,3,1);
            const auto cell=[&]{for(const auto& one:crowd.shown())if(one.px==3*t.walker().map().dots+t.walker().map().dots/2&&one.py==px(3,t.walker().map().dots))return std::array{one.cell.row,one.cell.column,int(one.cell.mirrored)};return std::array{-1,-1,-1};};
            crowd.pose(10,19,true);
            check(cell()==std::array{3,4,1},"who kneels, turned over");
            crowd.look(10,0);
            check(cell()==std::array{1,0,0},"and looks up again");
            crowd.pose(10,25,false);crowd.stand(10,3,3,1);
            check(cell()==std::array{0,0,0},"and stands");
        }

        // A way that waits for the story.
        const Ways ways(module.tables);
        check(!ways.at(0,12,1,true)&&ways.at(0,12,1,true,0,game.story),"a way that is no way yet");

        // What a scene asks of the rules.
        using Does=SceneStep::Does;
        SceneStep step;
        const auto ask=[&](Does does,int a,int b=0){step.does=does;step.a=a;step.b=b;return fulfil(game,rules,step);};
        const auto many=rules.bag()->count(game,1);
        check(ask(Does::give,1,2)&&rules.bag()->count(game,1)==many+2&&ask(Does::give,9999,1),"something for the bag");
        check(ask(Does::part,0)&&game.party.front()==0,"the last one stays");
        check(ask(Does::join,0)&&std::count(game.party.begin(),game.party.end(),0)==1&&ask(Does::join,500),"nobody joins twice");
        check(!ask(Does::sound,0)&&!ask(Does::battle,0)&&!ask(Does::shake,1),"the rest is for whoever shows the game");

        // The picture.
        Effects e;
        check(!e.dark()&&!e.flash().alpha&&e.trembles()==std::array{0,0}&&!e.middle(100,100,32),"nothing happens to it");
        step.does=Does::fade;step.a=10;step.b=1;e.ask(step);
        check(e.dark()==0,"it goes dark");for(int k=0;k<5;++k)e.tick();check(e.dark()==127,"slowly");for(int k=0;k<50;++k)e.tick();check(e.dark()==255,"and stays dark");
        step.b=0;e.ask(step);check(e.dark()==255,"it comes back");for(int k=0;k<10;++k)e.tick();check(e.dark()==0,"slowly");
        step.a=0;step.b=1;e.ask(step);check(e.dark()==255,"dark at once");e.clear();check(e.dark()==0,"a new game is not");
        step.does=Does::flash;step.a=4;step.b=0xFF4020;e.ask(step);
        check(e.flash().red==0xFF&&e.flash().green==0x40&&e.flash().blue==0x20&&e.flash().alpha==255,"red");for(int k=0;k<4;++k)e.tick();check(!e.flash().alpha,"and gone");
        step.does=Does::shake;step.a=6;step.b=2;e.ask(step);int far=0;for(int k=0;k<6;++k){far=std::max(far,std::abs(e.trembles()[0]));e.tick();}check(far==2&&e.trembles()==std::array{0,0},"it trembles");
        step.does=Does::view;step.a=10;step.x=2;step.y=1;e.ask(step);check(e.middle(16,16,32)==std::array{16,16},"from the party");for(int k=0;k<5;++k)e.tick();check(e.middle(16,16,32)==std::array{48,32},"on the way");
        for(int k=0;k<9;++k)e.tick();check(e.middle(16,16,32)==std::array{80,48},"there");step.a=-1;e.ask(step);check(!e.middle(16,16,32),"and back");

        // What the format does not allow is refused by name.
        const auto refused=[&](const std::string& table,const std::string& column,std::size_t row,int value,const std::string& text=""){
            auto tables=module.tables;
            auto& c=const_cast<Column&>(*tables.find(table)->find(column));
            if(text.empty())c.numbers.at(row)=value;else c.texts.at(row)=text;
            return refusal([&]{Scenes s(tables);});
        };
        check(has(refused("scenes","begins",1,7),"row 1")&&has(refused("scenes","map",0,9),"row 0")&&has(refused("scene_steps","does",2,0,"dance"),"\"dance\"")&&
              has(refused("scene_steps","scene",0,99),"row 0")&&has(refused("scene_steps","a",4,50),"row 4")&&has(refused("map_changes","map",0,5),"map_changes"),"what cannot be is refused");
        check(Scenes(Tables{}).all().empty()&&!Scenes(Tables{}).change({},0),"a module without the tables has no scenes");
        const Scenes all(module.tables);
        Story then;
        check(all.change(then,0)&&all.change(then,0)->peace&&all.change(then,0)->battleSong==4&&all.change(then,0)->song==-2&&!all.change(then,1),"a map as a new game has it");
        then.number=3;check(all.change(then,0)&&!all.change(then,0)->peace&&all.change(then,0)->song==-1,"and later");
        std::cout<<"scenes of modules: "<<checks<<" checks, "<<walked.steps<<" steps with the reference, "<<walked.inScenes<<" of them in scenes\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"after "<<checks<<" checks: "<<error.what()<<'\n';return 1;}
}
