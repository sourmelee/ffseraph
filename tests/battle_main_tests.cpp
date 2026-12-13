#include "battle_main.h"
#include "battle_message.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <limits>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit BattleMain implementation boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(72);for(auto& word:b.words) word=random();
    for(unsigned slot=0;slot<13;++slot) b.actor(slot).put8(0,0);
    b.view().put32(0x6de8,2);b.view().put32(0x6dec,2);b.view().put32(0x6dfc,0);
    return b;
}
BattleSceneWork controls(BattleState& b) {
    BattleSceneWork scene;scene.initialized=true;
    scene.widget=std::make_unique<BattleMenuWidget>();scene.widget->items={2,3};
    scene.list=std::make_unique<BattleMenuList>();scene.list->initialized=true;
    scene.list->id=100;scene.list->rect={586,275,160,109};
    scene.list->motion=true;scene.list->motionStep=24;scene.list->motionTarget=-100;
    for(unsigned button=0;button<4;++button) scene.list->buttons.push_back(std::make_unique<BattleMenuButton>());
    scene.autoMode=std::make_unique<BattleMenuButton>();scene.autoMode->active=scene.autoMode->visible=false;
    scene.autoMode->id=200;scene.autoMode->touch=true;
    auto v=b.view();v.put64(0x6e38,1);v.put64(0x6e40,2);v.put64(0x6e48,3);
    return scene;
}
BattleState afterControls(BattleState b,bool automatic=false) {
    auto v=b.view();v.put64(0xd4,0);v.put64(0xdc,0);v.put16(0x6e78,0);v.put8(0x6e7a,0);
    b.setAutoOn(automatic);return b;
}
void neutralControls() {
    auto b=image();auto scene=controls(b);FieldBattleGame game;
    game.current=4;game.requested=4;game.returnMode=3;game.returnMap=300;
    game.requestFlag=7;game.encounterBusy=1;game.softReservation=std::array<int,2>{7,8};
    scene.widget->active=true;scene.widget->visible=false;
    scene.widget->resultType=1;scene.widget->resultItem=100;scene.widget->resultParam=2;
    const auto expected=afterControls(b);std::vector<std::string> order;
    updateBattleMainNeutralControls(b,scene,game,{},[&](const char* phase) {order.push_back(phase);});
    require(b.words==expected.words,"Neutral controls changed bytes beyond overlay/touch/Auto stores");
    require(order==std::vector<std::string>{"BattleMain.overlayReset","BattleMain.touchReset","BattleMain.MenuWidget.Update","BattleMain.autoMode"},"Original neutral controls order differs");
    require(!scene.widget->active && !scene.widget->resultType && !scene.widget->resultItem && !scene.widget->resultParam,
        "MenuWidget.Update did not discard previous-frame results and consumed input");
    require(!scene.autoMode->active && !scene.autoMode->visible && scene.autoMode->touch &&
        scene.list->rect==std::array<int,4>{586,275,160,109} && scene.list->scroll==std::array<float,2>{0,0},
        "Neutral widget update moved the drag-configured list or revealed Auto");
    require(game.current==4 && game.requested==4 && game.returnMode==3 && game.returnMap==300 && game.requestFlag==7 &&
        game.encounterBusy==1 && game.softReservation==std::array<int,2>{7,8},"Controls changed caller soft reservation or field handover state");
    scene.list->buttons[1]->selected=true;unsigned writes=0;
    updateBattleMainNeutralControls(b,scene,game,{}, {},[&](std::uint32_t value) {
        require(value==2 && b.autoOn()==1 && !scene.autoMode->active,"Auto word1c must follow BC toggle and precede visibility");++writes;
    });
    require(writes==1 && scene.autoMode->active && scene.autoMode->visible && scene.list->buttons[1]->selected &&
        game.softReservation==std::array<int,2>{7,8},"Auto must copy selection, write word1c and preserve ReserveSoft");
    const auto retained=b.words;
    unsupported([&] {updateBattleMainNeutralControls(b,scene,game,{});});
    require(b.words==retained,"Unwired Auto store partly changed the controls image");
    for(unsigned flag=0;flag<4;++flag) {
        BattleMainInput input;
        if(flag==0) input.down=true;if(flag==1) input.move=true;if(flag==2) input.up=true;
        if(flag==3) input.tap=true;
        unsupported([&] {updateBattleMainNeutralControls(b,scene,game,input);});
        require(b.words==retained && scene.list->buttons[1]->selected,"Unsupported input acknowledged a click or changed the scene");
    }
    scene.list->buttons[1]->selected=false;BattleMainInput key;key.confirm=true;
    updateBattleMainNeutralControls(b,scene,game,key);
    require(!b.autoOn() && !scene.widget->resultType && !scene.widget->active,"Confirm key must not fabricate a touch on system controls");
}
void listClampDecay() {
    auto b=image();auto scene=controls(b);FieldBattleGame game;auto& list=*scene.list;
    list.visible=false;list.contentSize={500,200};list.scroll={-335,-90};list.velocity={-8.7f,-4.2f};
    updateBattleMainNeutralControls(b,scene,game,{});
    require(list.scroll==std::array<float,2>{-340,-91} && list.velocity==std::array<float,2>{-7,-3} &&
        list.rect==std::array<int,4>{586,275,160,109} && list.motionStep==24 && list.motionTarget==-100,
        "Negative list inertia must clamp then decay with original integer truncation; no automatic slide");
    list.scroll={-10,-20};list.velocity={8.7f,20.5f};
    updateBattleMainNeutralControls(b,scene,game,{});
    require(list.scroll==std::array<float,2>{-1,0} && list.velocity==std::array<float,2>{7,19},"Positive inertia rounding/clamp differs");
    for(bool hover:{false,true}) {
        list.dragging=!hover;list.hovered=hover;list.scroll={-15,-18};list.velocity={6,-9};
        updateBattleMainNeutralControls(b,scene,game,{});
        require(list.scroll==std::array<float,2>{-15,-18} && list.velocity==std::array<float,2>{6,-9},
            "Dragging or entered item must suspend inertial list Update");
    }
    list.focused=true;
    updateBattleMainNeutralControls(b,scene,game,{});
    require(!list.focused && !list.hovered && !list.dragging && list.velocity==std::array<float,2>{0,0} &&
        list.scroll==std::array<float,2>{-15,-18},"Neutral focused-list Leave must clear touch state/velocity before Update");
    list.enabled=false;list.scroll={-10,-20};list.velocity={3,4};
    updateBattleMainNeutralControls(b,scene,game,{});
    require(list.scroll==std::array<float,2>{-10,-20} && list.velocity==std::array<float,2>{3,4},"Inactive item must not receive Update");
    list.enabled=true;list.contentSize={0,0};list.scroll={-15,-18};list.velocity={0,0};
    updateBattleMainNeutralControls(b,scene,game,{});
    require(list.scroll==std::array<float,2>{0,0},"Original zero content-size initialization must clamp scroll to zero");
    list.velocity[0]=std::numeric_limits<float>::infinity();const auto retained=b.words;
    unsupported([&] {updateBattleMainNeutralControls(b,scene,game,{});});
    require(b.words==retained,"Invalid list conversion partially cleared BattleMain work");
}
void startupGate() {
    auto b=image();auto scene=controls(b);FieldBattleGame game;auto v=b.view();
    v.put32(0x7df4,6);v.put32(0x7df8,5);const auto original=b;
    unsigned movementQueries=0;std::vector<std::string> order;
    BattleMainGateServices services;services.record=[&](const char* phase) {order.push_back(phase);};
    services.objectsMoving=[&] {require(b.view().i32(0x7df8)==4 && b.view().u32(0x7df4)==6,
        "IsObjMoving must observe the decremented timer before its own bit clears");++movementQueries;return false;};
    for(unsigned frame=0;frame<6;++frame) {
        order.clear();const bool held=stepBattleMainGate(b,scene,game,{},services);
        auto expected=afterControls(original);expected.view().put32(0x7df8,frame<5?4-frame:0);
        expected.view().put32(0x7df4,frame<5?2:0);
        require(held==(frame<5) && b.words==expected.words,"Five startup waits must hold, and sixth must clear before scheduler dispatch");
        require(order==std::vector<std::string>{"BattleMain.overlayReset","BattleMain.touchReset","BattleMain.MenuWidget.Update",
            "BattleMain.autoMode","BattleMain.CheckEscape","BattleMain.IsBtlWait"},"Controls/escape/wait source order differs");
    }
    require(movementQueries==1 && b.view().i32(0x6dfc)==0 && scene.list->rect==std::array<int,4>{586,275,160,109},
        "Gate queried stationary objects repeatedly, advanced phase or chose a command");
    for(int phase:{-1,0,1,3,4,5,6,7}) {v.put32(0x6dfc,phase);require(!checkBattleMainEscape(b),"CheckEscape source phase gate differs");}
    v.put32(0x6dfc,2);const auto retained=b.words;
    unsupported([&] {checkBattleMainEscape(b);});require(b.words==retained,"Unimplemented escape phase changed gameplay");
}
void waitFlags() {
    BattleState b;auto v=b.view();BattleMainGateServices services;std::vector<int> queries;
    const unsigned unknown=0x80000000U,all=0x73fU;
    v.put32(0x7df4,unknown|all);
    services.objectsMoving=[&] {queries.push_back(1);require(!(v.u32(0x7df4)&2U),"Timer must clear before object query");return false;};
    services.effectsPlaying=[&] {queries.push_back(2);require(!(v.u32(0x7df4)&4U),"Object bit must clear before effect query");return false;};
    require(!pollBattleMainWait(b,{},services) && v.u32(0x7df4)==(unknown|1U) && queries==std::vector<int>{1,2},
        "Completed waits must clear their bits while absent result-window bit and unknown flags survive");
    v.put32(0x7df4,unknown|all);v.put8(0x38,1);v.put32(0x40,1);v.put32(0x7df8,1);
    v.put8(0x50,0x11);v.put8(0xa8,1);v.put8(0x7c6c,1);v.put32(0x7d70,0);
    v.put8(0x7d78,1);v.put8(0x7d79,0);v.put8(0x20,1);
    services.objectsMoving=[] {return true;};services.effectsPlaying=[] {return true;};
    BattleMainInput input;input.up=true;
    require(pollBattleMainWait(b,input,services) && v.u32(0x7df4)==(unknown|all) && v.i32(0x40)==0 && v.i32(0x7df8)==0,
        "Every active wait must hold independently; a newly zero timer/top message still holds this call");
    unsigned sounds=0;services.reserveSE=[&](int id) {require(id==1 && v.u8(0x38)==1,"Result sound must precede window clearing");++sounds;};
    services.objectsMoving=[] {return false;};services.effectsPlaying=[] {return false;};
    v.put8(0x50,0);v.put8(0xa8,0);v.put32(0x7d70,UINT32_MAX);v.put8(0x7d79,1);v.put8(0x20,0);
    require(!pollBattleMainWait(b,input,services) && sounds==1 && !v.u8(0x38) && v.u32(0x7df4)==unknown,
        "Result dismissal and raw screen/message/background completion branches differ");
    v.put32(0x7df4,1);v.put8(0x38,1);v.put8(0x3f,1);v.put32(0x40,0);
    input={};input.confirm=true;
    require(!pollBattleMainWait(b,input,services) && sounds==2 && !v.u32(0x7df4),"Result wait-mode confirm key must dismiss at counter0");
    v.put32(0x7df4,1);v.put8(0x38,1);v.put8(0x3f,0);v.put32(0x40,0x80000000U);
    require(pollBattleMainWait(b,{},services) && v.u32(0x40)==0x7fffffffU && (v.u32(0x7df4)&1U),"Result counter decrement must preserve original signed wrap");
    v.put32(0x7df4,4);const auto retained=b.words;
    unsupported([&] {pollBattleMainWait(b,{},{});});require(b.words==retained,"Missing manager query partly changed wait work");
}
void inactiveEscape() {
    auto b=image();auto scene=controls(b);auto v=b.view();v.put32(0x6dfc,2);
    for(bool selected:{false,true}) for(bool bottom:{false,true}) for(bool cancelling:{false,true}) {
        scene.list->buttons[3]->selected=selected;v.put8(0x7d78,bottom);
        v.put32(0x8130,UINT32_MAX);
        v.put32(0x7dec,0x80000000U|unsigned(cancelling));v.put32(0x6e18,99);
        const auto before=b.words;
        if((!selected||bottom)&&!cancelling){
            require(!checkBattleMainEscape(b,&scene)&&b.words==before,"Idle escape must preserve the image");
        }else if(!selected||bottom){
            require(checkBattleMainEscape(b,&scene)&&v.u32(0x7dec)==0x80000000U,
                "Release must clear the escape flag and skip the scheduler");
        }else{
            require(!checkBattleMainEscape(b,&scene)&&(v.u32(0x7dec)&1U),"First press must start holding Run");
        }
    }
    v.put32(0x6dfc,0);scene.list.reset();require(!checkBattleMainEscape(b,&scene),"Nonphase2 must return before owner access");
    v.put32(0x6dfc,2);unsupported([&] {checkBattleMainEscape(b,&scene);});
}
void runArm(const char* path) {
    std::ifstream file(path);require(bool(file),"Missing CheckEscape ARM vectors");
    unsigned frames=0;
    for(std::string line;std::getline(file,line);){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream row(line);std::string name;
        int flags,status,state,debt,monitor,menu,active,seq,bottom;
        require(bool(row>>name>>flags>>status>>state>>debt>>monitor>>menu>>active>>seq>>bottom),"Malformed CheckEscape case");
        BattleState b;auto scene=controls(b);auto v=b.view();auto a=b.actor(0);
        a.put8(0,1);a.put32(0xb4,status);a.put32(0xb8,state);
        v.put32(0x6dfc,2);v.put32(0x6e04,19);v.put32(0x6e08,20);
        v.put32(0x7e84,7);v.put32(0x7e88,2);v.put32(0x7de8,flags);
        v.put32(0x7e80,debt);v.put32(0x7df0,monitor);v.put8(0x6e0d,menu);
        v.put32(0x6e18,2);v.put32(0x8130,seq);
        for(unsigned i=0;i<13;++i)v.put32(0x8138+4*i,UINT32_MAX);
        BattleMainGateServices services;services.activePartyCount=1;services.configActive=active;
        services.waitAnimation=[](unsigned){};services.systemMessage=[](int id){require(id==0xff,"Run failure ID");return "Can't escape!";};
        for(int frame=0;frame<4;++frame){
            unsigned result,outFlags,count,phase,message;
            require(bool(row>>result>>outFlags>>count>>phase>>message),"Missing ARM frame");
            scene.list->buttons[3]->selected=frame!=3;v.put8(0x7d78,frame?bottom:0);
            const bool skip=checkBattleMainEscape(b,&scene,services);
            if(skip!=bool(result)||(v.u32(0x7dec)&3U)!=outFlags||v.u32(0x7e84)!=count||
                v.u32(0x6dfc)!=phase||v.u8(0x7c6c)!=message)
                throw std::runtime_error("CheckEscape ARM mismatch in "+name+" frame "+std::to_string(frame));
            if(message)require(v.i32(0x7d70)==-1&&v.i32(0x7d74)==-1,"Blocked Run message must be untimed");
            if(phase==5)require(!v.u64(0x6e04),"Run completion did not reset both phase timers");
            ++frames;
        }
    }
    require(frames==44,"Missing ARM CheckEscape inputs");
    BattleState roster;
    for(unsigned i=0;i<5;++i){roster.actor(i).put8(0,1);roster.actor(i).put32(0xb4,0x80);}
    roster.actor(5).put8(0,1);
    require(!battleEscapeAllowed(roster,5),"A living monster counted as a runnable party member");
    unsupported([&]{battleEscapeAllowed(roster,8);});
    roster.actor(4).put32(0xb4,0);
    require(battleEscapeAllowed(roster,5),"The fifth active slot was excluded from Run");
    std::cout<<frames<<" CheckEscape frames matched original ARM\n";
}
void emptyCommandQueue() {
    auto b=image();auto v=b.view();
    for(int phase:{0,1,2,3}) for(bool enabled:{false,true}) for(bool active:{false,true}) for(bool queued:{false,true}) {
        v.put32(0x6dfc,phase);v.put8(0x6e0c,enabled);v.put8(0x6e0d,active);
        v.put32(0x7fe8,7);v.put32(0x7fec,queued?8:7);const auto before=b.words;
        if(enabled && phase==2 && (active || queued)) unsupported([&] {checkBattleMainCommandMenuIdle(b);});
        else checkBattleMainCommandMenuIdle(b);
        require(b.words==before,"Inactive/empty original menu branch must preserve the entire image");
    }
}
void managerOwnerQueries() {
    FieldEffects effects({},{});BattleState b;std::array<BattlePlayerModel,13> models;
    BattleInitWork player;BattleEnemyWork enemies;
    effects.objectPool.used={31,30};
    auto a=b.actor(0);a.put8(0,1);a.put64(0x648,32);
    a=b.actor(5);a.put8(0,1);a.put64(0x648,31);
    player.playerBeforeModel.emplace();auto& p=*player.playerBeforeModel;
    p.index=31;p.actorSlot=0;p.present=p.active=p.complete=true;p.updateEnabled=false;
    enemies.objects[0].emplace();auto& e=*enemies.objects[0];
    e.index=30;e.actorSlot=5;e.present=e.active=e.complete=true;
    models[0].clock.phase=models[5].clock.phase=1;p.executions=e.executions=1;
    const auto words=b.words;const auto used=effects.objectPool.used;
    require(!battleMainObjectsMoving(b,effects,models,player,enemies),"Stationary real owner query must report idle");
    models[0].placement.moving=true;p.active=false;
    require(!battleMainObjectsMoving(b,effects,models,player,enemies),"Inactive byte19 must exclude moving object");
    p.active=true;p.autoRelease=true;
    require(battleMainObjectsMoving(b,effects,models,player,enemies),"Movement observes active19 even when updateEnabled1a is false or release18 is true");
    require(b.words==words && effects.objectPool.used==used && models[0].clock.phase==1 && models[5].clock.phase==1 &&
        p.executions==1 && e.executions==1,"IsObjMoving advanced managers or changed actor ownership");
    models[0].placement.moving=false;effects.objectPool.used.push_back(29);
    unsupported([&] {battleMainObjectsMoving(b,effects,models,player,enemies);});
    effects.objectPool.used={31,31};unsupported([&] {battleMainObjectsMoving(b,effects,models,player,enemies);});
    effects.objectPool.used.clear();require(!battleMainObjectsMoving(b,effects,models,player,enemies),"Empty used list must ignore uncollected models");
    require(!battleMainEffectsPlaying(effects),"Empty effect manager must report idle");
    effects.controllerPool.used.push_back(0);effects.active.push_back(0);require(battleMainEffectsPlaying(effects),"Active original effect must block without advancing its clock");
}
}
int main(int argc,char** argv) {
    try {
        require(argc==2,"Expected frozen Run vectors");runArm(argv[1]);
        neutralControls();listClampDecay();startupGate();waitFlags();managerOwnerQueries();inactiveEscape();emptyCommandQueue();
        std::cout<<"7 grouped neutral controls/list/wait/order/owner/escape/menu contracts, 0 failures; no new ARM vectors\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
