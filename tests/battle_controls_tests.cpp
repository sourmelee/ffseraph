#include "battle_controls.h"
#include "battle_command_commit.h"
#include "battle_menu.h"
#include <iostream>
using namespace seraph;
namespace {
void require(bool b,const char* s){if(!b) throw std::runtime_error(s);}
template<class F> void unsupported(F f){try{f();}catch(const Unsupported&){return;}throw std::runtime_error("Expected explicit unsupported path");}
BattleState state() {
    BattleState b;auto v=b.view();v.put32(0x6dfc,2);v.put8(0x6e0d,1);v.put64(0x6e20,battleActorHandle(0));
    v.put64(0x6e50,4);v.put64(0x6e70,5);v.put32(0x7de0,10);v.put32(0x7e8c,100);
    auto a=b.actor(0);a.put8(0,1);a.put64(8,1);a.put32(0x68,20);a.put32(0xbc,0x80000);a.put64(0x648,32);
    for(unsigned i=5;i<8;++i) {auto e=b.actor(i);e.put8(0,1);e.put32(4,i);e.put32(0x14,1);e.put64(0x648,i+1);e.put32(0x63c,100+i*10);e.put32(0x640,50);}
    return b;
}
BattlePersistentState game() {BattlePersistentState g;g.members.emplace(0,MemberStatusImage{});g.commands.emplace(1,BattleCommandImage{});auto c=g.commands.at(1).view();c.put8(0x12,1);c.put16(0x10,50);c.put16(0x14,120);return g;}
BattleSceneWork scene() {
    BattleSceneWork s;s.initialized=true;
    for(unsigned i=0;i<6;++i) {s.subLists[i]=std::make_unique<BattleMenuList>();s.subLists[i]->initialized=true;s.subWidgets[i]=std::make_unique<BattleMenuWidget>();}
    return s;
}
void controlsAndTargets(const Bytes& data) {
    auto b=state();auto s=scene();BattleControls c;loadBattleControlMessages(c,data,1);
    require(c.commands.size()==50 && c.commands[1][0]=="Attack" && c.commands[2][0]=="Item" && c.enemies.at(48)=="???","Retail localization owners");
    b.view().put32(0x6e80,2);b.view().put32(0x6e84,1);b.view().put32(0x6e88,3);b.view().put8(0x6f85,1);b.view().put8(0x6f87,0);
    prepareBattleCommandList(c,s,b,"Renamed Sol");
    require(s.subWidgets[0]->items==std::vector<std::uint64_t>{100,200,300,301} && s.subLists[0]->rect==std::array<int,4>{498,54,140,220} && c.rows[0].itemHeight==43 && c.rows[0].fontSize==14,"Original list geometry and attachment order");
    require(!s.subLists[0]->buttons[0]->active && c.headings[0]->text=="Renamed Sol" && !c.actorSwitch[0]->visible,"Create must not pre-enable rows or discard actual member name");
    updateBattleCommandRows(c,s,b);require(s.subLists[0]->buttons[0]->active && !s.subLists[0]->buttons[1]->active,"Enable flags not copied by row");
    b.view().put32(0x6e84,3);updateBattleCommandRows(c,s,b);
    require(!s.subLists[0]->buttons[0]->active,"Row enable refresh must use current BC command ids, not cached labels");
    b.view().put32(0x6e84,1);updateBattleCommandRows(c,s,b);
    BattleMenuInput key;key.down=true;selectBattleCommandRow(c,s,b,key);key={};key.confirm=true;
    require(selectBattleCommandRow(c,s,b,key)==1 && c.rows[0].cursor==1 && !s.subWidgets[0]->resultType,"Desktop row result/reset protocol");
    // Pointer rows: a hover highlights without a result, a pick on the same widget returns the row,
    // a pointer aimed at another widget or past the rows leaves the list alone.
    key={};key.list=0;key.row=0;require(!selectBattleCommandRow(c,s,b,key) && c.rows[0].cursor==0,"Pointer hover must highlight without picking");
    key.pick=true;require(selectBattleCommandRow(c,s,b,key)==0,"Pointer pick must pick its own row");
    key={};key.list=1;key.row=1;key.pick=true;require(!selectBattleCommandRow(c,s,b,key) && c.rows[0].cursor==0,"Pointer for another widget must not pick here");
    key={};key.list=0;key.row=9;key.pick=true;require(!selectBattleCommandRow(c,s,b,key) && c.rows[0].cursor==0,"Pointer past the rows must be ignored");
    key={};key.list=0;key.row=1;selectBattleCommandRow(c,s,b,key);key={};key.confirm=true;
    std::array<BattlePlayerModel,13> models;
    b.actor(6).put32(0xb4,0x80);models[7].box[0]=100;
    require(battleTargetIDs(b,5,4,12,models)==std::vector<int>{5,7,-4},"Cursor must sort descending left edges and exclude KO enemies");
    b.actor(0).put32(0xb8,0x400);require(battleTargetIDs(b,5,0,3,models)==std::vector<int>{-2},"Off-field party excluded before all entry");
    b.actor(0).put32(0xb8,0);const auto label=[](int id){return std::to_string(id);};
    startBattleTargetSelection(c,s,b,0x85,5,models,label,"Cancel");
    require(b.view().i32(0x7c54)==4 && c.rows[3].values==std::vector<int>{5,7},"Attack target flags prioritize enemy side");
    require(c.targetButtons[3].size()==1 && c.targetButtons[3][0]->id==-3 && c.targetButtons[3][0]->image==0xa3 && c.targetButtons[3][0]->rect==std::array<int,4>{4,233,64,40} && s.subWidgets[3]->items==std::vector<std::uint64_t>{103,448,203},"Target side button must be owned between list and cancel heading");
    key={};key.down=true;stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,{});
    key={};key.list=4;key.row=0;key.pick=true;require(!stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,{}) && c.rows[3].cursor==1,"Target pointer of another depth must not act");
    key={};key.list=3;key.row=0;require(!stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,{}) && c.rows[3].cursor==0,"Target pointer hover");
    key={};key.list=3;key.row=1;
    key.pick=true;require(stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,{}),"Selected target did not confirm");
    require(b.view().u64(0x7c60)==battleActorHandle(7) && b.view().i32(0x7c5c)==7 && b.view().i32(0x7c54)==4,"SetSelectTarget stores");
    key={};key.cancel=true;int sounds=0;require(!stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,[&](int n){require(n==1,"Cancel sound");++sounds;}) && sounds==1 && !b.view().u8(0x7c4c),"Target cancel must not submit");
    {   // Left and Right move across the battlefield (desktop adapter): past the far opponent
        // selects all opponents, the opposite direction returns, and past the near one crosses
        // to the allies, whose far side selects all allies. A back attack mirrors the directions.
        const auto press=[&](bool right){key={};(right?key.right:key.left)=true;
            require(!stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,[](int){}),"A direction must not confirm");};
        const auto at=[&]{const auto& r=c.rows[3];return r.values.at(std::size_t(r.cursor));};
        const auto hover=[&](int id){const auto& v=c.rows[3].values;key={};key.list=3;key.row=int(std::find(v.begin(),v.end(),id)-v.begin());
            stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,[](int){});};
        const int x5=b.actor(5).i32(0x63c),x7=b.actor(7).i32(0x63c),y5=b.actor(5).i32(0x640),y7=b.actor(7).i32(0x640);
        b.actor(5).put32(0x63c,100);b.actor(7).put32(0x63c,220);b.actor(5).put32(0x640,90);b.actor(7).put32(0x640,90);
        startBattleTargetSelection(c,s,b,0x8f,5,models,label,"Cancel");
        require(b.view().i32(0x7c54)==4&&c.rows[3].values.size()==3&&c.rows[3].values.back()==-4,"Group command lists the opponents and All");
        hover(7);press(false);require(at()==5,"Left moves to the next opponent on the left");
        press(false);require(at()==-4,"Left past the far-left opponent selects all opponents");
        press(false);require(at()==-4,"Left on all opponents stays");
        press(true);require(at()==5,"Right returns from all opponents to the one left");
        press(true);require(at()==7,"Right moves to the next opponent on the right");
        press(true);require(b.view().i32(0x7c54)==0&&at()==0,"Right past the near opponent crosses to the allies");
        press(true);require(at()==-2,"Right past the far-right ally selects all allies");
        press(true);require(at()==-2,"Right on all allies stays");
        press(false);require(at()==0,"Left returns from all allies to the one left");
        press(false);require(b.view().i32(0x7c54)==4&&at()==7,"Left past the near ally crosses to the nearest opponent");
        // Back attack: allies on the left, opponents on the right.
        const auto mirror=b.view().u32(0x7de8);b.view().put32(0x7de8,mirror|4U);
        startBattleTargetSelection(c,s,b,0x8f,5,models,label,"Cancel");
        hover(5);press(true);require(at()==7,"Mirrored: Right moves to the opponent on the right");
        press(true);require(at()==-4,"Mirrored: Right past the far-right opponent selects all opponents");
        press(false);require(at()==7,"Mirrored: Left returns to the one opponent");
        press(false);press(false);require(b.view().i32(0x7c54)==0&&at()==0,"Mirrored: Left past the near opponent crosses to the allies");
        press(false);require(at()==-2,"Mirrored: Left past the far-left ally selects all allies");
        press(true);press(true);require(b.view().i32(0x7c54)==4&&at()==5,"Mirrored: Right crosses back to the nearest opponent");
        b.view().put32(0x7de8,mirror);b.view().put8(0x7c4c,0);
        b.actor(5).put32(0x63c,x5);b.actor(7).put32(0x63c,x7);b.actor(5).put32(0x640,y5);b.actor(7).put32(0x640,y7);
        // Up and Down wrap through the list.
        startBattleTargetSelection(c,s,b,0x85,5,models,label,"Cancel");
        key={};key.up=true;stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,[](int){});
        require(c.rows[3].cursor==int(c.rows[3].values.size())-1,"Up on the first target wraps to the last");
        key={};key.down=true;stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,[](int){});
        require(c.rows[3].cursor==0,"Down on the last target wraps to the first");
        b.view().put8(0x7c4c,0);
    }
    {   // Sprites and target buttons (battle_menu.md §3.3/§3.5).
        const auto run=[&](int list,int row,bool pick){key={};key.list=list;key.row=row;key.pick=pick;return stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,[](int){});};
        startBattleTargetSelection(c,s,b,0x85,5,models,label,"Cancel");
        require(!run(7,7,false) && c.rows[3].cursor==1 && b.view().u8(0x7c4c),"Sprite hover highlights its row");
        require(run(7,5,true) && b.view().i32(0x7c5c)==5 && b.view().u64(0x7c60)==battleActorHandle(5),"Sprite click confirms its row");
        startBattleTargetSelection(c,s,b,0x85,5,models,label,"Cancel");
        require(!run(7,0,false) && b.view().i32(0x7c54)==4,"Hovering the other side does not switch it");
        require(run(7,0,true) && b.view().i32(0x7c54)==0 && b.view().i32(0x7c5c)==0,"Clicking a party sprite switches to the allies and confirms");
        startBattleTargetSelection(c,s,b,0x84,5,models,label,"Cancel");
        require(!run(7,0,true) && b.view().i32(0x7c54)==4,"No single ally target: a party sprite is ignored");
        startBattleTargetSelection(c,s,b,0x0c,5,models,label,"Cancel");
        require(c.rows[3].values==std::vector<int>{5,7,-4} && c.targetButtons[3].size()==1 && c.targetButtons[3][0]->id==-4,"One-or-all button");
        run(7,7,false);require(!run(8,-4+8,true) && c.rows[3].cursor==2,"One-or-all moves to All");
        require(!run(8,-4+8,true) && c.rows[3].cursor==1,"One-or-all returns to the remembered single row");
        require(!run(8,-3+8,true) && b.view().i32(0x7c54)==4,"A button this cursor did not build does nothing");
        run(8,-4+8,true);require(run(7,7,true) && b.view().i32(0x7c5c)==-4 && b.view().i32(0x7c54)==5 && b.view().u64(0x7c60)==battleActorHandle(7),"A sprite under All confirms All");
        startBattleTargetSelection(c,s,b,0x0c,5,models,label,"Cancel");
        require(!run(8,10,true) && !b.view().u8(0x7c4c),"The Back button closes the cursor");
    }
    startBattleTargetSelection(c,s,b,0x85,5,models,label,"Cancel");b.actor(5).put8(0,0);key={};key.confirm=true;
    require(!stepBattleTargetSelection(c,s,b,5,models,label,"Cancel",key,{}) && c.rows[3].values==std::vector<int>{7} && b.view().i32(0x7c68)==1,"Changed target count must rebuild and defer confirmation");
    const auto* list=s.subLists[0].get();const auto* widget=s.subWidgets[0].get();releaseBattleControlList(c,s,0);
    require(s.subLists[0].get()==list && s.subWidgets[0].get()==widget && s.subLists[0]->buttons.empty() && s.subLists[0]->id==3 && c.headings[0],"List release must preserve widget-owned buttons and scene objects");
}
void chargeAndStances() {
    auto b=state();auto g=game();auto a=b.actor(0);auto c=g.commands.at(1).view();int clears=0,poses=0;
    BattleCommandCommitServices s;s.clearWaitEffect=[&](unsigned n){require(n==0,"Wait-effect owner");++clears;};s.waitAnimation=[&](unsigned){++poses;};
    setBattleCommand(b,g,0,1,s);
    require(a.i32(0x414)==400 && !a.i32(0x410) && a.i32(0x13c)==120 && a.i32(0x474)==1 && a.u32(0xbc)==0x100000 && clears==1,"Native turn-based command charge");
    c.put8(0x12,2);setBattleCommand(b,g,0,1,s);require(a.i32(0x414)==80,"Fixed time uses time_unit16");
    c.put8(0x12,4);a.put32(0x478,2);a.put32(0x47c,1);a.put32(0x480,2);
    g.magic.emplace(1,BattleMagicImage{});g.magic.emplace(2,BattleMagicImage{});g.magic.at(1).view().put16(0x1c,100);g.magic.at(2).view().put16(0x1c,100);
    setBattleCommand(b,g,0,1,s);require(a.i32(0x414)==500,"Multiple spell charge uses at least125 percent mean");
    c.put8(0x12,1);c.put16(0x10,0);a.put32(0xb4,0x200);g.members.at(0).view().put32(0x14c,50);
    setBattleCommand(b,g,0,1,s);require(a.i32(0x414)==100,"Berserk minimum precedes persistent Fast Cast scaling");
    a.put32(0xb4,0);a.put32(0xb8,0x13b00000);a.put32(0xc0,0x100100);c.put8(0x16,2);
    setBattleCommand(b,g,0,1,s);require(!a.u32(0xb8) && !a.u32(0xc0) && a.i32(0x638)==1 && poses==1 && a.u32(0xbc)==0x200000 && b.view().i32(0x805c)==1 && b.view().u64(0x8060)==battleActorHandle(0),"Zero charge queues actor after original stance cleanup");
    const auto count=b.view().i32(0x805c);setBattleCommand(b,g,0,1,s);require(b.view().i32(0x805c)==count,"Already queued actor must not enqueue twice");
    a.put32(0xbc,0x80000);a.put32(0xb4,0x80);a.put32(0x474,9);const int before=clears;setBattleCommand(b,g,0,1,s);
    require(a.i32(0x474)==9 && !a.u32(0xbc) && clears==before,"KO exits after ready-bit clear");
}
void menuCommitOwnership() {
    auto b=state();auto g=game();auto a=b.actor(0);auto v=b.view();g.configCommandMemory=1;
    v.put32(0x6e28,1);v.put32(0x7dec,0xabcfffff);v.put8(0x7c4c,1);
    a.put32(0x478,1);a.put32(0x490,4);a.put64(0x4a0,battleActorHandle(5));a.put32(0x4c0,5);a.put32(0x47c,7);a.put8(0x48c,1);a.put32(0x4d0,2);
    BattleCommandCommitServices s;std::vector<unsigned> order;s.clearWaitEffect=[](unsigned){};
    s.releaseMenuList=[&](unsigned i){require(!v.u8(0x6e0d) && !v.u64(0x6e20) && v.i32(0x6e28)==-1,"Menu owner must clear before list release");order.push_back(i);};
    endBattleMenu(b,g,true,s);const auto m=g.members.at(0).view();
    require(order==std::vector<unsigned>{0,1,2,3,4,5} && !v.u8(0x7c4c) && v.u32(0x7dec)==0xabc0ffff,"Original EndBattleMenu release order/mask");
    require(m.i16(0x494)==1 && m.i32(0x49c)==1 && m.i32(0x498)==2 && m.i16(0x4a0)==7 && m.u8(0x4a8)==1 && m.i16(0x4ac)==4 && m.i16(0x4b4)==5 && m.i16(0x4bc)==5,"Remembered command/pass/target state");
    b=state();b.actor(0).put32(0xc0,0x40000000);const auto words=b.words;
    s.retainMemorandomBoundary=true;
    unsupported([&]{endBattleMenu(b,g,true,s);});require(b.words==words,"Historical Memorandom stop must retain before mutation");
    s.retainMemorandomBoundary=false;
    b=state();b.view().put64(0x6e20,0);const auto command=b.actor(0).u32(0x474);order.clear();
    endBattleMenu(b,g,false,s);require(!b.view().u8(0x6e0d) && order.size()==6 && b.actor(0).u32(0x474)==command,"Null-owner cancellation must release menu without a command");
}
void targetByteWidth() {
    auto b=state();auto g=game();auto v=b.view();auto a=b.actor(0);
    v.put8(0x6e0c,1);v.put32(0x6e18,1);a.put32(0x2b4,1);a.put32(0x2b8,UINT32_MAX);a.put8(0x3b5,1);
    auto c=g.commands.at(1).view();c.put16(0x1c,0xab85);
    unsigned flags=0;int commits=0;BattleMenuServices s;
    s.reserveSoft=[](int,int){};s.commandSelection=[](){return std::optional<int>(0);};
    s.startTarget=[&](unsigned f){flags=f;};s.endMenu=[&](bool ok){require(ok,"Command confirmation");++commits;};
    stepBattleCommandMenu(b,g,{},s);
    require(flags==0x85 && commits==0,"StartSelectCommand must forward only byte1c, not padding1d");
    c.put8(0x1c,0);v.put32(0x6e30,0);flags=0;
    stepBattleCommandMenu(b,g,{},s);
    require(!flags && commits==1,"Padding1d must not create a target-selection request");
}
}
int main(int argc,char** argv){try{if(argc!=2) throw std::runtime_error("Expected retail assets");controlsAndTargets(Bytes::load(std::filesystem::path(argv[1])/"system_message.msd"));chargeAndStances();menuCommitOwnership();targetByteWidth();std::cout<<"4 grouped command-widget/target/charge contracts, 0 failures\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
