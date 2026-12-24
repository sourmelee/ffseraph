// The Equipment and Ability pages' command rows (Optimize, Remove all,
// Sort): FFSeraph's selectable entries over the original key actions.
#include "story_save.h"
#include <iostream>
using namespace seraph;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
    check(argc==3,"Expected assets and the field fixture");const std::filesystem::path root=argv[1],path=argv[2];
    const auto source=readStoryCheckpoint(path);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    auto configure=[&](FieldStoryRuntime& s){const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,&messages,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,&messages,width](int bank,int id,int w){check(bank==0,"Message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};};
    auto restore=[&](const StoryCheckpoint& c){StoryReplay replay(c,c.assets,10,root,configure);while(!replay.step()){}return replay.take();};
    StoryJournal journal=source.journal;journal.inputs.pop_back();journal.ticks-=32;
    auto s=std::make_unique<FieldStoryRuntime>(root,source.seed);configure(*s);
    for(const auto& a:journal.inputs)for(unsigned n=0;n<a.repeat;++n)check(!applyStoryInput(*s,a).service,"Verified prefix service");
    constexpr std::uint32_t pad=fieldMenuConsoleInput|fieldItemsSortInput,up=0x20000,down=0x80000,left=0x10000,right=0x40000,ok=0x100000,back=0x400000;
    auto tick=[&](std::uint32_t keys=0){StoryInput a;a.keys=keys;a.confirm=(keys&ok)!=0;journal.append(a);check(!applyStoryInput(*s,a).service,"Menu reached a field service");};
    for(int i=0;i<30&&!s->canOpenFieldMenu();++i)tick();
    check(s->canOpenFieldMenu(),"The fixture is not menu ready");
    StoryInput open;open.kind=StoryInput::Kind::fieldMenuRest;journal.append(open);applyStoryInput(*s,open);
    for(int i=0;i<40&&!(s->fieldMenu.active()&&s->fieldMenu.state.view().i32(4)==1);++i)tick();
    check(s->fieldMenu.active(),"The party menu did not open");
    auto& menu=s->fieldMenu;const auto v=menu.state.view();
    auto press=[&](std::uint32_t key){tick(key|pad);tick(pad);};
    auto plain=[&](std::uint32_t key){tick(key);tick();};
    auto page=[&](int entry,int screen){
        // Two columns: Right changes the column, Down the row.
        for(int i=0;i<24&&v.i32(0x20)!=entry;++i)press(((v.i32(0x20)^entry)&1)?right:down);
        if(v.i32(0x20)!=entry)std::cerr<<"entry "<<v.i32(0x20)<<" wanted "<<entry<<" screen "<<v.i32(0x10)<<" phase "<<v.i32(0x40)<<'\n';
        check(v.i32(0x20)==entry,"Main menu entry");
        press(ok);press(ok);for(int i=0;i<10&&v.i32(0x10)!=screen;++i)tick(pad);
        if(v.i32(0x10)!=screen)std::cerr<<"entry "<<v.i32(0x20)<<" screen "<<v.i32(0x10)<<'/'<<v.i32(0x14)<<" phase "<<v.i32(0x40)<<" notice "<<menu.notice<<'\n';
        check(v.i32(0x10)==screen,"Menu page");
    };
    auto view=[&]{return menu.presentation(s->scene.partyMembers->ids(),s->battlePersistent,s->memberTables,s->scene.money->wallets[0],
        [&](int id){return s->battleSystemMessage(id);},s->banks.inventory.get());};
    auto replays=[&]{StoryCheckpoint c;c.assets=source.assets;c.layout=10;c.seed=source.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;
        c.state=storyStateFingerprint(*s);c.journal=journal;const auto loaded=restore(c);
        return loaded->fieldMenu.commandFocus==menu.commandFocus&&storyStateFingerprint(*loaded)==c.state;};

    // Equipment: Optimize, Remove all, Sort above the five slots.
    page(4,5);
    check(menu.commandFocus==-1&&v.i32(0x2c)==0&&view().commands.size()==3,"Equipment opens on its first slot with three commands");
    plain(up);check(menu.commandFocus==-1&&v.i32(0x2c)==4,"Without the command row the slots wrap as before");
    plain(down);check(v.i32(0x2c)==0,"Back on the first slot");
    press(up);check(menu.commandFocus==0&&v.i32(0x2c)==0,"Up from the first slot reaches Optimize");
    check(view().selections.size()==1&&view().selections[0][1]<92,"The cursor is on the command row only");
    press(right);check(menu.commandFocus==1,"Right reaches Remove all");
    press(right);check(menu.commandFocus==2,"Right reaches Sort");
    press(right);check(menu.commandFocus==0,"The command row wraps");
    press(left);check(menu.commandFocus==2,"The command row wraps back");
    const int order=v.i32(0x2d4);
    press(ok);check(v.i32(0x2d4)==(order+1)%3&&menu.commandFocus==2,"Sort changes the order and keeps the cursor");
    check(replays(),"Sort from the command row replays");
    const auto equipped=[&]{const auto m=s->battlePersistent.members.at(s->scene.partyMembers->ids()[std::size_t(v.i32(0x38))]).view();
        std::array<int,5> parts{};for(int i=0;i<5;++i)parts[std::size_t(i)]=m.u16(0x4e +2*i);return parts;};
    const auto worn=equipped();
    press(left);press(ok);check(menu.commandFocus==1&&menu.notice=="Equipment removed."&&equipped()==std::array<int,5>{},"Remove all from the command row");
    press(left);press(ok);check(menu.commandFocus==0&&menu.notice=="Equipment optimized."&&equipped()==worn,"Optimize from the command row restores the best equipment");
    check(replays(),"Optimize and Remove all replay");
    press(up);check(menu.commandFocus==-1&&v.i32(0x2c)==4,"Up from the commands reaches the last slot");
    press(down);check(menu.commandFocus==0,"Down from the last slot reaches the commands");
    press(down);check(menu.commandFocus==-1&&v.i32(0x2c)==0,"Down from the commands reaches the first slot");
    press(ok);check(v.i32(0x40)==2,"The slot's list opens");
    check(view().commands.size()==1&&view().commands[0].key==0x200000U,"Only Sort is live over the list");
    for(int i=0;i<4&&menu.commandFocus<0;++i)press(up);
    check(menu.commandFocus==2,"Up from the list's first row reaches Sort");
    press(left);check(menu.commandFocus==2,"Optimize and Remove all are skipped over the list");
    press(back);check(menu.commandFocus==-1&&v.i32(0x40)==1,"Back leaves the list");
    press(back);for(int i=0;i<10&&v.i32(0x10)!=0;++i)tick(pad);check(v.i32(0x10)==0,"Back to the main page");

    // Ability: Sort above the list of abilities to set.
    page(1,2);
    press(up);check(menu.commandFocus==-1,"No command while choosing a cell");
    for(int i=0;i<8&&v.i32(0x40)!=1;++i){press(ok);if(v.i32(0x40)!=1)press(down);}
    check(v.i32(0x40)==1&&view().commands.size()==1,"An editable cell opens the list with its Sort entry");
    for(int i=0;i<4&&menu.commandFocus<0;++i)press(up);
    check(menu.commandFocus==0,"Up from the list's first row reaches Sort");
    const int abilityOrder=v.i32(0x2d0);
    press(ok);check(v.i32(0x2d0)==(abilityOrder+1)%3&&menu.commandFocus==0,"Sort changes the ability order");
    check(replays(),"Ability Sort replays");
    press(down);check(menu.commandFocus==-1&&v.i32(0x2c)==0,"Down returns to the list's first row");
    std::cout<<"menu commands OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
