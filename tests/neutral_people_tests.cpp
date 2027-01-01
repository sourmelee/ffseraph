// People and chests on a module's maps (src/neutral/people.*, travel.*)
// against FFSentinel's tools/module_people.py: after every step of the game
// everybody stands on the same square, looks the same way and has come as far
// on the way to the next one, and the same answer when the player asks.
//
//   seraph_neutral_people_tests FIXTURE ROUTE        the made-up module, and what the rule leaves to this side
//   seraph_neutral_people_tests --route MODULE ROUTE   a module of the owner (private run)
//   seraph_neutral_people_tests --seams FIXTURE ROUTE   the made-up module of maps one walks round and of levels: the route, the reader, the pictures
#include "neutral/module.h"
#include "neutral/rules.h"
#include "neutral/save.h"
#include "neutral/speech.h"
#include "neutral/travel.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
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
bool has(const std::string& text,const std::string& part){return text.find(part)!=std::string::npos;}
template<class F> std::string refusal(F f){try{f();}catch(const std::exception& e){return e.what();}return {};}
std::uint32_t crc(const std::string& text){
    std::uint32_t c=~0u;
    for(const char letter:text){c^=std::uint8_t(letter);for(int k=0;k<8;++k)c=(c>>1)^(c&1?0xEDB88320u:0u);}
    return ~c;
}
struct Walked {std::size_t steps=0,ways=0,spoken=0,chests=0;};
Walked route(const Module& module,const fs::path& file){
    std::ifstream in(file);
    if(!in)throw std::runtime_error("There is no route "+file.u8string());
    Traveller t(module);
    std::set<int> marks;
    t.setOpened([&](int mark){return marks.count(mark)!=0;});
    Walked out;
    for(std::string line;std::getline(in,line);){
        std::istringstream words(line);
        int what=0,heard=0,map=0,x=0,y=0,walking=0,dark=0;unsigned facing=0;std::size_t kept=0;std::uint32_t sum=0;
        if(!(words>>what>>heard>>map>>x>>y>>facing>>walking>>dark>>kept>>sum))throw std::runtime_error("The route is damaged.");
        int level=0;words>>level; // said only where it is not the first
        int answer=-1;
        if(what==4){
            const auto found=t.address();
            if(found.person){answer=found.person->row;++out.spoken;}
            if(found.chest){answer=-2-found.chest->row;marks.insert(found.chest->mark);++out.chests;}
        }else t.tick(what<4?std::optional<unsigned>(unsigned(what)):std::nullopt);
        ++out.steps;
        const auto& w=t.walker();
        if(answer!=heard||t.map()!=map||w.x()!=x||w.y()!=y||w.level()!=level||w.facing()!=facing||w.progress()!=walking||t.darkness()!=dark||t.remembered()!=kept||crc(t.crowd().state())!=sum)
            throw std::runtime_error("Step "+std::to_string(out.steps)+" ("+line+"): here "+std::to_string(answer)+" map "+std::to_string(t.map())+" "+std::to_string(w.x())+","+std::to_string(w.y())+
                " level "+std::to_string(w.level())+" facing "+std::to_string(w.facing())+" "+std::to_string(w.progress())+" "+std::to_string(t.darkness())+", "+std::to_string(t.remembered())+" remembered; everybody: "+t.crowd().state());
    }
    out.ways=std::size_t(t.arrivals());
    return out;
}
// A map one walks round has no edge to be seen: with everything on it moved round, a figure moved as far sees the same.
void seams(const Module& module){
    std::ifstream in(module.folder/"maps"/"isle.map",std::ios::binary);
    const std::vector<std::uint8_t> packed((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    auto isle=ModuleMap::read(packed);
    check(isle.round==3&&isle.edges[0].paceX==8&&isle.layers.size()==2,"a map one walks round both ways, with a layer that goes slower");
    const auto far=isle.behind;const auto flicker=isle.moving;
    check(far.pictures==3&&far.ticks==8&&far.driftX==1&&far.edge.paceX==4&&far.name=="waves"&&flicker.size()==1&&flicker[0].pictures==2,"waves behind it, and a tile that moves");
    for(auto& e:isle.edges)e=ModuleMap::Edge{3,16,16};
    isle.behind={};isle.moving.clear();
    const auto figure=figureOfCharacter(module.tables,0);
    const auto same=[](const seraph::ImagePixels& a,const seraph::ImagePixels& b,int right){ // b is a, looked at from so many dots further to the right
        for(int y=0;y<a.height;++y)if(!std::equal(a.rgba.begin()+std::ptrdiff_t(y*a.width+right)*4,a.rgba.begin()+std::ptrdiff_t(y+1)*a.width*4,b.rgba.begin()+std::ptrdiff_t(y)*b.width*4))return false;
        return true;
    };
    {
        // What lies behind goes at its own pace and does not jump where the map begins again; it drifts, and its pictures come round.
        auto bare=isle;
        for(auto& layer:bare.layers)std::fill(layer.begin(),layer.end(),std::uint16_t(0));
        std::fill(bare.levels[0].walls.begin(),bare.levels[0].walls.end(),ModuleMap::wallFree);
        for(const int pace:{0,4,16,24}){
            auto land=bare;land.behind=far;land.behind.pictures=1;land.behind.driftX=0;land.behind.edge.paceX=pace;
            const auto tall=[&]{auto one=figureSheet(module.folder,figure.name);std::fill(one.rgba.begin(),one.rgba.end(),std::uint8_t(0));return one;}();
            Walker w(module.folder,land,figure);w.wear(figure,tall);
            auto before=w.render(200,100);int moved=0;
            for(int k=0;k<walkSteps*land.width*2;++k){
                w.tick(3u);const auto now=w.render(200,100);
                int by=0;while(by<12&&!same(before,now,by))++by;
                check(by<=(pace*6+15)/16,"what lies behind goes on without a jump");moved+=by;before=now;
            }
            check(std::abs(moved-land.width*2*land.dots*pace/16)<=1,"and as far as its pace says: "+std::to_string(moved));
        }
        auto land=bare;land.behind=far;
        Walker w(module.folder,land,figure);
        const auto first=w.render(200,100);
        for(int k=0;k<4;++k)w.tick(std::nullopt);
        check(w.render(200,100).rgba!=first.rgba,"it drifts");
        for(int k=4;k<48;++k)w.tick(std::nullopt);
        check(w.render(200,100).rgba==first.rgba,"after 48 steps it has drifted its whole width, and its three pictures have come round twice");
    }
    {
        auto land=isle;land.moving=flicker;
        Walker w(module.folder,land,figure);
        const auto first=w.render(200,100);
        for(int k=0;k<19;++k)w.tick(std::nullopt);
        check(w.render(200,100).rgba==first.rgba,"a tile is seen as long as the map says");
        w.tick(std::nullopt);
        check(w.render(200,100).rgba!=first.rgba,"then its next picture");
        for(int k=20;k<40;++k)w.tick(std::nullopt);
        check(w.render(200,100).rgba==first.rgba,"and then the first again");
        ModuleMap::Moving one{260,4,3,false},back{260,4,3,true};
        std::string round,forth;
        for(unsigned k=0;k<24;k+=3){round+=char('a'+one.after(k)-260);forth+=char('a'+back.after(k+2)-260);}
        check(round=="abcdabcd"&&forth=="abcdcbab","round, and back and forth");
    }
    const auto moved=[&](int right,int down){
        auto m=isle;
        for(int y=0;y<m.height;++y)for(int x=0;x<m.width;++x){
            const auto to=m.at((x+right)%m.width,(y+down)%m.height),from=isle.at(x,y);
            for(std::size_t l=0;l<m.layers.size();++l)m.layers[l][to]=isle.layers[l][from];
            m.levels[0].walls[to]=isle.levels[0].walls[from];
        }
        m.startX=(isle.startX+right)%m.width;m.startY=(isle.startY+down)%m.height;
        return m;
    };
    int pictures=0,over=0;
    for(const auto [right,down]:{std::pair{0,0},std::pair{5,3},std::pair{isle.width-isle.startX,isle.height-isle.startY},std::pair{1,isle.height-1}}){
        const auto land=moved(right,down);
        Walker here(module.folder,isle,figure),there(module.folder,land,figure);
        const auto other=FigureSheet::walking(1,0);
        const auto sheet=figureSheet(module.folder,figure.name);
        std::uint32_t dice=77;
        for(int k=0;k<900;++k){
            if(k%24==0)dice=dice*1664525u+1013904223u;
            const auto d=std::optional<unsigned>(dice>>28&3);
            const auto x=there.x(),y=there.y();
            here.tick(d);there.tick(d);
            over+=std::abs(there.x()-x)>1||std::abs(there.y()-y)>1;
            check((here.x()+right)%isle.width==there.x()&&(here.y()+down)%isle.height==there.y(),"walks to the same squares");
            if(k%5)continue;
            const auto at=[&](int moveX,int moveY){return Shown{&sheet,other,((3+moveX)%isle.width)*isle.dots+16,((2+moveY)%isle.height)*isle.dots+16,0};};
            const Patch lid{2,2,1},lidThere{(2+right)%isle.width,(2+down)%isle.height,1};
            check(here.render(400,300,{at(0,0)},{lid}).rgba==there.render(400,300,{at(right,down)},{lidThere}).rgba,"sees the same");
            ++pictures;
        }
    }
    check(pictures==720&&over>10,"walked over the seam");
    // The reader refuses what the format does not know, with its own sentence, and never reads past the end.
    for(const char* name:{"isle","strip","bridge"}){
        std::ifstream file(module.folder/"maps"/(std::string(name)+".map"),std::ios::binary);
        const std::vector<std::uint8_t> whole((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
        check(ModuleMap::read(whole).levels.size()==(std::string(name)=="isle"?1u:2u),"its levels");
        for(std::size_t i=0;i<whole.size();++i)for(const std::uint8_t flip:{0x01,0x04,0x08,0x80,0xFF}){
            auto bad=whole;bad[i]^=flip;
            const auto why=refusal([&]{ModuleMap::read(bad);});
            check(why.empty()||has(why,"The module's map is damaged"),"a damaged map has its own sentence");
        }
        for(std::size_t size=0;size<whole.size();++size)
            check(!refusal([&]{ModuleMap::read(std::vector<std::uint8_t>(whole.begin(),whole.begin()+std::ptrdiff_t(size)));}).empty(),"a cut-off map is refused");
    }
}
std::size_t different(const seraph::ImagePixels& a,const seraph::ImagePixels& b){
    std::size_t n=0;
    for(std::size_t i=0;i<a.rgba.size();i+=4)n+=!std::equal(a.rgba.begin()+std::ptrdiff_t(i),a.rgba.begin()+std::ptrdiff_t(i)+4,b.rgba.begin()+std::ptrdiff_t(i));
    return n;
}
}
int main(int argc,char** argv){
    try{
        if(argc==4&&std::string(argv[1])=="--route"){
            const auto began=std::chrono::steady_clock::now();
            const auto module=loadModule(fs::u8path(argv[2]));
            const auto walked=route(module,fs::u8path(argv[3]));
            std::cout<<module.module<<": "<<walked.steps<<" steps of the game through "<<walked.ways<<" ways, "<<walked.spoken<<" times spoken to somebody, "<<walked.chests<<" chests, everybody where the reference has them ("
                     <<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-began).count()<<" ms)\n";
            return 0;
        }
        if(argc==4&&std::string(argv[1])=="--seams"){
            const auto module=loadModule(fs::u8path(argv[2]));
            const auto walked=route(module,fs::u8path(argv[3]));
            check(walked.steps==6000&&walked.ways>60&&walked.spoken>50&&walked.chests==5,"the route of the reference, over the edges and on both levels");
            seams(module);
            std::cout<<module.module<<": "<<walked.steps<<" steps of the reference's route, "<<checks<<" checks\n";
            return 0;
        }
        if(argc!=3)throw std::runtime_error("usage: seraph_neutral_people_tests FIXTURE ROUTE   or   --route MODULE ROUTE");
        const auto module=loadModule(fs::u8path(argv[1]));
        const auto walked=route(module,fs::u8path(argv[2]));
        check(walked.steps==4000&&walked.ways>10&&walked.spoken>20&&walked.chests==5,"the route of the reference, everybody square for square");

        const Residents all(module.tables);
        check(all.people().size()==10&&!all.people()[5].there&&Traveller(module).crowd().size()==7&&all.chests().size()==5&&all.on(1).size()==2&&all.chestsOn(0).size()==3,"those that are there in a new game");
        check(all.people()[1].figure==-1&&!all.people()[1].turns&&all.people()[1].says==std::vector<int>{1}&&all.line(1).speaker.empty()&&has(all.line(1).text,"a well"),"a well that is asked");

        // Chests: into the bag and the purse, once; what does not fit stays.
        const Rules rules(module.ruleset,module.tables);
        auto game=rules.newGame();
        const auto chest=[&](int mark){for(const auto& c:all.chests())if(c.mark==mark)return c;throw std::runtime_error("no such chest");};
        check(openChest(game,rules,chest(0))=="Found Lamp x 3."&&rules.bag()->count(game,1)==3&&chestOpened(game,0)&&!chestOpened(game,1),"three of a thing");
        check(openChest(game,rules,chest(0))=="It is empty."&&rules.bag()->count(game,1)==3,"only once");
        check(has(openChest(game,rules,chest(2)),"no room for Lamp")&&rules.bag()->count(game,1)==3&&!chestOpened(game,2),"what does not fit stays in it, all of it");
        check(openChest(game,rules,chest(1))=="Found 250 gil."&&game.gil==250&&openChest(game,rules,chest(5))=="It is empty."&&chestOpened(game,5),"gil, and nothing");
        game.gil=0xFFFFFFF0u;auto rich=chest(1);rich.mark=40;openChest(game,rules,rich);check(game.gil==0xFFFFFFFFu,"the purse never runs over");
        check(game.opened==std::vector<int>({0,1,5,40}),"the marks in their order");
        {
            const auto back=decodeSave(module,rules,encodeSave(module,rules,{game,{},0,""},0)).game;
            check(back.opened==game.opened&&sameGame(back,game),"they are saved");
            auto bad=game;bad.opened={5,1};
            check(has(refusal([&]{decodeSave(module,rules,encodeSave(module,rules,{bad,{},0,""},0));}),"a chest cannot be right"),"a list that is none is refused");
        }

        // What one sees: a chest opened, somebody who turns round, and who is in front.
        Traveller t(module);
        bool open=false;
        t.setOpened([&](int){return open;});
        const auto shut=t.render(448,288);
        open=true;
        check(different(shut,t.render(448,288))>50,"an opened chest is drawn opened");
        open=false;
        check(different(shut,t.render(448,288))==0&&different(shut,t.walker().render(448,288))>1000,"and without people and chests the map is another picture");

        // Somebody in the way, and through them with the cheat.
        const auto step=[&](unsigned d){t.tick(std::nullopt);t.tick(d);while(t.walker().walking())t.tick(std::nullopt);while(t.changing())t.tick(std::nullopt);};
        step(0);step(0);step(0);step(0);step(0);
        check(t.map()==1&&t.walker().x()==3&&t.walker().y()==4,"into the shop");
        step(0);step(2);
        check(t.walker().x()==2&&t.walker().y()==3,"before the counter");
        step(0);
        check(t.walker().blocked(),"which is a closed square");
        const auto said=t.address();
        check(said.person&&said.person->row==7&&said.person->says.size()==2&&all.line(said.person->says[1]).speaker=="The keeper","the keeper answers over it");
        t.tick(std::nullopt);
        check(!t.address().way&&t.address().person,"and again");
        check(!t.crowd().taken(3,3,0)&&t.crowd().taken(2,1,0)&&t.crowd().taken(5,3,0),"who and what stands in the way");

        // What is said, on every screen, in every look and both widths of letters: all of it, in its order, inside its window.
        std::vector<Line> spoken;
        for(const auto& p:all.people())for(const int line:p.says)spoken.push_back(all.line(line));
        std::string long_="A",kana;
        for(int i=0;i<90;++i){long_+=i%7?"w":"m";kana+=i%2?"\xE3\x81\x82":"\xE3\x82\xA4";}
        spoken.push_back({"Somebody with a rather long name","One line.\nAnother one, which goes on and on until it does not fit into the window any more, however wide the screen is, and then a word "+long_+" that fits nowhere, and an end."});
        spoken.push_back({"",kana});spoken.push_back({"",""});
        const auto letters=[](std::string t){t.erase(std::remove_if(t.begin(),t.end(),[](char c){return c==' '||c=='\n';}),t.end());return t;};
        std::string whole;
        for(const auto& line:spoken)whole+=letters(line.text);
        int windows=0;
        for(int look=0;look<3;++look)for(const auto& size:{std::array<int,2>{640,360},{853,480},{640,480},{1280,480},{480,272},{400,240},{320,240},{360,780},{540,1170}})for(const int wide:{6,8}){
            seraph::PartyPageStyle style;
            style.look=look;style.width=size[0];style.height=size[1];style.step=wide==6?15:14;
            style.measure=[wide](const std::string& t){int n=0;for(const unsigned char c:t)n+=(c&0xC0)!=0x80;return n*wide;};
            const auto pages=speechPages(style,spoken);
            std::string read;
            for(std::size_t i=0;i<pages.size();++i){
                const auto p=speechWindow(style,pages[i],i+1<pages.size());
                const auto where="look "+std::to_string(look)+" "+std::to_string(size[0])+"x"+std::to_string(size[1])+" font "+std::to_string(wide)+" page "+std::to_string(i);
                check(p.windows.size()==1&&p.windows[0][0]>=0&&p.windows[0][1]>=size[1]/3&&p.windows[0][0]+p.windows[0][2]<=size[0]&&p.windows[0][1]+p.windows[0][3]<=size[1],where+": the window lies below, on the screen");
                check(p.scrollArrows.size()==(i+1<pages.size()?1u:0u),where+": the sign that more comes");
                std::size_t n=0;
                for(const auto& t:p.text){
                    check(style.measure(t.text)<=t.width&&t.x>=p.windows[0][0]&&t.x+style.measure(t.text)<=p.windows[0][0]+p.windows[0][2]&&t.y>=p.windows[0][1]&&t.y+style.step<=p.windows[0][1]+p.windows[0][3],where+": cut: "+t.text);
                    if(n++||pages[i].speaker.empty())read+=letters(t.text);
                }
                ++windows;
            }
            for(const std::size_t cursor:{0,2}){ // a question over the map
                const std::vector<std::string> answers{"Load a saved game","New game","List of modules"};
                const auto p=questionWindow(style,"What now, after all that has happened on the way to the reactor?",answers,cursor);
                check(p.windows.size()==1&&p.members.size()==3&&p.selections.size()==1&&p.answers.empty(),"a question has a line for each answer");
                const auto& w=p.windows[0];
                for(const auto& one:p.members)check(one.rect[0]>=w[0]&&one.rect[1]>=w[1]&&one.rect[0]+one.rect[2]<=w[0]+w[2]&&one.rect[1]+one.rect[3]<=w[1]+w[3],"the answers lie in the window");
                for(const auto& t:p.text)check(style.measure(t.text)<=t.width,"cut: "+t.text);
                check(w[0]>=0&&w[1]>=0&&w[0]+w[2]<=size[0]&&w[1]+w[3]<=size[1],"the question lies on the screen");
            }
            check(read==whole,"look "+std::to_string(look)+" "+std::to_string(size[0])+"x"+std::to_string(size[1])+": not all is said, or not in its order");
        }

        // The tables themselves.
        const auto changed=[&](const char* table,const char* column,std::int64_t v){
            auto bytes=[&]{std::ifstream in(fs::u8path(argv[1])/moduleTablesName,std::ios::binary);return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)),{});}();
            auto tables=Tables::read(bytes);
            const_cast<Column*>(tables.find(table)->find(column))->numbers[1]=v;
            return refusal([&]{Residents r(tables);});
        };
        check(changed("people","facing",3).empty()&&has(changed("people","facing",4),"in row 1")&&has(changed("people","moves",2),"in row 1")&&has(changed("people","pause",0),"in row 1")&&
              has(changed("people","pace",0),"in row 1")&&has(changed("people","x",5000),"in row 1")&&has(changed("chests","mark",-1),"in row 1")&&has(changed("chests","count",0),"in row 1")&&
              has(changed("people","says",8),"a line in row")&&has(changed("people","over",9),"in row 1")&&has(changed("people","keeps",-1),"in row 3 that no map has"),"somebody who cannot be is refused");
        {
            auto healer=module.tables;
            auto& people=*const_cast<Table*>(healer.find("people"));
            check(Residents(healer).people()[0].heals==0,"nobody heals where nothing says so");
            auto column=*people.find("over");
            column.name="heals";column.numbers.assign(people.rows,3);people.columns.push_back(column);
            check(Residents(healer).people()[0].heals==3,"a spring heals");
            people.columns.back().numbers[1]=8;
            check(has(refusal([&]{Residents r(healer);}),"in row 1"),"what cannot be healed is refused");
        }
        {
            // Whoever keeps to certain squares keeps to squares of their map.
            const Residents all(module.tables);
            ModuleMap land;land.width=14;land.height=9;land.sheets.resize(1);
            const auto gathered=[&]{return refusal([&]{Crowd(module.folder,module.tables,all,0,0,land,[](int,int,unsigned,int){return true;},[](int,int,int){return false;});});};
            check(gathered().empty(),"the village has its people");
            land.height=6;
            check(has(gathered(),"in row 3 that its map does not have"),"a square beyond the map is refused");
        }
        check(Residents(Tables{}).people().empty(),"a module without the tables has nobody");
        // NPC walking & treading animation parity with regular FFSeraph: continuous 30 Hz phase with no tile-boundary jolt
        // or (x+y)%2 parity skew, and 1.0x treading cadence (matching figures.json ticks / FFD 0x45).
        {
            const auto fig=figureOf(module.tables,std::size_t(all.people()[2].figure));
            const auto shownCol=[&](const Crowd& c,int px,int py){
                for(const auto& s:c.shown())if(s.px==px&&s.py==py)return s.cell.column;
                throw std::runtime_error("NPC not found in shown()");
            };
            Traveller tv(module);
            auto& crowd=tv.people();
            const int dots=tv.walker().map().dots;
            // Stage non-treading person 2 across 4 squares east at pace=12 (48 ticks): exact 30 Hz walk cycle with no jolts.
            crowd.stand(2,1,3,3);
            const Sent walkEast{{2,Goes{5,3,false,12}}};
            for(int tick=1;tick<=48;++tick){
                crowd.staged(walkEast);
                const auto w=crowd.where(2);
                check(w.has_value(),"staged NPC stays present");
                const int expectedPx=w->x*dots+dots/2+(w->walking?dots*(tick%12)/12:0);
                const int expectedCol=fig.walk[std::size_t((tick/fig.ticks)%int(fig.walk.size()))];
                check(shownCol(crowd,expectedPx,3*dots+dots/2)==expectedCol,"staged NPC walk parity at tick "+std::to_string(tick));
            }
            // First tick after arrival with no further destination returns to standing column 0 (non-treading NPC).
            crowd.staged({});
            check(shownCol(crowd,5*dots+dots/2,3*dots+dots/2)==0,"staged non-treading NPC returns to idle column 0 after stopping");
            // Treading person 0 (treads=1): advances at 1.0x 30 Hz rate (ticks ticks per pose, not 2*ticks) while standing.
            const auto tfig=figureOf(module.tables,std::size_t(all.people()[0].figure));
            Traveller tv2(module);
            tv2.people().stand(0,2,2,1);
            check(shownCol(tv2.crowd(),2*dots+dots/2,2*dots+dots/2)==tfig.walk[0],"treading NPC begins on first walk pose");
            for(int tick=1;tick<=24;++tick){
                tv2.people().staged({});
                const int expectedCol=tfig.walk[std::size_t((tick/tfig.ticks)%int(tfig.walk.size()))];
                check(shownCol(tv2.crowd(),2*dots+dots/2,2*dots+dots/2)==expectedCol,"treading NPC advances at 1.0x rate at tick "+std::to_string(tick));
            }
        }
        std::cout<<"neutral_people: "<<checks<<" checks, "<<walked.steps<<" steps of the reference through "<<walked.ways<<" ways, "<<walked.spoken<<" answers, "<<walked.chests<<" chests, "<<windows<<" windows of speech\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"FAILED: "<<error.what()<<'\n';return 1;}
}
