#include "field_actors.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
Bytes constants(){Bytes c{std::vector<std::uint8_t>(256)};c.data[11]=125;return c;}
struct World {
    FieldResources resources{[](const auto&,int,int)->FieldImage {throw std::runtime_error("Query loaded an image");}};
    FieldActors actors{constants(),resources,{}};
    World(){actors.at(0)[A::id]=125;}
};
FieldEvent event(int id,int type=1,int boot=0,std::vector<FieldCommand> commands={}) {
    FieldEvent e{};e.header[0]=std::uint8_t(unsigned(id)>>8);e.header[1]=std::uint8_t(id);e.header[7]=std::uint8_t(type);e.header[8]=std::uint8_t(boot);e.commands=std::move(commands);return e;
}
void arm(const std::filesystem::path& file) {
    std::ifstream in(file);std::string header;std::getline(in,header);require(header=="SERAPH_EVENT_ACTIVE_ARM_V1","Event-state fixture header");unsigned count=0;int id;
    while(in>>id) {
        int type,appear,live,physical,slot,step,steps,ps,pt,n;in>>type>>appear>>live>>physical>>slot>>step>>steps>>ps>>pt>>n;
        std::vector<FieldTrigger> triggers;for(int i=0;i<n;++i){int t,p;in>>t>>p;triggers.push_back({t,p});}int direct,wrapped;in>>direct>>wrapped;require(bool(in),"Truncated event-state fixture");
        FieldBanks banks(0);banks.setFlag(0,0,appear!=0);World w;auto& actor=w.actors.at(physical);actor[A::id]=id==125?8:id;actor[A::slot]=slot;actor[A::elapsed]=step;actor[A::duration]=steps;
        w.actors.at(0)[A::elapsed]=ps;w.actors.at(0)[A::duration]=pt;
        std::vector<FieldEvent> events{event(id==-1?-1:8),event(9),event(256)};
        if(id!=125){auto& e=events[id==8 || id==-1?0:2];e.header[7]=std::uint8_t(type);e.header[9]=1;e.header[13]=1;}
        const auto before=w.actors.slots();unsigned activeCalls=0;
        const auto active=[&](int target){require(target==id,"Activity lookup changed target");++activeCalls;return live==1;};
        banks.eventActiveReference=[&](const FieldBanks& read,int target){return fieldEventActiveState(read,target,125,events,&w.actors,triggers,active);};
        require(fieldEventActiveState(banks,id,125,events,&w.actors,triggers,active)==direct && fieldReference(banks,6,id,0,4)==wrapped,"Event-state result differs from original ARM");
        require(activeCalls==(id==125 || !appear?0U:2U),"Original appearance/player short-circuit order changed");
        for(unsigned i=0;i<64;++i)require(before[i].words==w.actors.at(i).words,"Event-state query changed an actor");++count;
    }
    require(count==512,"Original event-state record inventory");std::cout<<count<<" original event-state leaf/wrapper pairs match\n";
}
void boundaries() {
    FieldBanks banks(0);World w;std::vector<FieldEvent> events{event(8,0)};auto& actor=w.actors.at(7);actor[A::id]=8;actor[A::elapsed]=actor[A::duration]=2;actor[A::slot]=63;
    const auto state=[&](int id,const std::vector<FieldTrigger>& triggers=std::vector<FieldTrigger>{}){return fieldEventActiveState(banks,id,125,events,&w.actors,triggers,[](int){return false;});};
    require(state(8,{{0x14,8}})==1 && state(8,{{0x14,63}})==3,"NPC completion uses slot word, not event ID or physical index");
    w.actors.at(1)=actor;w.actors.at(1)[A::elapsed]=-1;require(state(8)==2,"Original first matching actor wins");w.actors.at(1)[A::id]=-1;
    bool stopped=false;try{state(777);}catch(const Unsupported&){stopped=true;}require(stopped,"Missing event ID guessed absent");
    actor[A::id]=-1;stopped=false;try{state(8);}catch(const Unsupported&){stopped=true;}require(stopped,"Unbounded original actor scan guessed idle");
    events[0].header[9]=1;events[0].header[13]=1;
    require(fieldEventActiveState(banks,8,125,events,nullptr,{},{} )==0,"Absent event must not require actor or stack owners");
    banks.setFlag(0,0,true);stopped=false;try{fieldEventActiveState(banks,8,125,events,nullptr,{},{});}catch(const Unsupported&){stopped=true;}require(stopped,"Missing stacks guessed inactive");
    require(fieldEventActiveState(banks,8,125,events,nullptr,{},[](int){return true;})==4,"Active record takes precedence over missing actor");
    banks.eventActiveReference=[&](const FieldBanks& read,int id){return fieldEventActiveState(read,id,125,events,nullptr,{},[](int){return true;});};
    auto transaction=banks;transaction.resetForMapSelect();transaction.resetForReload();require(fieldReference(transaction,6,8,0,4)==4,"Bank reset lost event-state owner");
    transaction.setFlag(0,0,false);require(fieldReference(transaction,6,8,0,4)==0 && fieldReference(banks,6,8,0,4)==4,"Copied bank transaction read the captured host's appearance flags");
    stopped=false;try{fieldReference(transaction,6,8,1,0);}catch(const Unsupported&){stopped=true;}require(stopped,"Unrelated actor reference acknowledged");
    std::cout<<"Missing owners, first-match aliases, trigger identity and bank-copy/reset boundaries pass\n";
}
FieldCommand query(int target,int cell){return {0,{3,6,0,0,2,0,std::uint8_t(cell),0,0,std::uint8_t(unsigned(target)>>8),std::uint8_t(target),0,0,0,0,0,4}};}
void scheduler() {
    FieldBanks banks(0);World w;FieldSceneServices scene(constants());scene.eventMode=FieldEventMode{0x20000,0x20000};
    auto other=event(7,1,5,{{0,{0x32,0,4}},{3,{0x57}}});
    auto root=event(5,1,5,{query(5,11),query(7,14),{17,{0x66,0,0,1,1,0,0}},{24,{0x57}}});
    auto callee=event(257,1,0,{query(5,12),query(257,13),{17,{0x32,0,2}},{20,{0x57}}});
    FieldEventLoop loop({other,root,callee},&w.actors);banks.eventActiveReference=[&](const FieldBanks& read,int id){return loop.eventActiveState(read,id,125);};
    loop.tick(banks,{},scene);
    require(banks.variable(2,11)==1 && banks.variable(2,13)==1,"Executing popped record incorrectly counted as active");
    require(banks.variable(2,12)==4 && banks.variable(2,14)==4,"Caller/other-root live records lost query ownership");
    require(loop.eventActiveState(banks,5,125)==4 && loop.eventActiveState(banks,257,125)==4,"Waiting callee/caller records must be visible after the pass");
    scene.nextFrameTriggers={{0x13,0}};w.actors.at(0)[A::elapsed]=2;w.actors.at(0)[A::duration]=2;loop.tick(banks,{},scene);
    require(fieldReference(banks,6,125,0,4)==3,"Current-pass player completion trigger lost");
    loop.tick(banks,{},scene);require(fieldReference(banks,6,125,0,4)==1,"Previous pass completion trigger leaked");
    loop.release();bool stopped=false;try{fieldReference(banks,6,5,0,4);}catch(const Unsupported&){stopped=true;}require(stopped,"Released map event owner guessed valid");
    std::cout<<"Actual scheduler self/caller/other-root, suspended records, frame triggers and release pass\n";
}
}
int main(int argc,char** argv){try{require(argc==2,"Expected original event-state fixture");arm(argv[1]);boundaries();scheduler();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
