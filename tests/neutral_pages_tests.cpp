// Every page of a game module's menu (src/neutral/pages.h) in each family of
// layouts, for the screens FFSeraph runs on, both font widths and buttons,
// mouse and finger: windows on the page without overlapping, text, cursor
// and pictures inside it, no text cut, what a tap finds, and drawing that
// changes nothing. With the made-up module of the fixtures, and with a
// second module; with a folder of modules in its stead with each of those.
#include "neutral/pages.h"
#include "neutral/portraits.h"
#include "neutral/shelf.h"
#include "page_checks.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
using namespace seraph;
using namespace seraph::neutral;
namespace {
int wrong=0,drawn=0;
void expect(bool good,const std::string& why){if(!good&&++wrong<=60)std::cerr<<why<<'\n';}
using Box=std::array<int,4>;
std::string shown(const Box& r){return std::to_string(r[0])+","+std::to_string(r[1])+","+std::to_string(r[2])+","+std::to_string(r[3]);}
bool apart(const Box& a,const Box& b){return a[0]+a[2]<=b[0]||b[0]+b[2]<=a[0]||a[1]+a[3]<=b[1]||b[1]+b[3]<=a[1];}

struct Checked {
    const Module& module;
    Portraits portraits{module};
    PageArt art{[this](int who,int job,int w,int h,Condition c){return portraits.of(who,job,w,h,c);}};
    std::set<std::string> texts; // of the last page drawn
    void page(Menu& menu,const std::string& name){
        const auto before=std::make_tuple(menu.page(),menu.cursor(),menu.listOpen(),menu.game().bag.size());
        constexpr std::array<int,2> sizes[]{{640,360},{853,480},{640,480},{1280,480},{480,272},{400,240},{320,240},{360,780},{540,1170}};
        for(int look=0;look<3;++look)for(const auto& size:sizes)for(int wide:{6,8})for(int hold:{0,1,2}){ // buttons, a mouse, a finger
            const auto where=module.module+": "+name+" look "+std::to_string(look)+" "+std::to_string(size[0])+"x"+std::to_string(size[1])+" font "+std::to_string(wide)+" hold "+std::to_string(hold);
            menu.entryColumns=menuEntryColumns(look);
            std::map<int,int> scroll;
            PartyPageStyle style;
            style.look=look;style.width=size[0];style.height=size[1];style.step=wide==6?15:14;style.pointer=hold>0;style.scroll=&scroll;
            if(hold==2)style.finger=size[1]>size[0]?34:size[1]<300||size[0]<430?22:28;
            style.measure=[wide](const std::string& t){int letters=0;for(const unsigned char c:t)letters+=(c&0xC0)!=0x80;return letters*wide;};
            style.prompts=[](std::string t){for(const char* key:{"{members}","{horizontal}","{level}","{order}","{vertical}","{confirm}","{cancel}"})for(auto at=t.find(key);at!=std::string::npos;at=t.find(key))t.replace(at,std::string(key).size(),"[]");return t;};
            style.location=module.title;style.time="12:34";
            const auto p=menuPage(menu,style,art);
            ++drawn;
            const auto inside=[&](const Box& r){return r[0]>=0&&r[1]>=0&&r[2]>0&&r[3]>0&&r[0]+r[2]<=size[0]&&r[1]+r[3]<=size[1];};
            const auto over=[&](std::size_t i){return std::find(p.overlays.begin(),p.overlays.end(),int(i))!=p.overlays.end();};
            expect(!p.windows.empty()&&!p.text.empty()&&p.space==size,where+": empty page");
            for(std::size_t i=0;i<p.windows.size();++i){
                expect(inside(p.windows[i]),where+": window off the page "+shown(p.windows[i]));
                for(std::size_t j=0;j<i;++j)if(!over(i)&&!over(j))expect(apart(p.windows[i],p.windows[j]),where+": windows overlap "+shown(p.windows[i])+" and "+shown(p.windows[j]));
            }
            for(std::size_t i=0;i<p.pictures.size();++i){
                const auto& a=p.pictures[i];
                expect(std::any_of(p.windows.begin(),p.windows.end(),[&](const auto& w){return a[0]>=w[0]&&a[1]>=w[1]+2&&a[0]+a[2]<=w[0]+w[2]&&a[1]+a[3]<=w[1]+w[3]-2;}),where+": picture leaves its window "+shown(a));
                for(std::size_t j=0;j<i;++j)expect(apart(a,p.pictures[j]),where+": pictures overlap "+shown(a)+" and "+shown(p.pictures[j]));
            }
            texts.clear();
            for(const auto& t:p.text){
                texts.insert(t.text);
                expect(t.text.find('\n')==std::string::npos&&t.text.find('{')==std::string::npos,where+": drawn as it stands: "+t.text);
                expect(t.x>=0&&t.y>=0&&t.x+t.width<=size[0]&&t.y+t.height<=size[1]+2,where+": text off the page: "+t.text);
                const int middle=t.x+t.width/2,line=t.y+t.height/2;
                expect(std::any_of(p.windows.begin(),p.windows.end(),[&](const auto& w){return middle>=w[0]&&middle<w[0]+w[2]&&line>=w[1]&&line<w[1]+w[3];}),where+": text in no window: "+t.text);
            }
            for(const auto& r:p.selections)expect(inside(r),where+": cursor off the page "+shown(r));
            expect(!p.selections.empty()||p.members.empty()||menu.page()=="status",where+": no cursor");
            for(const auto& c:p.commands)expect(inside(c.rect),where+": bar entry off the page "+shown(c.rect));
            expect(hold==0||menu.page().empty()||std::any_of(p.commands.begin(),p.commands.end(),[](const auto& c){return c.key==pageBackKey;}),where+": no Back button");
            // A tap on the line under the cursor finds that line; every line stays where a tap can reach it alone.
            for(const auto& m:p.members)expect(lineAt(p,m.rect[0]+m.rect[2]/2,m.rect[1]+m.rect[3]/2)==std::size_t(m.slot),where+": a tap on line "+std::to_string(m.slot)+" finds another");
            if(!p.members.empty()&&menu.page()!="config"&&menu.page()!="cheats")
                expect(std::any_of(p.members.begin(),p.members.end(),[&](const auto& m){return std::size_t(m.slot)==menu.cursor();}),where+": the cursor's line is not shown");
            // Names a page only shows may be longer than their place: they scroll by themselves.
            std::vector<std::string> names{module.title};
            for(const auto& table:module.tables.all())if(const auto* column=table.find("name");column&&column->kind==ColumnKind::text)
                for(const auto& n:column->texts)if(n.size()>9)names.push_back(n);
            cutTexts(p,style.measure,names,[&](const std::string& t){expect(false,where+": cut text: "+t);});
        }
        expect(before==std::make_tuple(menu.page(),menu.cursor(),menu.listOpen(),menu.game().bag.size()),name+": drawing changed the menu");
    }
    bool says(const std::string& part)const{return std::any_of(texts.begin(),texts.end(),[&](const auto& t){return t.find(part)!=std::string::npos;});}
};
// Places for saved games without a file: a full one, one whose names are long, one that is damaged, the rest empty.
struct Shown final:Saves {
    std::vector<Slot> all;
    explicit Shown(const Module& module){
        all.resize(std::size_t(savedGameSlots));
        const Rules rules(module.ruleset,module.tables);
        SaveCard card;card.savedAt=1700000000;card.seconds=99*3600;card.level=99;
        const auto game=rules.newGame();
        for(const int who:game.party)if(who>=0){card.party.push_back(who);card.jobs.push_back(game.characters[std::size_t(who)].job);}
        card.leader=rules.name("characters",card.party.at(0));
        all[0]={true,card,""};
        all[1]={true,card,""};all[1].card->place="Castle on the hill";all[1].card->savedAt-=60;
        card.leader="Mmmmmmmmmmmm";card.level=0;all[2]={true,card,""};
        all[4]={true,std::nullopt,"The saved game is damaged: its contents do not match their check."};
    }
    std::vector<Slot> slots() override {return all;}
    std::string save(std::size_t at,const Rules&,const Game&) override {all[at]=all[0];return {};}
    std::string load(std::size_t,const Rules&,Game&) override {return "This saved game needs a newer FFSeraph.";}
    std::string erase(std::size_t at) override {all[at]={};return {};}
};
// Songs nobody hears: as many as a game has, some with long names.
struct Played final:Menu::Jukebox {
    int on=-1;
    std::string wrong;
    std::vector<Entry> songs() const override {
        std::vector<Entry> out;
        for(int i=0;i<98;++i)out.push_back({i%5==0?"Main Theme of the Game (Introless Version) "+std::to_string(i):"Song "+std::to_string(i),i%7*41,i==on});
        return out;
    }
    void play(std::size_t at) override {on=int(at);}
    void stop() override {on=-1;}
    std::string said() const override {return wrong;}
};
// Vehicles that are nowhere but on this page.
struct Moored final:Menu::Harbour {
    bool came=false;
    std::vector<Entry> vehicles() const override {return {{"Canoe","with the party",true},{"The airship of the old engineer in the desert","waits: The floating continent",came},{"Ship","not there",false}};}
    std::string call(std::size_t at) override {came=came||at==1;return at==2?"Ship: there is no place on this map where one could board it.":"The airship waits 3 squares to the east and 12 squares to the south.";}
};
void all(const Module& module){
    using Key=Menu::Key;
    Played songs;
    Menu menu(module);
    menu.options={{"Menu look",{"FFD","Classic (Advance)","Pixel Remaster style"},0,"The style of every window."},{"Font",{"PixelMplus12"},0,"The letters."}};
    menu.jukebox=&songs;
    Moored moored;
    menu.harbour=&moored;
    Shown places(module);
    menu.saves=&places;
    Checked checked{module};
    const auto to=[&](const std::string& page){
        while(!menu.page().empty()||menu.listOpen()||menu.choosing())menu.press(Key::back);
        for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]==page){menu.stand(i);menu.press(Key::ok);}
        if(menu.choosing())menu.press(Key::ok);
        return menu.page()==page;
    };
    checked.page(menu,"first");
    for(const auto& page:menu.entries())if(!menu.built(page)){to(page);checked.page(menu,"not built: "+page);expect(checked.says("not built")||checked.says("built yet"),page+": says nothing");}
    if(menu.members().size()>1){
        to("");
        for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]=="status")menu.stand(i);
        menu.press(Key::ok);
        expect(menu.choosing()&&menu.cursor()==0,"it is asked whose page");
        checked.page(menu,"whose");
        menu.press(Key::back);
        expect(!menu.choosing()&&menu.page().empty(),"back asks no more");
    }
    if(to("items"))checked.page(menu,"items, new game");
    if(to("cheats")){checked.page(menu,"cheats");if(menu.cheat("everything"))menu.press(Key::ok);}
    if(to("items")){
        checked.page(menu,"items");
        menu.press(Key::down);menu.press(Key::right);checked.page(menu,"items, another");
        for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)menu.press(Key::ok);
        if(menu.listOpen())checked.page(menu,"items, whom");
    }
    if(to("magic")){
        checked.page(menu,"magic");
        for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)menu.press(Key::ok);
        if(menu.listOpen())checked.page(menu,"magic, whom");
    }
    if(to("magic")&&menu.rules().stocks()){ // held by number: they change hands
        menu.press(Key::order);
        if(menu.asks()==Menu::Asks::whom){
            checked.page(menu,"magic, exchange with whom");
            menu.press(Key::ok);expect(menu.asks()==Menu::Asks::where,"it is asked for what");checked.page(menu,"magic, exchange for what");
            menu.press(Key::up);checked.page(menu,"magic, exchange, the list's end");
            menu.press(Key::back);expect(menu.asks()==Menu::Asks::whom,"back asks whom again");
            menu.press(Key::ok);menu.stand(1);menu.press(Key::ok);checked.page(menu,"magic, exchanged");
        }
    }
    if(to("gf")){
        checked.page(menu,"gf");menu.press(Key::ok);
        if(menu.listOpen()){checked.page(menu,"gf, abilities");menu.press(Key::up);checked.page(menu,"gf, the last ability");menu.press(Key::ok);checked.page(menu,"gf, learns");}
    }
    if(to("junction")){
        checked.page(menu,"junction, nobody goes along");
        for(std::size_t i=0;menu.stand(i)&&i<9;++i)if(menu.rules().guardians()->with(menu.game(),menu.guardians()[i])<0)menu.press(Key::ok);
        checked.page(menu,"junction, guardians");
        const auto character=menu.character();
        for(int leaf=1;leaf<3;++leaf){
            menu.press(Key::right);expect(menu.leaf()==leaf,"the next leaf");checked.page(menu,"junction, leaf "+std::to_string(leaf));
            for(std::size_t i=0;menu.stand(i);i+=2){
                menu.press(Key::ok);
                if(!menu.listOpen())continue;
                checked.page(menu,"junction, leaf "+std::to_string(leaf)+", list "+std::to_string(i));
                menu.press(Key::down);menu.press(Key::ok);
                if(menu.listOpen())menu.press(Key::back);
            }
            checked.page(menu,"junction, leaf "+std::to_string(leaf)+", set");
        }
        expect(menu.character()==character,"the page stays with its character");
        menu.press(Key::next);checked.page(menu,"junction, the next");
        if(to("magic"))checked.page(menu,"magic, some of it junctioned");
        if(to("status")){menu.press(Key::left);expect(menu.leaf()==2,"the third leaf");checked.page(menu,"status, third leaf");}
    }
    for(const std::string page:{"equipment","materia","order"})if(to(page)){
        for(int k=0;k<3;++k){
            checked.page(menu,page+" "+std::to_string(k));
            menu.press(Key::ok);
            if(menu.listOpen()){
                checked.page(menu,page+" "+std::to_string(k)+", list");
                menu.press(Key::up);checked.page(menu,page+" "+std::to_string(k)+", the list's end");
                menu.press(Key::back);
            }
            menu.press(Key::down);
        }
    }
    if(to("limit")){
        checked.page(menu,"limit");menu.press(Key::down);checked.page(menu,"limit, a level without a break");
        const auto offered=menu.cheats();
        if(std::find(offered.begin(),offered.end(),Menu::Cheat::limits)!=offered.end()&&to("cheats")){
            menu.stand(std::size_t(std::find(offered.begin(),offered.end(),Menu::Cheat::limits)-offered.begin()));menu.press(Key::ok);
            to("limit");
            for(int level=0;level<menu.rules().limit()->tiers();++level){menu.stand(std::size_t(level));checked.page(menu,"limit "+std::to_string(level+1));}
        }
        menu.stand(0);menu.press(Key::ok);
        if(menu.listOpen()){checked.page(menu,"limit, the question");menu.press(Key::down);checked.page(menu,"limit, the other answer");menu.press(Key::back);}
    }
    if(menu.rules().shops()){
        const auto offered=menu.cheats();
        if(to("cheats"))if(const auto at=std::find(offered.begin(),offered.end(),Menu::Cheat::shops);at!=offered.end()){
            menu.stand(std::size_t(at-offered.begin()));menu.press(Key::ok);
            checked.page(menu,"shops");menu.press(Key::up);checked.page(menu,"shops, the last");
        }
        const auto many=menu.rules().shops()->count();
        for(std::size_t shop=0;shop<many;shop+=std::max<std::size_t>(1,many/7)){
            const auto name="shop "+std::to_string(shop);
            menu.openShop(shop);menu.game().gil=shop%2?300:9999999;
            checked.page(menu,name);
            menu.press(Key::ok);
            for(std::size_t k=0;k<menu.wares().size();++k){menu.stand(k);if(k==0||k+1==menu.wares().size()||menu.wares()[k].good.stone!=menu.wares()[k-1].good.stone)checked.page(menu,name+", ware "+std::to_string(k));}
            menu.stand(0);menu.press(Key::ok);
            if(menu.shopping().asking){menu.press(Key::up);checked.page(menu,name+", how many");menu.press(Key::back);}
            menu.press(Key::order);checked.page(menu,name+", selling");
            menu.press(Key::ok);
            if(menu.shopping().asking){checked.page(menu,name+", how many to sell");menu.press(Key::back);}
        }
        // Those that make things of others: one entry and Exit, nothing is sold there, and what is missing is said.
        const auto& door=*menu.rules().shops();
        for(std::size_t shop=0;shop<many;++shop)if(door.makes(shop)&&door.there(shop)){
            const auto name="shop "+std::to_string(shop)+", making";
            menu.openShop(shop);menu.game().gil=9999999;
            checked.page(menu,name);
            menu.press(Key::right);expect(menu.shopping().bar==2,name+": Exit beside the one entry"); // on a finger's screen Back stands for it
            menu.press(Key::left);expect(menu.shopping().bar==0&&!menu.shopping().selling,name+": and back");
            menu.press(Key::order);expect(!menu.shopping().selling,name+": nothing is sold there");
            menu.press(Key::ok);
            const auto bag=menu.game().bag;
            for(std::size_t k=0;k<menu.wares().size();++k){
                const auto good=menu.wares()[k].good;
                menu.stand(k);
                for(const int full:{0,1,2}){ // nothing it takes, enough for one, enough for many
                    std::fill(menu.game().bag.begin(),menu.game().bag.end(),BagPlace{});
                    for(const auto& part:door.takes(good))if(full)menu.rules().bag()->add(menu.game(),part.number,full==1?part.count:99);
                    if(k==0||k+1==menu.wares().size())checked.page(menu,name+", ware "+std::to_string(k)+" with "+std::to_string(full));
                    menu.press(Key::ok);
                    expect(menu.shopping().asking==(full>0)&&(full||menu.said().find("made of")!=std::string::npos),name+": asked how many where it can be made, else told why not");
                    if(!menu.shopping().asking)continue;
                    menu.press(Key::up);
                    if(k==0)checked.page(menu,name+", how many");
                    const int made=menu.shopping().quantity,had=menu.rules().bag()->count(menu.game(),good.number);
                    menu.press(Key::ok);
                    expect(menu.rules().bag()->count(menu.game(),good.number)==had+made&&!menu.shopping().asking&&menu.said().find("Made")==0,name+": it is made");
                }
                menu.game().gil=9999999;
            }
            checked.page(menu,name+", made");
            menu.game().bag=bag;
            while(menu.page()=="shop"&&menu.press(Key::back)){}
        }
        while(menu.page()=="shop"&&menu.press(Key::back)){}
        menu.press(Key::back);
    }
    if(menu.cheat("everything")&&to("cheats")){ // the songs of the module, to listen to
        const auto offered=menu.cheats();
        const auto at=std::find(offered.begin(),offered.end(),Menu::Cheat::songs);
        expect(at!=offered.end(),"there is a page of songs where they can be played");
        menu.stand(std::size_t(at-offered.begin()));menu.press(Key::ok);
        expect(menu.page()=="songs","the songs have a page");
        checked.page(menu,"songs");
        menu.stand(2);menu.press(Key::ok);
        expect(songs.on==2&&menu.page()=="songs","a song is played");
        checked.page(menu,"songs, one plays");
        for(int i=0;i<20;++i)menu.press(Key::down);
        checked.page(menu,"songs, further down");
        songs.wrong="A song cannot be heard: the-song.ogg is not a file this can read.";checked.page(menu,"songs, one that cannot be heard");songs.wrong.clear();
        menu.press(Key::back);
        expect(songs.on==-1&&menu.page()=="cheats"&&menu.cursor()==std::size_t(at-offered.begin()),"back stops it, and is where it was");
        while(!menu.page().empty())menu.press(Key::back);
    }
    if(menu.cheat("everything")&&to("cheats")){ // the vehicles of the module, to be called
        const auto offered=menu.cheats();
        const auto at=std::find(offered.begin(),offered.end(),Menu::Cheat::vehicles);
        expect(at!=offered.end(),"there is a page of vehicles where there are any");
        menu.stand(std::size_t(at-offered.begin()));menu.press(Key::ok);
        expect(menu.page()=="vehicles","the vehicles have a page");
        checked.page(menu,"vehicles");
        menu.stand(1);menu.press(Key::ok);
        expect(moored.came&&menu.page()=="vehicles"&&!menu.said().empty(),"one comes, and says where it waits");
        checked.page(menu,"vehicles, one came");
        menu.stand(2);menu.press(Key::ok);
        expect(menu.event()==Menu::Event::refused&&!menu.said().empty(),"one that cannot come says why");
        checked.page(menu,"vehicles, one does not come");
        menu.press(Key::back);
        expect(menu.page()=="cheats"&&menu.cursor()==std::size_t(at-offered.begin()),"back is where it was");
        while(!menu.page().empty())menu.press(Key::back);
    }
    if(menu.cheat("everything")&&menu.rules().actions()&&to("cheats")){ // the battles of the module, to be fought
        const auto offered=menu.cheats();
        const auto at=std::find(offered.begin(),offered.end(),Menu::Cheat::battles);
        expect(at!=offered.end(),"there is a page of battles where they can be fought");
        menu.stand(std::size_t(at-offered.begin()));menu.press(Key::ok);
        expect(menu.page()=="battles","the battles have a page");
        checked.page(menu,"battles");
        for(const auto key:{Key::right,Key::next,Key::down,Key::left,Key::previous,Key::up})menu.press(key);
        checked.page(menu,"battles, further on");
        menu.stand(1);menu.press(Key::ok);
        expect(menu.takeBattle()==menu.battles()[1]&&!menu.takeBattle()&&menu.page()=="battles","a battle is asked for once, and the page stays");
        menu.press(Key::back);
        expect(menu.page()=="cheats"&&menu.cursor()==std::size_t(at-offered.begin()),"back is where it was");
        while(!menu.page().empty())menu.press(Key::back);
    }
    if(menu.rules().refining()){
        // The cheats above gave everything; the shops that can be called are those that were visited.
        if(to("cheats")){const auto offered=menu.cheats();if(const auto at=std::find(offered.begin(),offered.end(),Menu::Cheat::teach);at!=offered.end()){menu.stand(std::size_t(at-offered.begin()));menu.press(Key::ok);}}
        if(to("cheats")){const auto offered=menu.cheats();menu.stand(std::size_t(std::find(offered.begin(),offered.end(),Menu::Cheat::room)-offered.begin()));menu.press(Key::ok);}
        expect(to("ability"),"the party's abilities have a page");
        checked.page(menu,"ability");
        const auto all=menu.services();
        expect(all.size()>1,"something is learned for the party");
        std::set<std::pair<Stuff::Kind,Stuff::Kind>> seen;
        std::size_t asked=0;
        for(std::size_t i=0;i<all.size();++i){
            menu.stand(i);menu.press(Key::ok);
            const auto name="ability "+std::to_string(all[i].ability);
            if(all[i].kind==Service::Kind::itself){expect(menu.page()=="ability"&&!menu.said().empty(),name+": it works by itself");continue;}
            if(all[i].kind==Service::Kind::callsShops){
                expect(menu.page()=="shops"&&menu.calling(),name+": the shops come");
                checked.page(menu,"shops that are called");
                const auto open=menu.shops();
                expect(!open.empty()&&open.size()<=menu.rules().shops()->count(),"the shops that were visited");
                menu.stand(open.size()-1);menu.press(Key::ok);expect(menu.page()=="shop","the last of them comes");
                while(menu.page()=="shop")menu.press(Key::back);
                expect(menu.page()=="shops","back is at the list");menu.press(Key::back);
            }else if(all[i].kind==Service::Kind::remodels){expect(menu.page()=="remodel",name+": the junk shop comes");menu.press(Key::back);}
            else{
                expect(menu.page()=="refine"&&!menu.refining().asking,name+": refining");
                const auto& first=menu.rules().refining()->recipes(all[i].ability).front();
                if(seen.insert({first.from.kind,first.to.kind}).second){
                    const auto many=menu.recipes().size();
                    checked.page(menu,name);
                    if(many){menu.stand(many-1);checked.page(menu,name+", the last");}
                    menu.press(Key::next);checked.page(menu,name+", the next character");
                    for(std::size_t k=0;!menu.refining().asking&&menu.stand(k);++k)menu.press(Key::ok);
                    if(menu.refining().asking){
                        checked.page(menu,name+", how often");menu.press(Key::up);checked.page(menu,name+", ten times");
                        const auto* recipe=menu.recipe();const int who=menu.character(),times=menu.refining().quantity;
                        const auto& door=*menu.rules().refining();const auto had=door.held(menu.game(),recipe->from,who);const auto from=recipe->from;const int need=recipe->need;
                        menu.press(Key::ok);++asked;
                        expect(door.held(menu.game(),from,who)==had-need*times,name+": what it takes is gone");
                        if(menu.refining().asking)menu.press(Key::back);
                        checked.page(menu,name+", made");
                    }
                }
                while(menu.page()=="refine")menu.press(Key::back);
            }
            expect(menu.page()=="ability"&&menu.cursor()==i,name+": back is where it was");
        }
        expect(asked>0,"something is refined");
        menu.press(Key::back);expect(menu.page().empty(),"and then at the first page");
    }
    if(menu.rules().remodel()){
        const auto& door=*menu.rules().remodel();
        // A magazine is read from the bag, by nobody, and stays there.
        menu.game().designs.assign(menu.game().designs.size(),false);
        int magazines=0;
        for(std::size_t i=0;to("items")&&menu.stand(i);++i){
            std::vector<BagPlace> held;for(const auto& p:menu.game().bag)if(p.number>=0)held.push_back(p);
            const auto* kind=menu.rules().bag()->kindOf(held.at(i).number);
            const auto shown=kind->table=="items"?door.shows(held[i].number-kind->first):std::vector<int>{};
            if(shown.empty())continue;
            menu.press(Key::ok);++magazines;
            expect(!menu.listOpen()&&!menu.said().empty()&&menu.rules().bag()->count(menu.game(),held[i].number)==held[i].count,"a magazine is read and stays");
            expect(std::all_of(shown.begin(),shown.end(),[&](int row){return menu.game().designs[std::size_t(row)];}),"what it shows is known");
            checked.page(menu,"items, a magazine");
        }
        expect(magazines>0,"there is a magazine");
        menu.game().gil=9999999;
        expect(menu.openRemodel()&&menu.page()=="remodel","the junk shop opens");
        checked.page(menu,"remodel");
        menu.press(Key::down);checked.page(menu,"remodel, another");
        for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)menu.press(Key::ok);
        if(menu.listOpen()){
            checked.page(menu,"remodel, sure?");
            auto& c=menu.game().characters[std::size_t(menu.character())];
            const int worn=c.worn[door.place()];const auto gil=menu.game().gil;
            menu.press(Key::down);menu.press(Key::ok);expect(!menu.listOpen()&&c.worn[door.place()]==worn,"No changes nothing");
            for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)menu.press(Key::ok);
            menu.press(Key::ok);expect(!menu.listOpen()&&c.worn[door.place()]!=worn&&menu.game().gil<gil,"Yes makes it");
            checked.page(menu,"remodelled");
        }else expect(false,"something can be made");
        menu.press(Key::next);checked.page(menu,"remodel, the next");
        menu.game().gil=0;for(auto& p:menu.game().bag)p={};
        checked.page(menu,"remodel, without anything");
        while(!menu.page().empty())menu.press(Key::back);
        menu.press(Key::back);
        if(to("cheats")&&menu.cheat("everything")){menu.stand(0);menu.press(Key::ok);}
    }
    if(to("status")){checked.page(menu,"status");menu.press(Key::right);expect(menu.leaf()==1,"the second leaf");checked.page(menu,"status, second leaf");menu.press(Key::next);checked.page(menu,"status, the next");}
    if(to("abilities")&&!menu.onCells()){
        checked.page(menu,"abilities");
        const auto all=menu.learnables();
        expect(all.size()>1,"there is something to learn");
        const int left=menu.freeCurrency();
        std::size_t set=all.size();
        for(std::size_t i=0;i<all.size()&&set==all.size();++i)if(all[i].second.settable&&all[i].second.cost<=left)set=i;
        expect(set<all.size()&&menu.stand(set),"something can be paid for");
        if(menu.cheat("everything")&&!all[set].second.learnt){menu.press(Key::more);expect(menu.learnables()[set].second.learnt,"the cheat teaches it");}
        const auto before=menu.learnables()[set].second;
        menu.press(Key::ok);
        expect(menu.event()==Menu::Event::worn&&menu.learnables()[set].second.set!=before.set&&menu.freeCurrency()==left+(before.set?before.cost:-before.cost),"setting it takes what it costs");
        checked.page(menu,"abilities, set");
        menu.press(Key::ok);
        expect(menu.learnables()[set].second.set==before.set&&menu.freeCurrency()==left,"and taking it off gives that back");
        menu.stand(all.size()-1);checked.page(menu,"abilities, the last");
        menu.press(Key::next);checked.page(menu,"abilities, the next");
    }
    if(to("jobs")){
        expect(menu.inBar(),"the page of jobs begins in its bar");
        checked.page(menu,"jobs, bar");
        const auto many=menu.jobs().size();
        expect(many>1&&menu.press(Key::ok)&&!menu.inBar(),"the cheat's jobs are there");
        checked.page(menu,"jobs");
        std::set<std::size_t> seen;
        for(std::size_t k=0;k<many;++k){seen.insert(menu.cursor());menu.press(Key::right);}
        expect(seen.size()==many,"Right comes to every job");
        for(std::size_t k=0;k<many;++k){
            menu.stand(k);
            if(menu.job()==menu.game().characters[std::size_t(menu.character())].job){menu.press(Key::ok);expect(!menu.listOpen()&&!menu.said().empty(),"the job one has cannot be taken");continue;}
            menu.press(Key::ok);
            expect(menu.listOpen(),"a job is looked at before it is taken");
            if(k>4&&k+2<many){menu.press(Key::back);continue;}
            checked.page(menu,"job "+std::to_string(k)+", values");
            menu.press(Key::right);checked.page(menu,"job "+std::to_string(k)+", lessons");
            menu.press(Key::back);
            expect(!menu.listOpen()&&!menu.inBar(),"back is at the jobs again");
        }
        const int job=menu.job();
        menu.press(Key::ok);menu.press(Key::ok);
        const bool toCells=menu.rules().cells()&&std::find(menu.entries().begin(),menu.entries().end(),"abilities")!=menu.entries().end();
        expect(menu.game().characters[std::size_t(menu.character())].job==job&&!menu.listOpen(),"the job is taken");
        expect(menu.page()==(toCells?"abilities":"jobs"),"with empty cells the page about them comes next");
        if(toCells){checked.page(menu,"abilities after the job");to("jobs");menu.press(Key::ok);for(std::size_t k=0;k<many;++k)if(menu.stand(k)&&menu.job()==job)break;}
        checked.page(menu,"jobs, another taken");
        if(!menu.rules().jobs()->raises().empty()){
            menu.press(Menu::JobAct::raise);
            const auto line=menu.cursor();
            menu.press(Key::ok);
            expect(menu.listOpen(),"it is asked before a point is spent");
            checked.page(menu,"jobs, raise");
            const auto& c=menu.game().characters[std::size_t(menu.character())];
            const int most=c.jobs[std::size_t(menu.job())].most,points=c.jobPoints;
            menu.press(Key::right);menu.press(Key::ok);
            expect(c.jobs[std::size_t(menu.job())].most==most&&c.jobPoints==points,"No spends nothing");
            menu.press(Key::ok);menu.press(Key::ok);
            expect(c.jobs[std::size_t(menu.job())].most==most+1&&c.jobPoints==points-1&&menu.cursor()==line,"Yes raises the cap");
        }
        menu.press(Key::back);expect(menu.inBar()&&menu.page()=="jobs","back goes to the bar first");
        menu.press(Key::next);checked.page(menu,"jobs, the next");
        menu.press(Key::back);expect(menu.page().empty()&&!menu.inBar(),"and then to the first page");
        // The two cheats that give levels.
        const auto cheat=[&](Menu::Cheat which){
            to("cheats");
            const auto there=menu.cheats();
            for(std::size_t i=0;i<there.size();++i)if(there[i]==which){menu.stand(i);menu.press(Key::ok);return !menu.said().empty()&&menu.event()==Menu::Event::used;}
            return false;
        };
        const auto level=[&]{return menu.game().characters[std::size_t(menu.game().party[0])].level;};
        const int before=level();
        if(menu.rules().levels()->gains())expect(cheat(Menu::Cheat::level)&&level()==before+1,"the cheat gives a level");
        expect(cheat(Menu::Cheat::jobLevel),"the cheat gives a level of the job");
        checked.page(menu,"cheats, levels");
        if(to("status"))checked.page(menu,"status with a job");
    }
    if(to("abilities")&&menu.onCells()){
        using Kind=CellsDoor::Place::Kind;
        to("cheats");
        for(std::size_t i=0;i<menu.cheats().size();++i)if(menu.cheats()[i]==Menu::Cheat::abilities){menu.stand(i);menu.press(Key::ok);}
        to("abilities");
        const auto& door=*menu.rules().cells();
        const auto person=[&]()->const Character&{return menu.game().characters[std::size_t(menu.character())];};
        checked.page(menu,"abilities");
        expect(!menu.cells().empty()&&menu.cells()[menu.line()].kind==Kind::open,"the cursor begins on a cell");
        if(menu.cells()[0].kind==Kind::fixed){menu.stand(0);menu.press(Key::ok);expect(!menu.listOpen()&&!menu.said().empty(),"what the job brings cannot be changed");checked.page(menu,"abilities, innate");}
        // The widest ability that fits goes into the first cell; the cells under it are not stood on.
        const auto places=menu.cells();
        const auto first=std::size_t(std::find_if(places.begin(),places.end(),[](const auto& p){return p.kind==Kind::open;})-places.begin());
        for(int sorted=0;sorted<3;++sorted){
            menu.stand(first);menu.press(Key::ok);
            expect(menu.listOpen()&&menu.offered().size()>2&&menu.offered()[0]==-1,"the list begins with Remove");
            checked.page(menu,"abilities, list "+std::to_string(sorted));
            menu.press(Key::up);checked.page(menu,"abilities, the list's end");
            const auto before=menu.offered();
            menu.press(Key::order);
            expect(menu.offered().size()==before.size()&&menu.cursor()==0&&menu.cellOrder()==(sorted+1)%3,"the list is sorted another way");
            menu.press(Key::back);
        }
        menu.stand(first);menu.press(Key::ok);
        int wide=-1;
        for(std::size_t i=1;i<menu.offered().size();++i)if(!door.active(person(),menu.offered()[i])&&(wide<0||door.cost(menu.offered()[i])>door.cost(menu.offered()[std::size_t(wide)])))wide=int(i);
        menu.stand(std::size_t(wide));
        const int ability=menu.offered()[std::size_t(wide)];
        menu.press(Key::ok);
        if(menu.listOpen())expect(!menu.said().empty(),"what does not fit is said"),menu.press(Key::back);
        else{
            expect(menu.cells()[menu.line()].ability==ability&&menu.event()==Menu::Event::worn,"the ability is set and the cursor on it");
            checked.page(menu,"abilities, one set");
            for(std::size_t i=0;i<menu.cells().size();++i)expect(menu.stand(i)==(menu.cells()[i].kind!=Kind::covered),"a covered cell is not stood on");
            for(int k=0;k<12;++k){menu.press(k%5?Key::down:Key::up);expect(menu.cells()[menu.line()].kind!=Kind::covered,"Down passes covered cells");}
            menu.stand(first);menu.press(Key::ok);menu.stand(std::size_t(wide));menu.press(Key::ok);
            expect(menu.listOpen()&&!menu.said().empty(),"what is in use cannot be set twice");
            menu.stand(0);menu.press(Key::ok);
            expect(!menu.listOpen()&&menu.cells()[first].ability<0,"Remove empties the cell");
            menu.press(Key::ok);menu.press(Key::ok);
            expect(menu.listOpen()&&!menu.said().empty(),"an empty cell has nothing to remove");
            menu.press(Key::back);
        }
        menu.press(Key::next);checked.page(menu,"abilities, the next");
        menu.press(Key::back);expect(menu.page().empty(),"back leaves the page");
    }
    if(to("equipment")&&menu.arranges()){
        // The bar above the places: Up from the first and Down from the last come to it.
        using Act=Menu::WearAct;
        const auto worn=[&]{return menu.game().characters[std::size_t(menu.character())].worn;};
        const auto many=menu.rules().equipment()->places().size();
        expect(!menu.inBar()&&menu.line()==0,"the page of equipment begins at the first place");
        menu.press(Key::up);expect(menu.inBar()&&menu.wearAct()==Act::strongest,"Up from the first place is the bar");checked.page(menu,"equipment, bar");
        menu.press(Key::ok);const auto best=worn();checked.page(menu,"equipment, the strongest");
        expect(menu.inBar()&&menu.event()==Menu::Event::worn&&best[3]>=0,"the strongest is worn");
        menu.press(Key::right);expect(menu.wearAct()==Act::nothing,"Right goes on in the bar");
        menu.press(Key::ok);checked.page(menu,"equipment, nothing");
        for(const int item:worn())expect(item<0,"all is taken off");
        menu.press(Key::right);
        for(int k=0;k<3;++k){const auto order=menu.wearOrder();menu.press(Key::ok);expect(menu.inBar()&&menu.wearOrder()!=order,"the order changes");}
        menu.press(Key::down);expect(!menu.inBar()&&menu.line()==0,"Down leaves the bar for the first place");
        menu.press(Key::up);menu.press(Key::up);expect(!menu.inBar()&&menu.line()==many-1,"and Up for the last");
        menu.press(Key::down);expect(menu.inBar(),"Down from the last place is the bar too");
        menu.press(Key::down);
        for(std::size_t place=0;place<many;++place)for(int order=0;order<3;++order){
            menu.stand(place);menu.press(Key::ok);
            if(!menu.listOpen()){checked.page(menu,"equipment, a closed place");expect(!menu.said().empty(),"why a place is closed is said");break;}
            if(order==1)checked.page(menu,"equipment, sorted");
            const auto before=menu.offered();
            menu.press(Key::order);
            auto a=before,b=menu.offered();
            std::sort(a.begin(),a.end());std::sort(b.begin(),b.end());
            expect(menu.listOpen()&&a==b,"the open list is sorted, and nothing is lost");
            if(order<2){menu.press(Key::back);continue;}
            menu.press(Key::ok);
            expect(!menu.listOpen()&&worn()[place]>=0,"the chosen one is worn");
            menu.press(Key::ok);
            if(menu.listOpen())expect(menu.offered()[0]==-1&&menu.cursor()==(menu.offered().size()>1?1U:0U),"Remove comes first, the hand on what follows");
            menu.press(Key::back);
        }
        checked.page(menu,"equipment, all chosen by hand");
        // A job is taken: the cells first, then back to the strongest for it.
        const auto cheat=[&](Menu::Cheat which){to("cheats");for(std::size_t i=0;i<menu.cheats().size();++i)if(menu.cheats()[i]==which){menu.stand(i);menu.press(Key::ok);}};
        if(to("jobs")){
            const auto person=[&]()->const Character&{return menu.game().characters[std::size_t(menu.character())];};
            menu.press(Key::ok);
            for(std::size_t k=0;k<menu.jobs().size();++k)if(menu.stand(k)&&menu.job()!=person().job)break;
            menu.press(Key::ok);menu.press(Key::ok);
            expect(menu.page()=="abilities"&&menu.dressing(),"the cells of the new job come next");
            const auto who=menu.character();
            menu.press(Key::next);expect(menu.character()==who&&menu.page()=="abilities","and nobody else before the equipment");
            menu.press(Key::back);expect(menu.page()=="equipment"&&menu.character()==who&&!menu.dressing()&&!menu.said().empty()&&worn()[3]>=0,"then the strongest for the job is worn");
            checked.page(menu,"equipment after the job");
            menu.press(Key::back);expect(menu.page().empty(),"back leaves the page");
        }
        // An ability that lets one wear something else: leaving the cells dresses anew.
        cheat(Menu::Cheat::abilities);
        const auto& cells=*menu.rules().cells();
        for(const int member:menu.members()){
            auto game=menu.game();
            const int who=game.party[std::size_t(member)];
            auto& c=game.characters[std::size_t(who)];
            int found=-1;
            const auto places=cells.places(c);
            const auto open=std::size_t(std::find_if(places.begin(),places.end(),[](const auto& p){return p.kind==CellsDoor::Place::Kind::open;})-places.begin());
            if(open>=places.size())continue;
            for(const int ability:cells.offers(c,0)){auto then=c;if(cells.set(then,open,ability)==int(open)&&!cells.active(c,ability)&&!(cells.lets(then)==cells.lets(c))){found=ability;break;}}
            if(found<0||!to("abilities"))continue;
            while(menu.character()!=who)menu.press(Key::next);
            menu.stand(open);menu.press(Key::ok);
            menu.stand(std::size_t(std::find(menu.offered().begin(),menu.offered().end(),found)-menu.offered().begin()));
            menu.press(Key::ok);
            expect(!menu.listOpen()&&menu.page()=="abilities","an ability that says what may be worn is set");
            menu.press(Key::next);
            expect(menu.page()=="equipment"&&menu.character()==who&&!menu.said().empty(),"going on dresses the one it was set for");
            checked.page(menu,"equipment after an ability");
            break;
        }
    }
    if(to("magic")&&menu.byCommand()){
        // First a command, then its spells, then whom; back goes the same way.
        const auto cheat=[&](Menu::Cheat which){to("cheats");for(std::size_t i=0;i<menu.cheats().size();++i)if(menu.cheats()[i]==which){menu.stand(i);menu.press(Key::ok);}};
        cheat(Menu::Cheat::abilities);cheat(Menu::Cheat::halve);
        to("magic");
        expect(menu.onCommands()&&menu.spellList()==0&&!menu.spellLists().empty(),"the page of magic begins on the first command");
        const auto lists=menu.spellLists();
        for(std::size_t i=0;i<lists.size();++i){
            expect(menu.spellList()==i&&menu.spells().size()==lists[i].places.size(),"beside a command stand its spells");
            checked.page(menu,"magic, command "+std::to_string(i));
            menu.press(Key::down);
        }
        expect(menu.spellList()==0,"after the last command comes the first");
        // Somebody of the party with a spell that can be cast now: set the first ability that opens one.
        const auto& rules=menu.rules();
        const auto ready=[&](const Game& game,int who){
            const auto w=rules.worth(game,who);
            for(std::size_t i=0;i<w.abilities.lists.size();++i)for(std::size_t k=0;k<w.abilities.lists[i].places.size();++k)if(const auto& s=w.abilities.lists[i].places[k];s&&rules.stops(game,who,*s,s->number).empty()&&rules.uses()->spreads(s->number))return std::pair(int(i),int(k));
            return std::pair(-1,-1);
        };
        int caster=-1;
        for(const int place:menu.members()){
            const int who=menu.game().party[std::size_t(place)];
            const auto cells=rules.cells()->places(menu.game().characters[std::size_t(who)]);
            const auto open=std::size_t(std::find_if(cells.begin(),cells.end(),[](const auto& p){return p.kind==CellsDoor::Place::Kind::open;})-cells.begin());
            for(const int ability:rules.cells()->offers(menu.game().characters[std::size_t(who)],0)){
                if(ready(menu.game(),who).first>=0){caster=who;break;}
                auto tried=menu.game();
                if(open<cells.size()&&rules.place(tried,who,open,ability)>=0&&ready(tried,who).first>=0)menu.game()=tried;
            }
            if(caster>=0)break;
        }
        expect(caster>=0,"nobody can cast anything");
        if(caster>=0){
            while(menu.character()!=caster)menu.press(Key::next);
            const auto [list,at]=ready(menu.game(),caster);
            menu.stand(std::size_t(list));
            menu.press(Key::ok);
            expect(!menu.onCommands()&&menu.line()==0&&menu.columns()==menu.spellLists()[std::size_t(list)].columns,"a command opens its spells");
            const auto many=menu.spells().size();
            std::set<std::size_t> seen;
            for(std::size_t k=0;k<many;++k){seen.insert(menu.cursor());if(menu.spells()[menu.cursor()].row<0){menu.press(Key::ok);expect(!menu.listOpen()&&!menu.said().empty(),"where no spell is, it is said");}menu.press(Key::right);}
            expect(seen.size()==many,"Right comes to every spell");
            menu.stand(std::size_t(at));checked.page(menu,"magic, spells");
            const auto known=menu.spells()[std::size_t(at)];
            const auto mp=[&]{return menu.game().characters[std::size_t(caster)].mp;};
            menu.press(Key::ok);
            expect(menu.listOpen()&&menu.offered().size()==menu.members().size()&&menu.spreads(),"it is asked on whom");
            checked.page(menu,"magic, on whom");
            menu.press(Key::order);expect(menu.everybody(),"or on everybody");checked.page(menu,"magic, on everybody");
            {auto& c=menu.game().characters[std::size_t(caster)];c.mp=9999;c.mp=rules.worth(menu.game(),caster).mp;} // full, so that a spell that gives MP adds nothing
            const int before=mp();
            menu.press(Key::ok);
            expect(menu.event()==Menu::Event::used?mp()==before-known.spell.cost:mp()==before,"it is paid for once, or nothing happened");
            checked.page(menu,"magic, cast");
            menu.game().characters[std::size_t(caster)].mp=known.spell.cost; // the last one
            if(!menu.listOpen())menu.press(Key::ok);
            for(auto& c:menu.game().characters)c.hp=1;
            if(known.spell.cost&&menu.listOpen()){
                menu.press(Key::ok);
                if(menu.event()==Menu::Event::used&&mp()<known.spell.cost)expect(!menu.listOpen()&&!menu.onCommands()&&!menu.said().empty(),"without MP for another the spells come back");
                menu.press(Key::ok);
                if(!mp())expect(!menu.listOpen()&&!menu.said().empty(),"and it is said why it cannot be cast"),checked.page(menu,"magic, no MP");
            }
            while(menu.listOpen())menu.press(Key::back);
            menu.press(Key::back);expect(menu.page()=="magic"&&menu.onCommands()&&menu.spellList()==std::size_t(list),"back goes to the commands");
            menu.press(Key::ok);menu.press(Key::next);expect(menu.onCommands()&&menu.spellList()==0,"another character begins with the commands");
            checked.page(menu,"magic, the next");
            menu.press(Key::back);expect(menu.page().empty()&&!menu.inBar(),"and then to the first page");
        }
    }
    if(menu.rules().parties()){
        // Several parties: a place is picked, then another; who stands behind is asked and healed like the rest; the others wait.
        const auto& rules=menu.rules();
        const auto kept=menu.game();
        auto& game=menu.game();
        const auto cheat=[&](Menu::Cheat which){to("cheats");for(std::size_t i=0;i<menu.cheats().size();++i)if(menu.cheats()[i]==which){menu.stand(i);menu.press(Key::ok);}};
        const auto behind=[&](int who){return menu.game().characters[std::size_t(who)].back;};
        expect(to("order")&&menu.arrangesPlaces()&&menu.places()==rules.fighting(game),"the page of places shows those who fight while nobody stands behind them");
        checked.page(menu,"order, places");
        const auto first=game.party;
        const int a=first[0],b=first[1];
        const bool row=behind(a);
        menu.stand(0);menu.press(Key::ok);expect(menu.listOpen()&&menu.cursor()==0,"a place is picked");checked.page(menu,"order, picked");
        menu.press(Key::down);menu.press(Key::ok);
        expect(!menu.listOpen()&&game.party[0]==b&&game.party[1]==a&&menu.line()==1&&behind(a)==row,"two change places, and their rows go with them");checked.page(menu,"order, changed");
        menu.press(Key::ok);menu.press(Key::ok);expect(game.party[1]==a&&behind(a)!=row,"the same place twice is the other row");
        menu.press(row?Key::right:Key::left);expect(behind(a)==row&&menu.event()==Menu::Event::move,"Left and Right say which row");
        menu.press(row?Key::right:Key::left);expect(behind(a)==row&&menu.event()!=Menu::Event::move,"and nothing where they stand there");
        menu.press(Key::ok);menu.press(Key::back);expect(menu.page()=="order"&&!menu.listOpen()&&game.party[1]==a,"back lets go of the place");
        game.party=first;
        game.party[rules.fighting(game)-1]=game.party[rules.fighting(game)-2]=-1;
        menu.stand(rules.fighting(game)-1);menu.press(Key::ok);menu.press(Key::up);menu.press(Key::ok);
        expect(menu.listOpen()&&menu.event()==Menu::Event::refused,"two empty places do not change");checked.page(menu,"order, nobody");
        menu.press(Key::back);
        // Through the cheat anybody takes any place, as in every other game.
        cheat(Menu::Cheat::party);expect(menu.page()=="order"&&!menu.arrangesPlaces(),"the cheat opens the other form");checked.page(menu,"order, anybody");
        menu.press(Key::back);expect(to("order")&&menu.arrangesPlaces(),"and the entry of the menu this one");
        // The other party, with a bag of its own; then both together.
        menu.game()=kept;
        const auto led=game.led,gil=int(game.gil);
        cheat(Menu::Cheat::lead);
        expect(game.led!=led&&game.carried==game.led&&menu.event()==Menu::Event::ok&&!menu.said().empty(),"the other party is led");checked.page(menu,"cheats, the other party");
        game.gil=5;
        to("items");expect(std::none_of(game.bag.begin(),game.bag.end(),[](const auto& p){return p.number>=0;}),"its bag is empty yet");checked.page(menu,"items of the other party");
        to("status");checked.page(menu,"status of the other party");
        cheat(Menu::Cheat::lead);expect(game.led==led&&int(game.gil)==gil,"and back, with the first bag");
        std::size_t all=0;
        for(const auto& c:game.characters){bool there=std::find(game.party.begin(),game.party.end(),c.row)!=game.party.end();for(const auto& party:game.parties)there=there||std::find(party.begin(),party.end(),c.row)!=party.end();all+=there;}
        cheat(Menu::Cheat::unite);
        expect(menu.members().size()==std::min(all,game.party.size())&&int(game.gil)==gil+5&&game.carried==0,"both are one party with one purse");checked.page(menu,"cheats, together");
        cheat(Menu::Cheat::unite);expect(menu.event()==Menu::Event::refused,"once is enough");
        cheat(Menu::Cheat::lead);expect(menu.event()==Menu::Event::refused,"nobody waits then");checked.page(menu,"cheats, nobody waits");
        to("order");
        expect(menu.places()==menu.members().size(),"now the places behind are shown");
        checked.page(menu,"order, all");
        menu.stand(menu.places()-1);checked.page(menu,"order, the last");
        const int last=game.party[menu.places()-1],front=game.party[0];
        menu.press(Key::ok);menu.press(Key::down);menu.press(Key::ok);
        expect(game.party[0]==last&&game.party[menu.places()-1]==front,"who went along fights now");
        // Everybody is asked for a page and for a spell or a thing, also who only goes along.
        menu.press(Key::back);
        for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]=="status"){menu.stand(i);menu.press(Key::ok);}
        expect(menu.choosing(),"it is asked whose page");
        for(std::size_t k=0;k<menu.members().size();++k){checked.page(menu,"whose page "+std::to_string(k));menu.press(Key::down);}
        menu.press(Key::up);menu.press(Key::ok);expect(menu.page()=="status"&&menu.character()==game.party[std::size_t(menu.members().back())],"the last one's page opens");checked.page(menu,"status of who goes along");
        cheat(Menu::Cheat::everything);cheat(Menu::Cheat::halve);
        to("items");
        for(std::size_t k=0;menu.stand(k);++k){menu.press(Key::ok);if(menu.listOpen())break;}
        expect(menu.listOpen()&&menu.offered().size()==menu.members().size(),"a thing is for everybody who goes along");
        if(menu.listOpen()){for(std::size_t k=0;k<menu.offered().size();++k){checked.page(menu,"on whom "+std::to_string(k));menu.press(Key::down);}}
        menu.game()=kept;
    }
    if(to("config")){
        checked.page(menu,"config");
        menu.press(Key::right);expect(menu.options[0].at==1,"a setting is changed");
        menu.press(Key::left);menu.press(Key::left);expect(menu.options[0].at==2,"and the other way round");
    }
    if(to("save")){
        expect(menu.cursor()==0,"the newest save is chosen first");
        Menu begun(module);
        Shown other(module);
        other.all[1].card->savedAt+=120;
        begun.saves=&other;
        for(std::size_t i=0;i<begun.entries().size();++i)if(begun.entries()[i]=="save"){begun.stand(i);begun.press(Key::ok);}
        expect(begun.page()=="save"&&begun.cursor()==1,"the newest save is chosen first, wherever it lies");
        checked.page(menu,"save");
        menu.press(Key::ok);expect(menu.offered().size()==3,"three things can be done with a save");checked.page(menu,"save, what");
        menu.press(Key::down);menu.press(Key::ok);checked.page(menu,"save, not loaded");expect(checked.says("newer FFSeraph")&&menu.page()=="save","why it is not loaded is said");
        menu.press(Key::ok);menu.press(Key::up);menu.press(Key::ok);expect(menu.listOpen()&&menu.cursor()==0,"Delete asks again and keeps it unless told otherwise");
        checked.page(menu,"save, delete");menu.press(Key::ok);expect(places.all[0].there,"kept");
        menu.stand(4);checked.page(menu,"save, damaged");menu.press(Key::ok);expect(menu.offered().size()==2,"a damaged one cannot be loaded");checked.page(menu,"save, damaged, what");
        menu.press(Key::down);menu.press(Key::ok);menu.press(Key::down);menu.press(Key::ok);expect(!places.all[4].there,"deleted");checked.page(menu,"save, deleted");
        menu.stand(std::size_t(savedGameSlots)-1);checked.page(menu,"save, the last place");menu.press(Key::ok);expect(!menu.listOpen()&&places.all.back().there,"an empty place is saved to at once");checked.page(menu,"saved");
    }
    // Stepping through a page with columns comes to every cell and stays on them.
    if(to("items")){
        const auto many=std::size_t(std::count_if(menu.game().bag.begin(),menu.game().bag.end(),[](const auto& b){return b.number>=0;}));
        std::set<std::size_t> seen;
        for(std::size_t k=0;k<many;++k){seen.insert(menu.cursor());menu.press(Key::right);}
        expect(seen.size()==many,"Right comes to every item");
        for(std::size_t k=0;k<2*many+3;++k){menu.press(k%5?Key::down:Key::up);expect(many==0||menu.cursor()<many,"Down stays on the items");}
        expect(!menu.stand(many),"there is no line after the last");
    }
}
}
int main(int argc,char** argv){try{
    if(argc<2)throw std::runtime_error("Expected the example module");
    all(loadModule(argv[1]));
    if(argc>2&&std::filesystem::exists(std::filesystem::path(argv[2])/"ffseraph-game.txt"))all(loadModule(argv[2])); // another module, not a folder of them
    else if(argc>2)for(const auto& entry:readShelf(argv[2])){
        if(!entry.wrong.empty()){std::cout<<entry.name<<": left out: "<<entry.wrong<<'\n';continue;}
        const int before=wrong;
        all(loadModule(entry.folder));
        std::cout<<entry.name<<": "<<(wrong==before?"every page as it should be":std::to_string(wrong-before)+" faults")<<'\n';
    }
    // The picture of a character: without the clear dots around it.
    ImagePixels sheet{4,4,std::vector<std::uint8_t>(64)};
    sheet.rgba[(2*4+1)*4+3]=255;sheet.rgba[(3*4+2)*4+3]=255;
    const auto cut=trimmed(sheet,0,0,4,4);
    expect(cut.width==2&&cut.height==2&&cut.rgba[3]==255&&cut.rgba[7]==0,"a picture is cut to its dots");
    expect(trimmed(sheet,0,0,1,1).rgba.empty()&&trimmed(sheet,3,3,2,2).rgba.empty(),"no picture where there is none");
    // Dimensions' menu: who is well waits for battle looking left, who is weak kneels, who has fallen lies.
    const Module example=loadModule(argv[1]);
    Portraits portraits(example);
    const auto dot=[](const ImagePixels* p,int x,int y){const auto* d=p?&p->rgba[(std::size_t(y)*std::size_t(p->width)+std::size_t(x))*4]:nullptr;return d?std::array<int,3>{d[0],d[1],d[2]}:std::array<int,3>{-1,-1,-1};};
    const auto* well=portraits.of(0,-1,64,64);const auto* weak=portraits.of(0,-1,64,64,Condition::weak);const auto* fallen=portraits.of(0,-1,64,64,Condition::fallen);
    expect(well&&well->width==16&&well->height==38&&dot(well,8,20)==std::array<int,3>{150,80,190}&&dot(well,1,5)==std::array<int,3>{240,240,240},"the picture in the menu waits for battle and looks left");
    expect(dot(weak,8,20)==std::array<int,3>{150,80,194},"who is weak kneels");
    expect(fallen&&fallen->width==40&&fallen->height==16&&dot(fallen,30,8)==std::array<int,3>{90,90,100},"who has fallen lies");
    expect(!portraits.of(0,-1,64,37),"a picture that does not fit is not made smaller");
    std::cout<<drawn<<" pages drawn, "<<wrong<<" faults\n";
    return wrong?1:0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
