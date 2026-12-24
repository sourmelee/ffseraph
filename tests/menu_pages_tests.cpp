// The save lists, command menus and the title's menu in each menu look, for
// the screens FFSeraph runs on and both font widths. No game data needed.
#include "menu_pages.h"
#include "scene_pages.h"
#include "page_checks.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace seraph;
using Rect=std::array<int,4>;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
int main(){try{
    int drawn=0,cut=0;
    for(int look=0;look<3;++look)for(const auto& size:std::array<std::array<int,2>,9>{{{640,360},{640,480},{1280,480},{640,400},{480,272},{400,240},{320,240},{360,780},{540,1170}}})
    for(int wide:{6,8})for(int hold:{0,1,2}){const bool pointer=hold>0; // buttons, a mouse, a finger
        const std::string where=" (look "+std::to_string(look)+", "+std::to_string(size[0])+"x"+std::to_string(size[1])+", "+std::to_string(wide)+")";
        std::map<int,int> scroll;PartyPageStyle style;
        style.look=look;style.width=size[0];style.height=size[1];style.pointer=pointer;if(hold==2)style.finger=size[1]>size[0]?34:size[1]<300||size[0]<430?22:28;style.scroll=&scroll;
        style.measure=[wide](const std::string& t){return int(t.size())*wide;};
        const auto within=[&](Rect r){return r[2]>0&&r[3]>0&&r[0]>=0&&r[1]>=0&&r[0]+r[2]<=size[0]&&r[1]+r[3]<=size[1];};
        std::vector<std::string> shown; // names a page only shows, which scroll by themselves
        const auto sound=[&](const FieldMenuPresentation& p,const std::string& name){
            ++drawn;cut+=cutTexts(p,style.measure,shown,[&](const std::string& t){check(false,name+": cut text: "+t+where);});
            for(const auto& t:p.text)check(t.text.find('\n')==std::string::npos,name+": a line break is drawn: "+t.text+where);
            for(const auto& r:p.windows)check(within(r),name+": window off the page"+where);
            for(const auto& r:p.selections)check(within(r),name+": cursor off the page"+where);
            for(const auto& m:p.members)check(within(m.rect),name+": row off the page"+where);
            for(const auto& r:p.answers)check(within(r),name+": answer off the page"+where);
            for(const auto& t:p.text)check(t.x>=0&&t.y>=-1&&t.x+(t.flags&6?t.width:std::min(t.width,int(t.text.size())*wide))<=size[0]&&t.y+t.height<=size[1]+2,
                name+": text off the page: "+t.text+where);
            for(const auto& f:p.faces){
                const Rect body{f.at[0]+12,f.at[1]+2,32,46}; // the member inside the picture
                check(within(body),name+": picture off the page"+where);
                bool inside=false;
                for(const auto& w:p.windows)inside=inside||(body[0]>=w[0]&&body[1]>=w[1]&&body[0]+body[2]<=w[0]+w[2]&&body[1]+body[3]<=w[1]+w[3]);
                check(inside,name+": picture across a window"+where);
                for(const auto& g:p.faces)check(&f==&g||f.at[1]!=g.at[1]||std::abs(f.at[0]-g.at[0])>=26,name+": pictures overlap"+where);
            }
        };
        FileEntry save;save.save=true;save.location="Yggdrasil: Middle Level";save.time="99:59";save.gil="99,999,999 gil";
        for(auto& m:save.party)m={"Graham","Black Mage","99","9999","9999","999","999",true};
        FilePage files;files.title="Load";files.note="1 / 30";files.hint="Choose a file to load.";
        for(int i=0;i<30;++i){
            FileEntry e;if(i%3!=1){e=save;e.assisted=i%2;}else e.notice="This save needs different game data.";
            e.label="File "+std::to_string(i+1);files.files.push_back(e);
        }
        for(bool pinned:{false,true}){
            if(pinned){files.pinned=save;files.pinned->label="Received";}
            for(files.cursor=0;files.cursor<30;++files.cursor){
                const auto p=filePage(files,style);
                sound(p,"files");
                check(p.selections.size()==1&&p.pageRows>0,"One file is chosen"+where);
                check(std::any_of(p.members.begin(),p.members.end(),[&](const auto& m){return m.slot==files.cursor;}),"The chosen file is in view"+where);
            }
            files.cursor=4;files.question="Replace File 5 with the received save?";files.answers={"Replace","Choose another"};
            const auto asked=filePage(files,style);sound(asked,"question");
            check(asked.answers.size()==2&&asked.selections.size()==1&&!asked.overlays.empty(),"The question takes the cursor"+where);
            files.question.clear();
        }
        sound(filePage({0,"Send a save","","No ordinary saves or Quick Save found.",{},{}},style),"no files");

        CommandPage commands;commands.title="Save Transfer";commands.hint="Connect both devices to the same Wi-Fi or LAN.";
        for(int i=0;i<12;++i)commands.rows.push_back("Living room device "+std::to_string(i));
        for(commands.cursor=0;commands.cursor<12;++commands.cursor){
            const auto p=commandPage(commands,style);sound(p,"commands");
            check(p.selections.size()==1,"One command is chosen"+where);
        }
        {   // Under a finger the list stands between two rows, cut at its window's edges.
            CommandPage many=commands;many.cursor=0;for(int i=0;i<40;++i)many.rows.push_back("Another device "+std::to_string(i));
            const auto still=commandPage(many,style);check(still.listViews.size()==1&&still.listViews[0].offset==0&&still.clips.empty(),"A list to move"+where);
            const auto view=still.listViews[0];ListSlide slide{view.id,view.rowHeight*3+view.rowHeight/2.0};
            auto moved=style;moved.slide=&slide;many.cursor=4;const auto p=commandPage(many,moved);
            check(p.clips.size()==1&&p.listViews[0].offset==std::lround(slide.offset)&&p.members.size()==std::size_t(view.visible+1),"Between two rows"+where);
            const auto& c=p.clips[0].rect;check(c[1]>=view.rect[1]&&c[1]+c[3]<=view.rect[1]+view.rect[3]&&p.clips[0].textEnd-p.clips[0].text==std::size_t(view.visible+1),"The rows are cut at the window"+where);
            check(scroll.at(view.id)==(std::lround(slide.offset)+view.rowHeight/2)/view.rowHeight,"The list keeps its place"+where);
            slide.offset=1e6;many.cursor=51;const auto end=commandPage(many,moved);check(end.clips.empty()&&end.members.back().slot==51,"The last row"+where);
            scroll.clear();
        }
        commands.cursor=0;commands.rows={"Codes match","Cancel"};commands.code="1234 5678";commands.file=save;commands.file->label="Sending";
        sound(commandPage(commands,style),"pairing");
        CommandPage pause;pause.title="Pause";pause.over=true;pause.rows={"Resume","Load Game","Options","Debug Tools","Return to Title"};
        const auto over=commandPage(pause,style);sound(over,"pause");
        check(over.members.size()==5&&over.windows.size()==1,"The pause menu is one window"+where);

        ShopPage shop;shop.title="Weapon Shop";shop.gil="99,999,999 Gil";shop.compares=true;shop.owned="99";shop.equipped="5";
        shop.hint="ATK 83 \nSometimes causes Petrify."; // the game's own descriptions have line breaks
        shop.item="Sagittarius Bow";shop.total="99,999,999 Gil";shop.quantity=99;
        for(int i=0;i<17;++i)shop.offers.push_back({i?"Offer "+std::to_string(i):"Sagittarius Bow","99","99,999",i%4?80:-1,i%5!=0});
        for(int i=0;i<5;++i)shop.party.push_back({i,"Graham","Can't equip","ATK +123  DEF -12  MDEF -12","+123","Takes off Sagittarius Bow",0xffffffff});
        for(int kind=0;kind<4;++kind){ // equipment, items, magic, selling
            shop.selling=kind==3;shop.columns=shop.selling?2:1;shop.single=kind==2;shop.compares=kind==0||kind==3;
            const auto party=shop.party;if(kind)shop.party.clear();
            for(shop.cursor=0;shop.cursor<17;++shop.cursor){
                const auto p=shopPage(shop,style);sound(p,"shop");
                check(p.selections.size()==1&&std::any_of(p.members.begin(),p.members.end(),[&](const auto& m){return m.slot==shop.cursor;}),"The chosen offer is in view"+where);
                check(kind||p.faces.size()==5,"The party stands beside equipment"+where);
            }
            shop.cursor=0;
            for(shop.command=0;shop.command<(pointer?2:3);++shop.command)check(shopPage(shop,style).selections.size()==1,"The cursor is on a shop command"+where);
            shop.command=-1;shop.asking=true;
            const auto p=shopPage(shop,style);sound(p,"shop question");
            check(p.selections.empty()&&!p.overlays.empty(),"The question stands over the shop"+where);
            for(const auto& c:p.commands)check(within(c.rect),"A shop button is off the page"+where);
            if(pointer)for(std::uint32_t key:{0x100000U,0x400000U})check(std::any_of(p.commands.begin(),p.commands.end(),[&](const auto& c){return c.key==key;}),"The question has its buttons"+where);
            shop.asking=false;shop.party=party;
        }

        NamePage name;name.caption="Please enter a name.";name.name="Graham";name.hint="Type or pick letters  X Done";name.member=1;
        for(int i=0;i<30;++i)name.letters.push_back(i==29?"SP":std::string(1,char('A'+i%26)));
        for(bool keyboard:{false,true}){
            name.commands={"ABC","abc","123","Back","Default","Done"};if(keyboard)name.commands.push_back("Keyboard");
            for(name.cursor=0;name.cursor<30+int(name.commands.size());++name.cursor){
                const auto p=namePage(name,style);sound(p,"name");
                check(p.selections.size()==1&&p.members.size()==30+name.commands.size()&&(p.pageRows==1||p.pageRows==2)&&p.faces.size()==1&&within(p.view),"The name screen has every cell"+where);
                for(const auto& a:p.members)for(const auto& b:p.members)check(&a==&b||a.rect[0]+a.rect[2]<=b.rect[0]||b.rect[0]+b.rect[2]<=a.rect[0]||a.rect[1]+a.rect[3]<=b.rect[1]||b.rect[1]+b.rect[3]<=a.rect[1],"Cells overlap"+where);
                // The hand (body and tip) stays on the page.
                if(!pointer)check(p.selections[0][0]>=style.handBody-2,"No room for the hand"+where);
            }
        }
        MapPage map;map.hint="List  Zoom";
        for(int n:{0,3,40}){
            map.places.clear();for(int i=0;i<n;++i)map.places.push_back(i?"Mt. Lux: East Base":"Northern Cave Entrance");
            for(map.cursor=n?0:-1;map.cursor<n;++map.cursor){
                const auto p=mapPage(map,style);sound(p,"map");
                check(p.view[2]==p.view[3]&&p.view[2]>=120&&within(p.view)&&int(p.selections.size())==(n&&map.cursor>=0),"The map is a square on the page"+where);
                if(!n)break;
            }
        }
        HelpPage help;help.title="Changing Equipment During Battle";help.hint="Read  Back";
        for(int i=0;i<15;++i)help.topics.push_back("Changing Equipment During Battle");
        for(help.cursor=0;help.cursor<15;++help.cursor)sound(helpPage(help,style),"help topics");
        help.reading=true;for(int i=0;i<60;++i)help.lines.push_back(i%7==6?"":i%7==5?"the end.":"A line of help that the original breaks for its own screen, word by word,");
        for(help.top=0;help.top<400;++help.top){
            const auto p=helpPage(help,style);sound(p,"help text");const auto& l=p.listViews.at(0);
            check(l.cursor==std::min(help.top,std::max(0,l.rows-l.visible)),"Help keeps its line"+where);
            if(l.cursor<help.top)break;
        }
        // What a battle brought has the room above the battle windows.
        if(size[1]==240||size[1]==360){
            auto above=style;above.height=size[1]==240?(size[0]==320?115:150):220;
            const auto fits=[&](const FieldMenuPresentation& p,const std::string& what){
                sound(p,what);for(const auto& r:p.windows)check(r[1]+r[3]<=above.height,what+": under the battle windows"+where);};
            VictoryPage won;won.totals={{"Gil","9999999"},{"EXP","9999999"},{"AP","999"}};won.titles={"NEXT","EXP","AP"};
            for(int i=0;i<5;++i)won.rows.push_back({"Graham",i==1?"LEVEL UP":"9999999",i==2?"LEVEL UP":"999"});
            for(bool right:{false,true}){won.right=right;fits(victoryPage(won,above),"victory");}
            shown={"Sagittarius Bow"};
            std::vector<SpoilsItem> items;for(int i=0;i<10;++i){items.push_back({i?"Shining Sword":"Sagittarius Bow",99,60});fits(spoilsPage("Received an item.",items,above),"spoils");}
            shown.clear();
        }

        const Rect logo{size[0]/16,size[1]/8,size[0]*10/16,size[1]*3/8};
        const bool below=titleMenuBelow(style,logo);
        check(below||look==0,"Only FFD puts the menu beside the logo"+where);
        for(const auto& rows:{std::vector<std::string>{"New Game","Load Game","More"},{"Resume","Continue Quick Save","New Game","Load Game","More"}}){
            const auto p=titlePage({rows,1,"This Quick Save belongs to different game data.","0.3.5",logo},style);sound(p,"title");
            const auto& menu=p.lists.at(0);
            check(below?menu[1]>=logo[1]+logo[3]:menu[0]>=logo[0]+logo[2],"The title menu covers the logo"+where);
            check(p.members.size()==rows.size(),"Every title command is in view"+where);
        }
    }
    std::cout<<drawn<<" menu pages laid out, "<<cut<<" texts scroll in their rows\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
