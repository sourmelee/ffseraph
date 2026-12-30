// The screen of a battle (src/neutral/battle_screen.h, battle_page.h): battles
// of made-up modules are played with keys and taps by lot, and what is drawn
// is looked at in every look, for many sizes, with buttons, a mouse and a
// finger: nothing lies outside, no window over another, no text is cut, and a
// tap on a line finds that line.
//
//   seraph_neutral_battle_page_tests MODULE_FOLDER [BATTLES] [SEED]
#include "../src/neutral/battle_art.h"
#include "../src/neutral/battle_screen.h"
#include "../src/neutral/pages.h"
#include "page_checks.h"
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <stdexcept>
using namespace seraph;
using namespace seraph::neutral;
namespace {
using Box=std::array<int,4>;
int wrong=0;long long drawn=0;
void expect(bool good,const std::string& why){if(!good&&++wrong<=40)std::cerr<<why<<'\n';}
std::string shown(const Box& r){return "["+std::to_string(r[0])+" "+std::to_string(r[1])+" "+std::to_string(r[2])+" "+std::to_string(r[3])+"]";}
bool apart(const Box& a,const Box& b){return a[0]+a[2]<=b[0]||b[0]+b[2]<=a[0]||a[1]+a[3]<=b[1]||b[1]+b[3]<=a[1];}
bool holds(const Box& r,int x,int y){return x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];}
using Open=BattleScreen::Open;
const char* said(Open o){constexpr const char* names[]{"nothing","commands","list","sum","wheels","targets","results"};return names[int(o)];}

