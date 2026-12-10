#include "field_story.h"
#include "story_save.h"
#include "native_save.h"
#include "field_magic.h"
#include "field_collision.h"
#include "battle_spells.h"
#include "battle_equipment.h"
#include "battle_menu.h"
#include "battle_message.h"
#include "field_ability.h"
#include "field_job.h"
#include "field_menu.h"
#include "debug_profile.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <tuple>

// The historical survey follows six live routes. The Debug-slot audit reuses
// the same replay path and keeps copied leaf probes separate from live trials.
using namespace seraph;
namespace {
using Clock=std::chrono::steady_clock;
constexpr unsigned confirmKey=0x100000,upKey=0x20000,downKey=0x80000;
constexpr unsigned leftKey=0x10000,rightKey=0x40000,cancelKey=0x400000;
std::optional<std::array<int,256>> desktopWidths;
void require(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::string quote(const std::string& value){
    std::ostringstream out;out<<'"';
    for(unsigned char ch:value){switch(ch){case '"':out<<"\\\"";break;case '\\':out<<"\\\\";break;
        case '\n':out<<"\\n";break;case '\r':out<<"\\r";break;case '\t':out<<"\\t";break;
        default:if(ch<32)out<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<unsigned(ch)<<std::dec;else out<<char(ch);}}
    return out.str()+'"';
}
long long milliseconds(Clock::time_point start){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count();}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    if(desktopWidths){
        s.setFieldTextLayout([](const std::string& text){
            int width=0;for(unsigned char c:text)if(c!='\n')width+=desktopWidths->at(c);return width;
        });return;
    }
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& text){return int(text.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){require(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
struct Stop : std::exception {
    std::string reason;
    StoryCheckpoint before,after;
    const char* what()const noexcept override{return reason.c_str();}
};
struct Session {
    std::unique_ptr<FieldStoryRuntime> state;
    StoryJournal journal;
    StoryCheckpoint source;
    std::filesystem::path root,out;
    long long replayMs=0;
    Session(const StoryCheckpoint& checkpoint,const std::filesystem::path& assets,const std::filesystem::path& output):source(checkpoint),root(assets),out(output){
        const auto start=Clock::now();StoryReplay replay(checkpoint,checkpoint.assets,checkpoint.layout,root,[&](auto& s){configure(s,root);});
        while(!replay.step()){}state=replay.take();journal=replay.checkpoint().journal;replayMs=milliseconds(start);
    }
    StoryCheckpoint checkpoint(const std::string& boundary={})const{
        StoryCheckpoint c;c.assets=source.assets;c.layout=source.layout;c.seed=source.seed;
        c.frame=state->frame;c.map=state->mapId;c.generation=state->mapGeneration;
        c.state=storyStateFingerprint(*state);c.journal=journal;c.boundary=boundary;return c;
    }
    void tick(unsigned key=0){
        const auto before=checkpoint();StoryInput input;input.keys=key;input.confirm=key==confirmKey;journal.append(input);
        try{require(!applyStoryInput(*state,input).service,"Unhandled field service");}
        catch(const Unsupported& e){Stop stop;stop.reason=e.what();stop.before=before;stop.after=checkpoint(stop.reason);throw stop;}
    }
    void save(const std::string& name)const{writeStoryCheckpoint(out/(name+".ffs"),checkpoint());}
    void saveStop(const std::string& name,const Stop& stop)const{
        writeStoryCheckpoint(out/(name+"-before.ffs"),stop.before);writeStoryCheckpoint(out/(name+"-stop.ffs"),stop.after);
        std::ofstream report(out/(name+"-stop.json"));require(bool(report),"Open stop report");
        const auto& s=*state;const auto v=s.battle.view();
        report<<"{\"reason\":"<<quote(stop.reason)<<",\"before_frame\":"<<stop.before.frame<<",\"frame\":"<<s.frame
            <<",\"before_state\":"<<stop.before.state<<",\"state\":"<<stop.after.state<<",\"map\":"<<s.mapId
            <<",\"generation\":"<<s.mapGeneration<<",\"formation\":"<<v.i32(0x7dc4)<<",\"rng\":"<<s.battlePersistent.random.used()
            <<",\"script_pc\":"<<s.battleScriptRuntime.cursor<<",\"pending_actions\":"<<v.i32(0x8134)<<",\"actors\":[";
        bool comma=false;for(unsigned slot=0;slot<13;++slot){const auto a=s.battle.actor(slot);if(!a.u8(0))continue;if(comma)report<<',';comma=true;
            report<<"{\"slot\":"<<slot<<",\"member\":"<<a.i32(0x10)<<",\"side\":"<<a.i32(0x14)<<",\"hp\":"<<a.i32(0x30)
                <<",\"mp\":"<<a.i32(0x38)<<",\"spell\":"<<a.i32(0x46c)<<",\"command\":"<<a.i32(0x474)
                <<",\"acting\":"<<unsigned(a.u8(0x504))<<",\"action\":"<<a.i32(0x508)<<",\"step\":"<<a.i32(0x510)<<",\"depth\":"<<a.i32(0x608)<<'}';}
        report<<"]}\n";
    }
};
std::optional<unsigned> menuActor(const FieldStoryRuntime& s){const auto slot=battleActorSlot(s.battle.view().u64(0x6e20));if(slot&&*slot>=0&&*slot<13)return unsigned(*slot);return {};}
bool commandReady(const FieldStoryRuntime& s,unsigned slot){const auto v=s.battle.view();return v.u8(0x6e0d)&&v.i32(0x6e18)==1&&menuActor(s)==std::optional<unsigned>(slot)&&v.i32(0x6e30)<=0&&!s.battleControls.rows[0].values.empty();}
unsigned toward(const BattleMenuRows& rows,int wanted){
    const auto at=std::find(rows.values.begin(),rows.values.end(),wanted);if(at==rows.values.end())return 0;
    const int target=int(at-rows.values.begin()),columns=std::max(1,rows.columns);
    if(rows.cursor/columns!=target/columns)return rows.cursor/columns<target/columns?downKey:upKey;
    if(rows.cursor%columns!=target%columns)return rows.cursor%columns<target%columns?rightKey:leftKey;
    return confirmKey;
}
unsigned commandKey(const FieldStoryRuntime& s,int command){
    const auto v=s.battle.view();if(!v.u8(0x6e0d)||v.i32(0x6e18)!=1||v.i32(0x6e30)>0)return 0;
    if(!v.u8(0x6f84+unsigned(command)))return 0;return toward(s.battleControls.rows[0],command);
}
bool moving(const FieldActor& a){return a[FieldActor::action]>=0&&a[FieldActor::action]<9&&((1U<<a[FieldActor::action])&0x196U)&&a[FieldActor::elapsed]<a[FieldActor::duration];}
bool safeDirection(const FieldStoryRuntime& s,unsigned direction){
    const auto collision=s.actors->collision(s.map,s.chipAttributes);const auto events=[&](FieldCell cell){return fieldAppearingEventAt(s.local,collision,cell,[&](const auto& e){return fieldEventAppears(e,s.banks);});};
    if(fieldMovePass(s.map,s.chipAttributes,collision,0,0,direction,events)!=FieldPass::open)return false;
    constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};const auto& a=s.actors->at(0);const int x=a[FieldActor::x]+dx[direction],y=a[FieldActor::y]+dy[direction];
    if(!fieldRangeTriggers(s.local,s.banks,a[FieldActor::layer],x,y,true,false).empty())return false;
    return !(fieldCellCollision(s.map,s.chipAttributes,unsigned(a[FieldActor::layer]),x,y).effects&0x10U);
}
struct Entry {bool ready=false;std::string status,reason;unsigned walkingFrames=0,battleFrames=0,steps=0;int formation=-1;};
Entry enter(Session& session,unsigned actor=0){
    Entry result;auto& s=*session.state;std::optional<unsigned> pending,last;
    const auto generation=s.mapGeneration;const auto map=s.mapId;
    for(unsigned i=0;i<3000&&s.battleGame.current!=4;++i){unsigned key=0;
        if(s.canOpenFieldMenu()&&!moving(s.actors->at(0))){
            if(!pending){const std::array<unsigned,4> preference=last?std::array<unsigned,4>{*last^1U,3,1,0}:std::array<unsigned,4>{3,1,2,0};
                for(unsigned direction:preference)if(safeDirection(s,direction)){pending=direction;break;}
                if(!pending){result.status="walking-blocker";result.reason="No collision-safe adjacent tile without a local range trigger";return result;}}
            constexpr unsigned keys[]{upKey,downKey,leftKey,rightKey};key=keys[*pending];
        }
        session.tick(key);++result.walkingFrames;result.steps+=s.playerControl.moveEnded;
        if(pending&&moving(s.actors->at(0))){last=pending;pending.reset();}
        if(s.mapId!=map||s.mapGeneration!=generation){result.status="walking-blocker";result.reason="Ordinary route changed map before an encounter";return result;}
    }
    if(s.battleGame.current!=4){result.status="encounter-frame-cap";result.reason="No original encounter within 3000 walking frames";return result;}
    result.formation=s.battle.view().i32(0x7dc4);if(!desktopWidths)session.save("encounter-entry");
    for(unsigned i=0;i<3000;++i){if(commandReady(s,actor)){result.ready=true;result.status=actor==0?"actual-sol-command-menu":"actual-nacht-command-menu";return result;}
        unsigned key=0;if(i%2==0&&menuActor(s)&&*menuActor(s)!=actor)key=commandKey(s,3);
        session.tick(key);++result.battleFrames;
        if(s.battleGame.current!=4){result.status="encounter-ended-before-menu";result.reason="Actual battle ended before Sol's first command menu";return result;}}
    result.status="menu-frame-cap";result.reason="No actual Sol command menu within 3000 battle frames";return result;
}
struct Presence {std::set<int> commands;std::map<int,std::map<int,bool>> lists;};
Presence enumerateMenus(Session& session,unsigned actor=0){
    Presence result;auto& s=*session.state;for(int command:s.battleControls.rows[0].values)result.commands.insert(command);
    for(int command:result.commands){const auto categories=s.battlePersistent.commands.at(command).view().u32(0x20);
        if(!categories||command==2||(desktopWidths&&(categories==1||!s.battle.view().u8(0x6f84+unsigned(command)))))continue;
        bool opened=false;for(unsigned i=0;i<200;++i){const auto v=s.battle.view();
            if(v.u8(0x6e0d)&&v.i32(0x6e18)==2&&v.i32(0x6e28)==command){opened=true;const int depth=s.battle.actor(*menuActor(s)).i32(0x478);const auto& rows=s.battleControls.rows.at(unsigned(depth+1));
                for(unsigned n=0;n<rows.values.size();++n)if(rows.values[n]>0)result.lists[command][rows.values[n]]=v.u8(0x79cc+n)!=0;break;}
            session.tick(i%2==0?commandKey(s,command):0);}
        require(opened,"Actual spell command did not open: "+std::to_string(command));
        // Opening a list installs the original two-call menu delay. A cancel
        // edge during that delay is consumed by the platform input owner.
        for(unsigned i=0;i<8&&s.battle.view().i32(0x6e30)>0;++i)session.tick();
        session.tick(cancelKey);session.tick();for(unsigned i=0;i<20&&!commandReady(s,actor);++i)session.tick();require(commandReady(s,actor),"Spell cancellation did not return to the selected actor's commands");
    }
    return result;
}
struct ProbeEntry : std::exception {std::string service;explicit ProbeEntry(std::string text):service(std::move(text)){}const char* what()const noexcept override{return service.c_str();}};
struct Probe {std::string classification,reason;bool unchanged=false;int mpBefore=0,mpAfter=0;unsigned attemptedDraws=0;};
Probe probe(const FieldStoryRuntime& source,int spell){
    // These value copies deliberately have no scene/model/effect callbacks. The
    // work record below is a leaf-call argument, not an emulated live command.
    BattleState b=static_cast<const BattleState&>(source.battle);auto game=source.battlePersistent;Probe result;
    game.random.source([&]()->std::uint32_t{++result.attemptedDraws;throw ProbeEntry("RNG boundary");});
    auto actor=b.actor(0);actor.put32(0x608,0);actor.put32(0x508,2);actor.put32(0x510,0);actor.put32(0x46c,spell);actor.put32(0x468,1);
    const auto before=b.words;const auto members=game.members;result.mpBefore=actor.i32(0x38);
    BattleActionServices action;action.flashPalette=[](unsigned){throw ProbeEntry("StartFlushPalette");};action.restoreStatusPalette=[](unsigned){throw ProbeEntry("SetStatusPal");};action.setAnimation=[](unsigned,int){throw ProbeEntry("SetAnimeID");};
    BattleSpellServices effects;effects.message=[](const std::string&,int,int){throw ProbeEntry("spell message");};
    try{execBattleSpellAction(b,game,5,0,action,effects);result.classification="leaf-returned";}
    catch(const ProbeEntry& e){result.classification="entered-native-family-service";result.reason=e.what();}
    catch(const Unsupported& e){result.classification="explicit-native-boundary";result.reason=e.what();}
    result.mpAfter=actor.i32(0x38);result.unchanged=before==b.words&&result.mpBefore==result.mpAfter&&result.attemptedDraws==0;
    for(const auto& [id,m]:members)result.unchanged&=m.words==game.members.at(id).words;
    if(result.reason.find("execution requires its native family owner")!=std::string::npos)require(result.unchanged,"Unknown spell guard mutated isolated inputs");
    return result;
}
struct Live {
    std::set<int> itemActionPasses;
    bool itemStockExhausted=false;
    int spell=0,command=0,target=-1,boundaryActor=-1;
    std::string name,status,reason;unsigned frame=0,frames=0;long long replayMs=0;
    bool submitted=false,parent=false,child=false,effect=false,returned=false,poisonContext=false;
    bool healingQueued=false,libraHP=false,libraWeakness=false,poisonCleared=false;
    int mpBefore=0,mpAfter=0,cost=0,charges=0;std::set<int> actions;
    std::array<int,13> hpBefore{},hpAfter{},rowBefore{},rowAfter{},baseBefore{},baseAfter{};std::array<std::uint32_t,13> statusBefore{},statusAfter{};
};
unsigned targetKey(const FieldStoryRuntime& s,unsigned actorSlot,int spell){
    const auto v=s.battle.view();const int pass=s.battle.actor(actorSlot).i32(0x478);const auto& rows=s.battleControls.rows.at(unsigned(pass+3));
    if(rows.values.empty())return 0;int target=rows.values.front();const bool friendSpell=spell==1||spell==3;
    if(friendSpell){target=int(actorSlot);if(spell==3)for(unsigned slot=0;slot<5;++slot)if(s.battle.actor(slot).u8(0)&&(s.battle.actor(slot).u32(0xb4)&3U)){target=int(slot);break;}
        if(std::find(rows.values.begin(),rows.values.end(),target)==rows.values.end()){if((v.u32(0x7c50)&3U)&&(v.i32(0x7c54)==4||v.i32(0x7c54)==5))return leftKey;target=rows.values.front();}}
    else{const auto enemy=std::find_if(rows.values.begin(),rows.values.end(),[](int id){return id>=5||id==-4;});
        if(enemy!=rows.values.end())target=*enemy;else if((v.u32(0x7c50)&12U)&&v.i32(0x7c54)<2)return rightKey;}
    return toward(rows,target);
}
Live live(const StoryCheckpoint& prefix,const std::filesystem::path& root,const std::filesystem::path& out,int spell,int command,const std::string& name){
    Session session(prefix,root,out);auto& s=*session.state;Live result;result.spell=spell;result.command=command;result.name=name;result.replayMs=session.replayMs;
    auto a=s.battle.actor(0);result.mpBefore=a.i32(0x38);result.cost=battleMagicCost(s.battlePersistent,a,s.battlePersistent.magic.at(spell).view());int previousMP=result.mpBefore;
    for(unsigned slot=0;slot<13;++slot){result.hpBefore[slot]=s.battle.actor(slot).i32(0x30);result.statusBefore[slot]=s.battle.actor(slot).u32(0xb4);result.rowBefore[slot]=s.battle.actor(slot).i32(0xa0);result.baseBefore[slot]=s.battle.actor(slot).i32(0x63c);}
    std::size_t history=s.battleEffects.history.size();const int expectedEffect=s.battlePersistent.magic.at(spell).view().i16(0x46)-1;
    // Summons (Sylph 49) have no record effect (+0x46 == 0); their summon script plays one (0.1.212).
    const auto stem="live-spell-"+std::to_string(spell);session.save(stem+"-source");
    try{for(unsigned i=0;i<3000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
        if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){
            if(owner==std::optional<unsigned>(0)&&!result.submitted){
                if(v.u8(0x7c4c))key=targetKey(s,0,spell);
                else if(v.i32(0x6e18)==1)key=commandKey(s,command);
                else if(v.i32(0x6e18)==2){const auto& rows=s.battleControls.rows.at(unsigned(a.i32(0x478)+1));const auto it=std::find(rows.values.begin(),rows.values.end(),spell);
                    if(it==rows.values.end()){result.status="spell-not-present";break;}const auto n=unsigned(it-rows.values.begin());
                    if(!v.u8(0x79cc+n)){result.status="spell-disabled";break;}key=toward(rows,spell);}
            }else if(owner&&*owner!=0)key=commandKey(s,3);
        }
        session.tick(key);++result.frames;
        result.submitted|=a.i32(0x474)==command&&a.i32(0x4d0)==1&&a.i32(0x47c)==spell&&!s.battle.view().u8(0x6e0d);
        if(result.submitted&&result.target<0)if(const auto target=battleActorSlot(a.u64(0x4a0));target&&*target>=0&&*target<13){result.target=*target;result.poisonContext=(s.battle.actor(unsigned(*target)).u32(0xb4)&3U)!=0;}
        result.parent|=result.submitted&&a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==spell;
        if(result.parent){const int depth=a.i32(0x608);if(depth>=0&&depth<25){const int action=a.i32(0x508+32*unsigned(depth));result.actions.insert(action);result.child|=action==2||action==11||action==12||action==14;
                if(action==14)if(const auto text=battleTopMessageText(s.battle)){result.libraHP|=text->find('/')!=std::string::npos;result.libraWeakness|=a.i32(0x510+32*unsigned(depth))==1&&text->find('/')==std::string::npos;}}
            for(unsigned slot=0;slot<5;++slot)result.healingQueued|=s.battle.actor(slot).i32(0xc8)>0;}
        while(history<s.battleEffects.history.size()){const auto effect=s.battleEffects.history[history++];if(result.parent&&effect[0]==4&&(effect[1]==expectedEffect||expectedEffect<0)&&!result.effect){result.effect=true;session.save(stem+"-effect");}}
        const int mp=a.i32(0x38);if(mp<previousMP)++result.charges;previousMP=mp;
        result.returned=result.parent&&!a.u8(0x504)&&a.i32(0x608)==-1;
        if(result.returned){result.status=result.child&&result.effect&&result.mpBefore-mp==result.cost&&result.charges==(result.cost>0?1:0)?"live-completed":"live-return-evidence-incomplete";session.save(stem+"-return");break;}
        if(s.battleGame.current!=4){result.status="encounter-ended-before-action-return";break;}
    }}catch(const Stop& stop){session.saveStop(stem,stop);result.reason=stop.reason;
        if(const auto owner=battleActorSlot(s.battle.view().u64(0x6d70));owner&&*owner>=0&&*owner<13)result.boundaryActor=*owner;
        result.status=result.parent&&a.i32(0x46c)==spell&&result.boundaryActor==0?"live-action-boundary":"live-encounter-blocker";}
    if(result.status.empty()){result.status="live-frame-cap";session.save(stem+"-last");}
    result.frame=s.frame;result.mpAfter=a.i32(0x38);for(unsigned slot=0;slot<13;++slot){result.hpAfter[slot]=s.battle.actor(slot).i32(0x30);result.statusAfter[slot]=s.battle.actor(slot).u32(0xb4);result.rowAfter[slot]=s.battle.actor(slot).i32(0xa0);result.baseAfter[slot]=s.battle.actor(slot).i32(0x63c);}
    result.poisonCleared=result.poisonContext&&result.target>=0&&!(result.statusAfter[unsigned(result.target)]&3U);return result;
}
void writeLive(std::ostream& out,const Live& r){
    out<<"{\"spell\":"<<r.spell<<",\"command\":"<<r.command<<",\"name\":"<<quote(r.name)<<",\"classification\":"<<quote(r.status)<<",\"reason\":"<<quote(r.reason)
        <<",\"frame\":"<<r.frame<<",\"elapsed_frames\":"<<r.frames<<",\"replay_ms\":"<<r.replayMs<<",\"submitted\":"<<r.submitted<<",\"parent_action10\":"<<r.parent
        <<",\"native_child\":"<<r.child<<",\"target_effect\":"<<r.effect<<",\"returned\":"<<r.returned<<",\"target_slot\":"<<r.target<<",\"boundary_actor\":"<<r.boundaryActor
        <<",\"poison_context\":"<<r.poisonContext<<",\"poison_cleared\":"<<r.poisonCleared<<",\"healing_queued\":"<<r.healingQueued<<",\"libra_hp_message\":"<<r.libraHP<<",\"libra_weakness_message\":"<<r.libraWeakness
        <<",\"mp_before\":"<<r.mpBefore<<",\"mp_after\":"<<r.mpAfter<<",\"native_cost\":"<<r.cost<<",\"mp_decrements\":"<<r.charges<<",\"observed_actions\":[";
    bool comma=false;for(int action:r.actions){if(comma)out<<',';comma=true;out<<action;}out<<"],\"actors\":[";
    for(unsigned slot=0;slot<13;++slot){if(slot)out<<',';out<<"{\"slot\":"<<slot<<",\"hp_before\":"<<r.hpBefore[slot]<<",\"hp_after\":"<<r.hpAfter[slot]
        <<",\"status_before\":"<<r.statusBefore[slot]<<",\"status_after\":"<<r.statusAfter[slot]
        <<",\"row_before\":"<<r.rowBefore[slot]<<",\"row_after\":"<<r.rowAfter[slot]<<",\"base_x_before\":"<<r.baseBefore[slot]<<",\"base_x_after\":"<<r.baseAfter[slot]<<'}';}out<<"]}";
}
#include "debug_job_validation.h"
#include "debug_battle_lab.h"
#include "formation_sweep.h"
#include "player_menu_sweep.h"
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;
    if(argc>=6&&std::string(argv[4])=="--enemy-spell-lab")return enemySpellLab(argc,argv);
    if(argc>=7&&std::string(argv[4])=="--formation-sweep")return formationSweep(argc,argv);
    if(argc==7&&std::string(argv[4])=="--debug-lab")return debugBattleLab(argv);
    if(argc>=7&&std::string(argv[4])=="--debug-jobs")return debugJobs(argc,argv);
    if((argc==5||argc==6)&&std::string(argv[4])=="--player-item-lab")return playerItemSweep(argc,argv);
    if(argc==5&&std::string(argv[4])=="--player-w-item-lab")return playerWItemSweep(argv);
    if(argc>=5&&argc<=7&&std::string(argv[4])=="--player-throw-lab")return playerItemSweep(argc,argv,true);
    if(argc==7&&std::string(argv[4])=="--player-ability-lab")return playerAbilityLab(argv);
    if(argc==6&&std::string(argv[4])=="--player-call-lab")return playerAbilityLab(argv,std::stoi(argv[5]));
    require(argc==4||argc==6,"Expected assets, reports, output directory and optional --cases 1,2,3,25,49,155");
    const std::filesystem::path root=argv[1],reports=argv[2],output=argv[3];std::filesystem::create_directories(output);
    std::set<int> requested{1,2,3,25,49,155};if(argc==6){require(std::string(argv[4])=="--cases","Expected --cases");requested.clear();std::istringstream ids(argv[5]);std::string id;while(std::getline(ids,id,','))requested.insert(std::stoi(id));}
    auto source=readStoryCheckpoint(reports/"debug-party-prepared-122.ffs");require(source.layout==10&&source.boundary.empty(),"Prepared native-layout debug checkpoint");
    require(source.assets==storyAssetFingerprint(root),"Original asset fingerprint");Session session(source,root,output);auto& s=*session.state;
    require(s.debugProfile==1&&s.canOpenFieldMenu(),"Prepared debug field must be controllable");const auto knowledge=fieldMagicKnowledge(s.battlePersistent,s.memberTables,0);
    std::vector<int> learned;for(unsigned id=1;id<knowledge.size();++id)if(knowledge[id])learned.push_back(int(id));require(learned.size()==211,"Expected211 learned spells in explicit debug profile");
    Entry entry;try{entry=enter(session);}catch(const Stop& stop){session.saveStop("entry",stop);entry.status="encounter-boundary";entry.reason=stop.reason;}
    std::cout<<"ENTRY "<<entry.status<<" frame="<<s.frame<<" formation="<<s.battle.view().i32(0x7dc4)<<" walking="<<entry.walkingFrames<<" battle="<<entry.battleFrames<<'\n';
    Presence presence;std::optional<StoryCheckpoint> prefix;long long verificationMs=0;
    if(entry.ready){session.save("before-actions");prefix=session.checkpoint();const auto start=Clock::now();Session verify(*prefix,root,output);verificationMs=milliseconds(start);
        require(storyStateFingerprint(*verify.state)==prefix->state,"Independent before-actions replay fingerprint");
        try{presence=enumerateMenus(session);session.save("menu-survey-return");}catch(const Stop& stop){session.saveStop("menu-survey",stop);entry.status="menu-survey-boundary";entry.reason=stop.reason;}}
    std::set<int> exposed;for(const auto& [command,list]:presence.lists)for(const auto& [spell,on]:list)if(std::find(learned.begin(),learned.end(),spell)!=learned.end())exposed.insert(spell);
    if(entry.ready&&entry.reason.empty())require(exposed.size()==111,"Expected111 learned spells in actual default battle menus");
    const auto sourceFingerprint=storyStateFingerprint(s);std::vector<std::pair<int,Probe>> probes;for(int spell:learned)probes.emplace_back(spell,probe(s,spell));require(storyStateFingerprint(s)==sourceFingerprint,"Isolated preflight changed the actual runtime");
    BattleControls labels;loadBattleControlMessages(labels,Bytes::load(root/"system_message.msd"),1);std::vector<Live> routes;
    if(prefix)for(const auto [spell,command]:std::array<std::pair<int,int>,6>{{{1,6},{2,6},{3,6},{25,7},{49,9},{155,5}}})if(requested.count(spell)){
        routes.push_back(live(*prefix,root,output,spell,command,labels.spells.at(spell)[0]));const auto& r=routes.back();std::cout<<"LIVE spell="<<spell<<" "<<r.status<<" frames="<<r.frames<<" replay_ms="<<r.replayMs<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<'\n';}
    unsigned savedCheckpoints=0,verifiedCheckpoints=0;std::set<std::tuple<std::uint64_t,unsigned,std::string>> checked;
    const auto verifyFile=[&](const std::string& name){const auto c=readStoryCheckpoint(output/(name+".ffs"));++savedCheckpoints;
        if(!checked.emplace(c.state,c.frame,c.boundary).second)return;
        Session verify(c,root,output);require(storyStateFingerprint(*verify.state)==c.state&&verify.source.seed==source.seed,"Full saved route checkpoint replay");++verifiedCheckpoints;};
    if(prefix){for(const char* name:{"encounter-entry","before-actions","menu-survey-return"})verifyFile(name);
        for(const auto& route:routes){const auto stem="live-spell-"+std::to_string(route.spell);verifyFile(stem+"-source");
            if(route.effect)verifyFile(stem+"-effect");
            if(!route.reason.empty()){verifyFile(stem+"-before");verifyFile(stem+"-stop");}
            else if(route.returned)verifyFile(stem+"-return");}}
    std::ofstream out(output/"battle-execution-sweep.json");require(bool(out),"Open execution survey report");out<<std::boolalpha;
    out<<"{\"runtime\":"<<quote(checkpointRuntime)<<",\"source\":\"debug-party-prepared-122.ffs\",\"seed\":"<<source.seed<<",\"assets\":"<<source.assets
        <<",\"layout\":"<<source.layout<<",\"source_state\":"<<source.state<<",\"source_replay_ms\":"<<session.replayMs<<",\"prefix_replay_ms\":"<<verificationMs
        <<",\"saved_checkpoints\":"<<savedCheckpoints<<",\"unique_full_checkpoint_replays\":"<<verifiedCheckpoints
        <<",\"entry\":{\"classification\":"<<quote(entry.status)<<",\"reason\":"<<quote(entry.reason)<<",\"walking_frames\":"<<entry.walkingFrames<<",\"battle_frames\":"<<entry.battleFrames<<",\"steps\":"<<entry.steps<<",\"formation\":"<<entry.formation<<'}'
        <<",\"learned_count\":"<<learned.size()<<",\"actual_menu_member\":0,\"actual_menu_actor\":0,\"actual_menu_exposed_count\":"<<exposed.size()
        <<",\"preflight_scope\":\"Isolated value copies and constructed leaf work records; no live-clone or full-execution claim\",\"spells\":[";
    bool comma=false;for(const auto& [spell,p]:probes){if(comma)out<<',';comma=true;const auto magic=s.battlePersistent.magic.at(spell).view();
        out<<"{\"id\":"<<spell<<",\"name\":"<<quote(labels.spells.at(spell)[0])<<",\"category\":"<<unsigned(magic.u8(0x10))<<",\"cost_type\":"<<unsigned(magic.u8(0x18))<<",\"base_cost\":"<<unsigned(magic.u8(0x19))
            <<",\"hp_mode\":"<<magic.u16(0x22)<<",\"damage_mode\":"<<magic.u16(0x24)<<",\"formula\":"<<magic.i16(0x28)<<",\"script\":"<<magic.i16(0x36)<<",\"target_flags\":"<<unsigned(magic.u8(0x44))
            <<",\"menu_classification\":"<<quote(!entry.ready?"encounter-not-reached":exposed.count(spell)?"actual-menu-present":"requires-additional-loadout")<<",\"actual_commands\":[";
        bool listComma=false;for(const auto& [command,list]:presence.lists)if(const auto at=list.find(spell);at!=list.end()){if(listComma)out<<',';listComma=true;out<<"{\"command\":"<<command<<",\"enabled\":"<<at->second<<'}';}
        out<<"],\"isolated_leaf_preflight\":{\"classification\":"<<quote(p.classification)<<",\"reason\":"<<quote(p.reason)<<",\"copied_inputs_unchanged\":"<<p.unchanged
            <<",\"mp_before\":"<<p.mpBefore<<",\"mp_after\":"<<p.mpAfter<<",\"attempted_rng_draws\":"<<p.attemptedDraws<<"}}";
    }
    out<<"],\"live_representatives\":[";comma=false;for(const auto& route:routes){if(comma)out<<',';comma=true;writeLive(out,route);}out<<"]}\n";out.close();
    require(bool(out),"Write execution survey report");std::cout<<"SURVEY learned="<<learned.size()<<" actual_menu="<<exposed.size()<<" isolated_leaf="<<probes.size()<<" live_routes="<<routes.size()<<" report="<<(output/"battle-execution-sweep.json").string()<<'\n';
    // New native boundaries are evidence, not fabricated success. Supported
    // early spells still have to finish when the actual encounter permits it.
    if(!entry.ready||!entry.reason.empty())return 2;
    // A route that completes with its effect, cost and one charge passes whatever family it is in
    // (summons such as Sylph 49 became supported in 0.1.212 without a family predicate here).
    for(const auto& route:routes){if(route.status=="live-completed")continue;const auto m=s.battlePersistent.magic.at(route.spell).view();const bool supported=route.spell<=3||battlePlainHPMagicFamily(m)||battleGroupHPMagicFamily(m)||battleStatusMagicFamily(m)||battleRegenMagicFamily(m)||battleBlueHPMagicFamily(m)||(battleControlMagicFamily(m)||battleSharedHPMagicFamily(m)||battleAilmentMagicFamily(m)||battleIncapacitationMagicFamily(m)||battleRevivalMagicFamily(m));
        if(supported&&route.status!="live-completed")return 3;
        if(!supported&&(route.status!="live-action-boundary"||route.reason.find("Spell "+std::to_string(route.spell)+" execution requires its native family owner")==std::string::npos||route.mpAfter!=route.mpBefore))return 4;}
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
