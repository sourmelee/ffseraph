// Every party menu page in each menu look (party_pages.h), for the screens
// FFSeraph runs on and both font widths: windows on the page without
// overlapping, text and cursor inside it, and drawing that changes nothing.
#include "party_pages.h"
#include "page_checks.h"
#include "story_save.h"
#include <iostream>
using namespace seraph;
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
    check(argc==3,"Expected assets and the field fixture");const std::filesystem::path root=argv[1],path=argv[2];
    const auto source=readStoryCheckpoint(path);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    auto configure=[&](FieldStoryRuntime& s){const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,&messages,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,&messages,width](int bank,int id,int w){check(bank==0,"Message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};};
    auto restore=[&](const StoryCheckpoint& c){StoryReplay replay(c,c.assets,10,root,configure);while(!replay.step()){}return replay.take();};
    StoryJournal journal=source.journal;journal.inputs.pop_back();journal.ticks-=32;
    auto s=std::make_unique<FieldStoryRuntime>(root,source.seed);configure(*s);
    // A new game can open the party menu before any battle has started.
    check(!s->battleSystemMessage(23).empty(),"No system messages before the first battle");
    for(const auto& a:journal.inputs)for(unsigned n=0;n<a.repeat;++n)check(!applyStoryInput(*s,a).service,"Verified prefix service");
    constexpr std::uint32_t pad=fieldMenuConsoleInput|fieldItemsSortInput|fieldReserveInput,up=0x20000,down=0x80000,right=0x40000,ok=0x100000,back=0x400000;
    auto tick=[&](std::uint32_t keys=0){StoryInput a;a.keys=keys;a.confirm=(keys&ok)!=0;journal.append(a);check(!applyStoryInput(*s,a).service,"Menu reached a field service");};
    for(int i=0;i<30&&!s->canOpenFieldMenu();++i)tick();
    StoryInput open;open.kind=StoryInput::Kind::fieldMenuRest;journal.append(open);applyStoryInput(*s,open);
    for(int i=0;i<40&&!(s->fieldMenu.active()&&s->fieldMenu.state.view().i32(4)==1);++i)tick();
    check(s->fieldMenu.active(),"The party menu did not open");
    s->battlePersistent.learnedJobs=~0U; // the fullest Job page
    auto& menu=s->fieldMenu;const auto v=menu.state.view();
    auto press=[&](std::uint32_t key){tick(key|pad);tick(pad);};

    check(partyPageScale(1280,720)==2&&partyPageScale(1920,1080)==3&&partyPageScale(640,480)==1&&partyPageScale(400,240)==1&&
        partyPageScale(320,240)==1&&partyPageScale(960,544)==2&&partyPageScale(854,480)==2&&partyPageScale(800,480)==1&&partyPageScale(1080,2340)==3&&partyPageScale(1280,720,50)==1&&partyPageScale(1280,720,300)==3,"Page scale");
    int drawn=0,cut=0;
    int wrong=0;const auto expect=[&](bool good,const std::string& why){if(!good&&++wrong<=40)std::cerr<<why<<'\n';};
    const auto layouts=[&](const std::string& name,bool cursor){
        const auto before=storyStateFingerprint(*s);
        constexpr std::array<int,2> sizes[]{{640,360},{640,480},{1280,480},{480,272},{400,240},{320,240},{360,780},{540,1170}};
        for(int look=0;look<3;++look)for(const auto& size:sizes)for(int wide:{6,8})for(int hold:{0,1,2}){const bool pointer=hold>0; // buttons, a mouse, a finger
            const auto where=name+" look "+std::to_string(look)+" "+std::to_string(size[0])+"x"+std::to_string(size[1])+" font "+std::to_string(wide);
            std::map<int,int> scroll;PartyPageStyle style;
            style.look=look;style.width=size[0];style.height=size[1];style.step=wide==6?15:14;style.pointer=pointer;if(hold==2)style.finger=size[1]>size[0]?34:size[1]<300||size[0]<430?22:28;style.scroll=&scroll;
            style.measure=[wide](const std::string& t){return int(t.size())*wide;};
            style.location="Overworld";style.time="12:34";
            const auto p=partyPages(menu,s->scene.partyMembers->ids(),s->battlePersistent,s->memberTables,123456,
                [&](int id){return s->battleSystemMessage(id);},s->banks.inventory.get(),style);
            const auto inside=[&](std::array<int,4> r){return r[0]>=0&&r[1]>=0&&r[2]>0&&r[3]>0&&r[0]+r[2]<=size[0]&&r[1]+r[3]<=size[1];};
            const auto shown=[](std::array<int,4> r){return std::to_string(r[0])+","+std::to_string(r[1])+","+std::to_string(r[2])+","+std::to_string(r[3]);};
            expect(!p.windows.empty()&&!p.text.empty(),where+": empty page");
            for(const auto& t:p.text)expect(t.text.find('\n')==std::string::npos,where+": a line break is drawn: "+t.text);
            const auto over=[&](std::size_t i){return std::find(p.overlays.begin(),p.overlays.end(),int(i))!=p.overlays.end();};
            for(std::size_t i=0;i<p.windows.size();++i){
                expect(inside(p.windows[i]),where+": window off the page "+shown(p.windows[i]));
                for(std::size_t j=0;j<i;++j)if(!over(i)&&!over(j)){
                    const auto &a=p.windows[i],&b=p.windows[j];
                    expect(a[0]+a[2]<=b[0]||b[0]+b[2]<=a[0]||a[1]+a[3]<=b[1]||b[1]+b[3]<=a[1],where+": windows overlap "+shown(a)+" and "+shown(b));
                }
            }
            // Every member picture stays in one window and clear of the others,
            // and nothing is drawn outside the room given to the pictures.
            for(std::size_t i=0;i<p.pictures.size();++i){
                const auto& a=p.pictures[i];
                expect(std::any_of(p.windows.begin(),p.windows.end(),[&](const auto& w){return a[0]>=w[0]&&a[1]>=w[1]+2&&a[0]+a[2]<=w[0]+w[2]&&a[1]+a[3]<=w[1]+w[3]-2;}),where+": picture leaves its window "+shown(a));
                expect(a[2]>=34&&a[3]>=46,where+": picture room too small "+shown(a));
                for(std::size_t j=0;j<i;++j){const auto& b=p.pictures[j];
                    expect(a[0]+a[2]<=b[0]||b[0]+b[2]<=a[0]||a[1]+a[3]<=b[1]||b[1]+b[3]<=a[1],where+": pictures overlap "+shown(a)+" and "+shown(b));}
            }
            if(!p.sprites.rgba.empty()&&name.rfind("status",0)!=0)for(int y=0;y<size[1];++y)for(int x=0;x<size[0];++x)
                if(p.sprites.rgba[4*(std::size_t(y)*unsigned(size[0])+unsigned(x))+3]&&std::none_of(p.pictures.begin(),p.pictures.end(),[&](const auto& a){return x>=a[0]&&y>=a[1]&&x<a[0]+a[2]&&y<a[1]+a[3];})){
                    expect(false,where+": picture drawn outside its room at "+std::to_string(x)+","+std::to_string(y));y=size[1];break;}
            for(const auto& t:p.text)expect(t.x>=0&&t.y>=0&&t.x<size[0]&&t.y+t.height<=size[1]+2,where+": text off the page: "+t.text);
            for(const auto& r:p.selections)expect(inside(r),where+": cursor off the page "+shown(r));
            for(const auto& c:p.commands)expect(inside(c.rect),where+": bar entry off the page "+shown(c.rect));
            if(cursor)expect(!p.selections.empty(),where+": no cursor");
            expect(p.space==size,where+": page size");
            expect((pointer&&v.i32(0x10))==std::any_of(p.commands.begin(),p.commands.end(),[](const auto& c){return c.key==0x400000U;}),where+": Back button");
            ++drawn;cut+=cutTexts(p,style.measure,{"Leather"},[&](const std::string& t){expect(false,where+": cut text: "+t);});
        }
        expect(storyStateFingerprint(*s)==before,name+": drawing changed the game");
    };
    const auto page=[&](int entry,int screen){
        for(int i=0;i<24&&v.i32(0x20)!=entry;++i)press(((v.i32(0x20)^entry)&1)?right:down);
        press(ok);if(v.i32(0x10)!=screen&&v.i32(0x40)==1){layouts("choose a member",true);press(ok);}
        for(int i=0;i<10&&v.i32(0x10)!=screen;++i)tick(pad);
        check(v.i32(0x10)==screen,"Menu page "+std::to_string(screen));
    };
    const auto leave=[&]{for(int i=0;i<12&&v.i32(0x10)!=0;++i)press(back);check(v.i32(0x10)==0,"Back to the main page");if(v.i32(0x40)==1)press(back);};
    layouts("main",false);
    // Without the grid input Up and Down walk the ten commands in one column.
    {
        const int first=v.i32(0x20);tick(down|fieldItemsSortInput|fieldReserveInput);tick();check(v.i32(0x20)==(first+1)%10,"One column: Down");
        tick(up|fieldItemsSortInput|fieldReserveInput);tick();check(v.i32(0x20)==first,"One column: Up");
    }
    page(2,3);layouts("items",true);press(up);check(menu.itemSortFocus,"Sort");layouts("sort items",true);press(down);press(ok);layouts("use an item",false);leave();
    page(3,4);layouts("magic",false);press(ok);layouts("spells",false);leave();
    page(4,5);layouts("equipment",true);press(up);layouts("equipment commands",true);press(down);press(ok);layouts("equipment list",true);leave();
    page(1,2);layouts("abilities",false);for(int i=0;i<8&&v.i32(0x40)!=1;++i){press(ok);if(v.i32(0x40)!=1)press(down);}layouts("ability list",true);leave();
    page(0,1);layouts("jobs",true);press(ok);layouts("job list",true);press(ok);layouts("job preview",false);leave();
    page(5,6);layouts("status",false);press(right);layouts("status page 2",false);leave();
    page(6,7);layouts("rows",true);press(ok);layouts("row picked",true);press(ok);leave();
    page(7,8);layouts("config",true);leave();
    page(8,9);layouts("quick save",true);leave();
    // A settings page: every row can be reached and stays on the page, and so
    // do the question and the bar.
    for(int look=0;look<3;++look)for(const auto& size:std::array<std::array<int,2>,4>{{{640,360},{400,240},{320,240},{360,780}}})for(int wide:{6,8})for(int hold:{0,1,2}){const bool pointer=hold>0; // buttons, a mouse, a finger
        std::map<int,int> scroll;PartyPageStyle style;
        style.look=look;style.width=size[0];style.height=size[1];style.pointer=pointer;if(hold==2)style.finger=size[1]>size[0]?34:size[1]<300||size[0]<430?22:28;style.scroll=&scroll;
        style.measure=[wide](const std::string& t){return int(t.size())*wide;};
        const auto within=[&](const std::array<int,4>& r){return r[2]>0&&r[3]>0&&r[0]>=0&&r[1]>=0&&r[0]+r[2]<=size[0]&&r[1]+r[3]<=size[1];};
        SettingsPage settings;settings.id=1;settings.title="Config";settings.tabs={"Game","FFSeraph","Boosts"};settings.tab=2;settings.hint="About this row.";
        for(int i=0;i<17;++i)settings.rows.push_back({"Row number "+std::to_string(i),i==3?"Automatic (Pixel-perfect crop)":i<12?"Off":"",i<12});
        for(settings.cursor=0;settings.cursor<17;++settings.cursor){
            const auto p=settingsPage(settings,style);
            check(p.selections.size()==1&&within(p.selections[0]),"Settings cursor");cut+=cutTexts(p,style.measure,{},[&](const std::string& t){check(false,"Settings: cut text: "+t);});
            check(std::any_of(p.members.begin(),p.members.end(),[&](const auto& m){return m.slot==settings.cursor&&within({std::max(0,m.rect[0]),m.rect[1],m.rect[2]-std::max(0,-m.rect[0]),m.rect[3]});}),"Settings row");
            for(const auto& t:p.text)check(t.x>=0&&t.y>=0&&t.x+(t.flags?t.width:std::min(t.width,int(t.text.size())*wide))<=size[0]&&t.y+t.height<=size[1]+2,"Settings text "+t.text);
        }
        settings.cursor=0;settings.question="99 of each usable item? The save will be marked Assisted.";
        const auto asked=settingsPage(settings,style);
        check(asked.answers.size()==2&&within(asked.answers[0])&&within(asked.answers[1])&&asked.selections.size()==1,"Settings question");
        settings.question.clear();settings.slider.shown=true;settings.slider.title="EXP";settings.slider.value=100;
        const auto bar=settingsPage(settings,style);
        check(within(bar.slider)&&within(bar.sliderValue)&&bar.selections.empty()&&bar.fills.size()==2,"Settings bar");
    }
    check(!wrong,std::to_string(wrong)+" layout errors");
    std::cout<<drawn<<" pages laid out, "<<cut<<" texts scroll in their rows\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