struct Looker {
    const Module& module;
    BattlePictures pictures{module};
    BattleArt art{pictures.art()};
    std::map<Open,int> seen;
    void page(const BattleScreen& b,const std::string& name,std::mt19937& lot){
        constexpr std::array<int,2> sizes[]{{640,360},{853,480},{640,480},{1280,480},{480,272},{400,240},{320,240},{360,780},{540,1170}};
        ++seen[b.open()];
        const int look=int(lot()%3),wide=lot()%2?6:8,hold=int(lot()%3);
        for(const auto& size:sizes){
            const auto where=module.module+": "+name+", "+said(b.open())+" look "+std::to_string(look)+" "+std::to_string(size[0])+"x"+std::to_string(size[1])+" font "+std::to_string(wide)+" hold "+std::to_string(hold);
            std::map<int,int> scroll;
            PartyPageStyle style;
            style.look=look;style.width=size[0];style.height=size[1];style.step=wide==6?15:14;style.pointer=hold>0;style.scroll=&scroll;
            if(hold==2)style.finger=size[1]>size[0]?34:size[1]<300||size[0]<430?22:28;
            style.measure=[wide](const std::string& t){int letters=0;for(const unsigned char c:t)letters+=(c&0xC0)!=0x80;return letters*wide;};
            style.prompts=[](std::string t){for(const char* key:{"{confirm}","{cancel}","{order}"})for(auto at=t.find(key);at!=std::string::npos;at=t.find(key))t.replace(at,std::string(key).size(),"[]");return t;};
            const auto p=battlePage(b,style,art);
            ++drawn;
            const auto inside=[&](const Box& r){return r[0]>=0&&r[1]>=0&&r[2]>0&&r[3]>0&&r[0]+r[2]<=size[0]&&r[1]+r[3]<=size[1];};
            expect(!p.windows.empty()&&p.space==size,where+": empty page");
            for(std::size_t i=0;i<p.windows.size();++i){
                expect(inside(p.windows[i]),where+": window off the page "+shown(p.windows[i]));
                for(std::size_t j=0;j<i;++j)expect(apart(p.windows[i],p.windows[j]),where+": windows overlap "+shown(p.windows[i])+" and "+shown(p.windows[j]));
            }
            if(b.open()!=Open::results){
                expect(p.sprites.width==size[0]&&p.sprites.height>size[1]/3&&p.sprites.height<=size[1]&&p.sprites.rgba.size()==std::size_t(p.sprites.width)*std::size_t(p.sprites.height)*4,where+": no field");
                for(const auto& w:p.windows)if(w[1]<p.sprites.height&&w[2]>4&&w[3]>4) // windows are not painted over
                    expect(p.sprites.rgba[(std::size_t(w[1]+2)*std::size_t(size[0])+std::size_t(w[0]+2))*4+3]==0,where+": the field lies over a window "+shown(w));
            }
            for(const auto& t:p.text){
                expect(t.text.find('\n')==std::string::npos&&t.text.find('{')==std::string::npos,where+": drawn as it stands: "+t.text);
                expect(t.x>=-1&&t.y>=-1&&t.x+t.width<=size[0]+1&&t.y+t.height<=size[1]+2,where+": text off the page: "+t.text+" "+shown({t.x,t.y,t.width,t.height}));
                const int x=t.x+t.width/2,y=t.y+t.height/2;
                expect(y<p.sprites.height||std::any_of(p.windows.begin(),p.windows.end(),[&](const auto& w){return holds(w,x,y);}),where+": text in no window: "+t.text);
            }
            for(const auto& f:p.fills)expect(inside(f.rect),where+": gauge off the page "+shown(f.rect));
            for(const auto& r:p.selections)expect(inside(r),where+": cursor off the page "+shown(r));
            const bool asks=!b.show()&&b.open()!=Open::nothing&&b.open()!=Open::results;
            expect(!asks||!p.selections.empty(),where+": no cursor");
            for(const auto& c:p.commands)expect(inside(c.rect),where+": entry off the page "+shown(c.rect));
            for(const auto& m:p.members)expect(inside(m.rect),where+": line off the page "+shown(m.rect));
            if(!b.show()&&b.open()==Open::list)for(const auto& m:p.members)expect(lineAt(p,m.rect[0]+m.rect[2]/2,m.rect[1]+m.rect[3]/2)==std::size_t(m.slot),where+": a tap on line "+std::to_string(m.slot)+" finds another");
            if(!b.show()&&(b.open()==Open::list||(b.open()==Open::commands&&b.beside()<0)))
                expect(std::any_of(p.members.begin(),p.members.end(),[&](const auto& m){return std::size_t(m.slot)==b.cursor();}),where+": the cursor's line is not shown");
            std::vector<std::string> names; // names a page only shows may be longer than their place: they scroll by themselves
            for(const auto& table:module.tables.all())if(const auto* column=table.find("name");column&&column->kind==ColumnKind::text)
                for(const auto& n:column->texts)if(n.size()>5||(n.size()>3&&table.name=="characters"))names.push_back(n);
            cutTexts(p,style.measure,names,[&](const std::string& t){expect(false,where+": cut text: "+t);});
        }
    }
};
void checkState(const BattleScreen& b,const std::string& where){
    const auto open=b.open();
    expect((b.who()>=0)==(open!=Open::nothing&&open!=Open::results),where+": somebody is asked while something is open");
    if(open==Open::commands)expect(b.beside()>=0||b.cursor()<b.commands().size(),where+": the cursor is on a command");
    if(open==Open::list)expect(b.cursor()<b.choices().size(),where+": the cursor is on a line");
    if(open==Open::targets)expect(b.aimed()&&!(b.aimed()&~b.aims().at),where+": the hand is on somebody who can be meant");
    if(open==Open::wheels)expect(b.stopped()<b.wheels().size(),where+": a wheel turns");
    if(open==Open::results)expect(b.leaf()<b.leaves().size()&&!b.leaves()[b.leaf()].lines.empty(),where+": there is something to read");
}
}
int main(int argc,char** argv){
    try{
        if(argc<2){std::cerr<<"usage: seraph_neutral_battle_page_tests MODULE_FOLDER [BATTLES] [SEED]\n";return 2;}
        const auto module=loadModule(argv[1]);
        const int battles=argc>2?std::atoi(argv[2]):60;
        std::mt19937 lot(argc>3?unsigned(std::atoi(argv[3])):1u);
        const auto any=[&](std::size_t n){return std::size_t(lot()%n);};
        Looker looker{module};
        Menu menu(module,7);
        const auto& rules=menu.rules();
        if(menu.battles().empty())throw std::runtime_error("the module has no battle");
        std::map<Battle::End,int> ends;
        std::set<std::string> deeds;
        for(int n=0;n<battles;++n){
            // The page of battles hands one over once.
            auto& game=menu.game();
            game=rules.newGame(std::uint32_t(lot()|1));
            rules.everything(game);
            if(rules.abilities())for(std::size_t i=0;i<game.characters.size();++i)for(const auto& own:rules.abilities()->list(game.characters[i]))rules.teach(game,int(i),own.first,true);
            for(std::size_t i=0;i<game.characters.size();++i)rules.join(game,int(i));
            std::vector<int> all;for(std::size_t i=0;i<game.characters.size();++i)all.push_back(int(i));
            for(auto& who:game.party){who=-1;if(!all.empty()&&any(5)){const auto k=any(all.size());who=all[k];all.erase(all.begin()+long(k));}}
            if(std::all_of(game.party.begin(),game.party.end(),[](int w){return w<0;}))game.party[0]=0;
            if(any(2))rules.everyLimit(game);
            for(auto& c:game.characters)if(rules.sockets())for(std::size_t s=0;s<c.stones.size();++s)if(any(3)==0)rules.put(game,c.row,s,int(any(game.stock.size())));
            for(const int who:game.party)if(who>=0){const auto w=rules.worth(game,who);game.characters[std::size_t(who)].hp=std::max(1,any(3)?w.hp:w.hp/9);game.characters[std::size_t(who)].mp=w.mp;}
            while(!menu.page().empty())menu.press(Menu::Key::back);
            for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]=="cheats"){menu.stand(i);menu.press(Menu::Key::ok);}
            const auto offered=menu.cheats();
            menu.stand(std::size_t(std::find(offered.begin(),offered.end(),Menu::Cheat::battles)-offered.begin()));menu.press(Menu::Key::ok);
            expect(menu.page()=="battles","the battles have a page");
            const auto line=any(menu.battles().size());
            menu.stand(line);menu.press(Menu::Key::ok);
            const auto battle=menu.takeBattle();
            expect(battle==menu.battles()[line]&&!menu.takeBattle(),"a battle is handed over once");
            if(!battle)break;

            const auto before=game;
            BattleScreen b(rules,game,*battle,{int(any(256)),any(2)!=0});
            const std::string where="battle "+std::to_string(*battle)+" ("+std::to_string(n)+")";
            bool runs=!any(5),there=true;
            long long steps=0;
            for(;there&&steps<120000;++steps){
                b.step(runs&&steps>900);
                checkState(b,where);
                if(!b.deed().name.empty())deeds.insert(b.deed().name);
                if(any(b.open()==Open::nothing?400:60)==0||(b.open()!=Open::nothing&&looker.seen[b.open()]<20))looker.page(b,where,lot);
                if(b.open()==Open::nothing&&!b.show())continue;
                if(any(b.open()==Open::nothing?12:7))continue;
                if(any(6)==0){const auto to=any(24);b.stand(to);checkState(b,where);}
                constexpr Menu::Key keys[]{Menu::Key::ok,Menu::Key::ok,Menu::Key::ok,Menu::Key::up,Menu::Key::down,Menu::Key::left,Menu::Key::right,Menu::Key::back,Menu::Key::next,Menu::Key::previous,Menu::Key::order};
                const auto key=keys[any(std::size(keys))];
                there=b.press(key);
                if(there)checkState(b,where);
                expect(there||b.open()==Open::results,where+": it is left when it is over");
            }
            ++ends[b.end()];
            if(b.end()==Battle::End::lost){
                expect(game.gil==before.gil&&game.party==before.party&&game.bag.size()==before.bag.size()&&std::equal(game.bag.begin(),game.bag.end(),before.bag.begin(),[](const BagPlace& x,const BagPlace& y){return x.number==y.number&&x.count==y.count;}),where+": a lost battle changes nothing");
                for(std::size_t i=0;i<game.characters.size();++i)expect(game.characters[i].hp==before.characters[i].hp&&game.characters[i].experience==before.characters[i].experience,where+": a lost battle hurts nobody");
            }
        }
        for(const auto o:{Open::commands,Open::list,Open::targets,Open::results,Open::nothing})expect(looker.seen[o]>0,std::string("never seen: ")+said(o));
        expect(ends[Battle::End::won]>0,"no battle is won");
        std::cout<<battles<<" battles on the screen: "<<ends[Battle::End::won]<<" won, "<<ends[Battle::End::lost]<<" lost, "<<ends[Battle::End::escaped]<<" left, "<<ends[Battle::End::no]<<" without an end; "<<drawn<<" pages looked at (";
        for(const auto& [open,many]:looker.seen)std::cout<<said(open)<<' '<<many<<(open==Open::results?")":", ");
        std::cout<<", "<<deeds.size()<<" named deeds\n";
        if(wrong)std::cerr<<wrong<<" faults\n";
        return wrong?1:0;
    }catch(const std::exception& e){std::cerr<<"FFSeraph: "<<e.what()<<'\n';return 1;}
}
