#include "field_auto.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool v,const char* why){if(!v)throw std::runtime_error(why);}
std::string append(std::string& log,const std::string& call){if(!log.empty())log+=';';log+=call;return log;}
void equal(const A& a,const A& expected,unsigned index) {
    if(a.words==expected.words)return;
    for(unsigned i=0;i<50;++i)if(a.words[i]!=expected.words[i])std::cerr<<"case "<<index<<" word"<<i<<" got "<<a.words[i]<<" expected "<<expected.words[i]<<'\n';
    throw std::runtime_error("actor state differs from original");
}
struct World {
    FieldResources resources{[](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected image work");}};
    FieldActors actors;
    FieldTileMap map;
    std::array<std::vector<FieldChip>,2> chips;
    FieldActorAnimationState clock{2,7.25f,1.5f,true};
    std::vector<FieldTrigger> triggers;
    unsigned draws=0,diagnostics=0;
    World(const Bytes& c):actors(c,resources,{}) {
        map.start.width=map.start.height=8;map.layers.resize(1);
        map.layers[0].enabled=true;map.layers[0].tiles.assign(64,0);chips[0]={{15,0}};
    }
    void step(const Bytes& c,const Bytes& types,bool active,unsigned roll) {
        auto& a=actors.at(1);FieldEvent e{};e.header[1]=8;e.header[4]=e.header[5]=8;e.header[6]=1;
        const std::vector<FieldEvent> events{e};
        FieldAutoServices s;
        s.eventActive=[&](int id){require(id==8,"event identity");return active;};
        const auto at=[&](FieldCell cell){return fieldAppearingEventAt(events,actors.collision(map,chips),cell,[](const auto&){return true;});};
        s.passFlags=[&]{const auto snapshot=actors.collision(map,chips);return fieldActorPassFlags(map,a,{a[A::layer],a[A::x],a[A::y]},15,FieldActorRect{0,0,8,8},[&](unsigned d){return fieldMovePass(map,chips,snapshot,1,0,d,at);});};
        s.random=[&](unsigned bound){require(bound>0,"random bound");++draws;return int(roll%bound);};
        s.command=[&](int cmd){fieldAutoActorCommand(a,clock,cmd,c,types);};
        s.passiveHit=[&](unsigned direction){if(const auto hit=fieldPassiveHit(map,chips,actors.collision(map,chips),1,0,direction,at)){if(triggers.size()<32)triggers.push_back(*hit);else ++diagnostics;}};
        s.motor=[&]{fieldActorMotor(a,clock,map,chips,types);};
        fieldAutoStep(a,int(c.u8(0x40))-1,s);
    }
};
}
int main(int argc,char** argv){try{
    require(argc==2,"Expected NPC fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);require(line=="SERAPH_FIELD_AUTO_ARM_V1","fixture version");
    const auto bytes=[&]{std::getline(in,line);std::istringstream row(line);Bytes b;int v;while(row>>v)b.data.push_back(std::uint8_t(v));return b;};
    const auto c=bytes(),types=bytes();unsigned count=0,commands=0,dispatch=0,geometry=0,coupled=0,hits=0,fullQueues=0;
    while(std::getline(in,line)) {
        std::istringstream row(line);char kind;row>>kind;++count;
        if(kind=='C') {
            int cmd;A a,expected;int seq;float phase,rate;row>>cmd;for(auto& v:a.words)row>>v;for(auto& v:expected.words)row>>v;row>>seq>>phase>>rate;
            FieldActorAnimationState clock{2,7.25f,1.5f,true};fieldAutoActorCommand(a,clock,cmd,c,types);equal(a,expected,count);
            require(clock.sequence==seq && clock.phase==phase && clock.rate==rate,"command animation");++commands;
        } else if(kind=='D') {
            A a;int active;unsigned flags,roll,expectedDraws;std::string expectedLog;
            row>>a[A::pattern]>>a[A::action]>>active>>a[A::elapsed]>>a[A::duration]>>a[A::frequency]>>flags>>a[A::facing]>>roll>>expectedDraws>>expectedLog;
            a[A::id]=8;a[A::layer]=1;a[A::x]=a[A::y]=4;auto before=a.words;std::string log;unsigned draws=0;
            FieldAutoServices s;
            s.eventActive=[&](int id){require(id==8,"dispatcher event");append(log,"ACTIVE");return active!=0;};
            s.passFlags=[&]{append(log,"PASS,1,4,4,15");return flags;};
            s.random=[&](unsigned bound){require(roll<bound,"dispatcher bounded choice");++draws;append(log,"RNG,"+std::to_string(roll));return int(roll);};
            s.command=[&](int cmd){append(log,"COMMAND,"+std::to_string(cmd)+",0");};
            s.passiveHit=[&](unsigned d){append(log,"HIT,"+std::to_string(d));};
            s.motor=[&]{append(log,"MOTOR");};
            fieldAutoStep(a,4,s);require(log==expectedLog && draws==expectedDraws && a.words==before,"dispatch/order differs from original");++dispatch;
        } else if(kind=='P') {
            FieldTileMap map;A a;FieldCell from;std::array<int,4> wrap,results;FieldActorRect rect;unsigned request,expected,n;
            row>>map.start.width>>map.start.height>>a[A::pattern]>>from.layer>>from.x>>from.y;
            for(auto& v:wrap)row>>v;row>>rect.x>>rect.y>>rect.width>>rect.height>>request;
            for(auto& v:results)row>>v;row>>expected>>n;std::vector<unsigned> calls,expectedCalls(n);for(auto& v:expectedCalls)row>>v;
            map.layers.resize(2);for(unsigned i=0;i<2;++i){map.layers[i].wrapX=wrap[2*i]!=0;map.layers[i].wrapY=wrap[2*i+1]!=0;}
            const auto got=fieldActorPassFlags(map,a,from,request,rect,[&](unsigned d){calls.push_back(d);return FieldPass(results[d]);});
            require(got==expected && calls==expectedCalls,"rectangle/collision call order differs from original");++geometry;
        } else if(kind=='F') {
            int active,passage,effect,queued;unsigned roll;A expected;World w(c);row>>active>>roll>>passage>>effect>>queued;
            for(auto slot:{1,0,2})for(auto& v:w.actors.at(slot).words)row>>v;for(auto& v:expected.words)row>>v;
            unsigned n;row>>n;std::vector<FieldTrigger> triggers(n);for(auto& t:triggers)row>>t.type>>t.parameter;
            int seq;float phase,rate;unsigned draws,diagnostics;row>>seq>>phase>>rate>>draws>>diagnostics;
            w.chips[0]={{unsigned(passage),unsigned(effect)}};
            for(int i=0;i<queued;++i)w.triggers.push_back({0x70+i,-i});
            const auto player=w.actors.at(0).words,other=w.actors.at(2).words;
            w.step(c,types,active!=0,roll);equal(w.actors.at(1),expected,count);
            require(w.actors.at(0).words==player && w.actors.at(2).words==other,"unrelated actor mutation");
            require(w.triggers.size()==triggers.size(),"passive-hit queue size");
            for(unsigned i=0;i<n;++i)require(w.triggers[i].type==triggers[i].type && w.triggers[i].parameter==triggers[i].parameter,"passive-hit queue contents");
            require(w.clock.sequence==seq && w.clock.phase==phase && w.clock.rate==rate && w.draws==draws && w.diagnostics==diagnostics,"coupled animation/RNG/diagnostics differ from original");
            hits+=n==1;fullQueues+=n==32;++coupled;
        } else throw std::runtime_error("Unknown NPC vector");
        require(bool(row),"truncated NPC fixture");std::string tail;require(!(row>>tail),"NPC fixture suffix");
    }
    require(commands==660 && dispatch==1444 && geometry==1536 && coupled==384,"incomplete NPC matrix");
    require(hits>0 && fullQueues>0,"missing passive-hit/queue specimens");
    World w(c);w.actors.at(1)[A::id]=8;w.actors.at(1)[A::pattern]=2;w.map.layers[0].wrapX=true;w.map.retainLegacyWrapBoundary=true;
    const auto before=w.actors.at(1).words;bool refused=false;try{w.step(c,types,false,0);}catch(const Unsupported&){refused=true;}
    require(refused && w.draws==0 && w.actors.at(1).words==before,"legacy wrap stop precedes RNG and actor mutation");
    std::cout<<count<<" original NPC cases: "<<commands<<" command, "<<dispatch<<" dispatch, "<<geometry<<" geometry, "<<coupled<<" coupled; "<<hits<<" passive hits / "<<fullQueues<<" saturated queues\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
