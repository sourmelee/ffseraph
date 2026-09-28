#include "field_control.h"
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
using namespace seraph;
namespace {
int checks=0,failures=0;
void check(bool ok,const std::string& name,bool quiet=false) {
    ++checks;if(!ok) ++failures;if(!ok || !quiet) std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';
}
template<class F> void rejects(F fn,const char* name) {bool ok=false;try {fn();} catch(const std::runtime_error&) {ok=true;}check(ok,name);}
void synthetic() {
    check(fieldKeyboardDirection(0xf0000)==1 && fieldKeyboardDirection(0xd0000)==2 &&
        fieldKeyboardDirection(0x50000)==4 && fieldKeyboardDirection(0x40000)==8,"keyboard priority is up, down, left, right");
    check(fieldKeyboardDirection(0x154)==0,"mobile legacy key bits do not masquerade as desktop direction keys");
    rejects([]{fieldControlCommand(16,0,{});},"blocked flags require a candidate direction");
    rejects([]{fieldControlCommand(1,4,{});},"noncardinal facing rejected");
    rejects([]{fieldControlCommand(1,0,{});},"single-candidate selection still requires RNG service");
    rejects([]{fieldControlCommand(1,0,[](unsigned){return 1;});},"out-of-range random result rejected");
    rejects([]{fieldControlPassFlags(256,15);},"unsupported pass flag bits rejected");
    FieldControlActor actor;FieldControlState state;FieldControlContext context;
    rejects([&]{fieldKeyboardStep(actor,state,context,{});},"missing engine services stop before movement");
    FieldControlServices services;services.command=[](int){};services.activeHit=[]{};services.moveAction=[]{};services.moveEnd=[]{};
    state.idleTicks=std::numeric_limits<int>::max();
    rejects([&]{fieldKeyboardStep(actor,state,context,services);},"idle counter overflow stops explicitly");
}
void vectors(const char* path) {
    std::ifstream input(path);std::string line;
    if(!std::getline(input,line) || line!="SERAPH_CONTROL_ARM_V1") throw std::runtime_error("Missing/invalid ARM control fixture");
    int count=0,passCount=0,choiceCount=0,dispatchCount=0,actionCount=0;
    while(std::getline(input,line)) {
        if(line.empty()) continue;
        std::istringstream row(line);char kind=0;row>>kind;bool ok=false;
        if(kind=='P') {
            unsigned flags=0,event=0,expected=0;row>>flags>>event>>expected;
            ok=fieldControlPassFlags(flags,event)==expected;++passCount;
        } else if(kind=='C') {
            unsigned flags=0,facing=0,roll=0;int expected=0,expectedDraws=0,draws=0;
            row>>flags>>facing>>roll>>expected>>expectedDraws;
            auto result=fieldControlCommand(flags,facing,[&](unsigned bound){++draws;return int((roll&0x7fffffff)%bound);});
            ok=result==expected && draws==expectedDraws;++choiceCount;
        } else if(kind=='A') {
            FieldControlActor actor;int command=0,action=0,facing=0,speed=0,duration=0;
            row>>command>>actor.facing>>actor.speed>>actor.normalSpeed>>action>>facing>>speed>>duration;
            actor.elapsed=42;
            Bytes constants;constants.data.resize(128);constants.data[0x34]=8;
            const std::uint8_t durations[]{12,10,8,6,4,3,2,1};
            for(unsigned i=0;i<8;++i) constants.data[0x37+i]=durations[i];
            const auto result=fieldKeyboardAction(actor,command,constants);
            ok=result.action==action && result.facing==unsigned(facing) && result.speed==speed && result.duration==duration &&
                result.elapsed==0 && result.normalSpeed==actor.normalSpeed;
            ++actionCount;
        } else if(kind=='D') {
            FieldControlActor actor;FieldControlState state;FieldControlContext context;
            int sync=0,touch=0,active=0,ended=0,postAction=0,postElapsed=0,postDuration=0;
            unsigned flags=0,roll=0;
            row>>actor.elapsed>>actor.duration>>actor.action>>actor.speed>>actor.normalSpeed>>actor.facing
                >>context.foregroundEvents>>sync>>context.eventFlags>>context.previousEventFlags>>context.mapAge
                >>touch>>context.keys>>flags>>roll>>state.idleTicks>>active>>ended>>postAction>>postElapsed>>postDuration;
            context.syncEvent=sync!=0;context.touchCaptured=touch!=0;state.keyActive=active!=0;state.moveEnded=ended!=0;
            int expectedCommand=0,expectedRequest=0,expectedDraws=0,expectedEnds=0,expectedSpeed=0,expectedBackup=0,expectedIdle=0,expectedActive=0,expectedEnded=0;
            std::string expectedLog;
            row>>expectedCommand>>expectedRequest>>expectedDraws>>expectedEnds>>expectedSpeed>>expectedBackup
                >>expectedIdle>>expectedActive>>expectedEnded>>expectedLog;
            int command=-1,requested=0,draws=0,ends=0;std::string log;
            FieldControlServices services;
            services.passFlags=[&](unsigned direction){requested=int(direction);log+='P';return flags;};
            services.random=[&](unsigned bound){++draws;log+='R';return int((roll&0x7fffffff)%bound);};
            services.command=[&](int value){command=value;log+='C';}; // Prescribed service, matching the ARM seam.
            services.activeHit=[&]{log+='H';};
            services.moveAction=[&]{log+='M';actor.action=postAction;actor.elapsed=postElapsed;actor.duration=postDuration;};
            services.moveEnd=[&]{++ends;log+='E';};
            fieldKeyboardStep(actor,state,context,services);
            ok=command==expectedCommand && requested==expectedRequest && draws==expectedDraws && ends==expectedEnds &&
                actor.speed==expectedSpeed && actor.normalSpeed==expectedBackup && state.idleTicks==expectedIdle &&
                state.keyActive==(expectedActive!=0) && state.moveEnded==(expectedEnded!=0) && log==expectedLog;
            ++dispatchCount;
        } else throw std::runtime_error("Unknown ARM control row kind");
        if(!row) throw std::runtime_error("Truncated ARM control row");
        std::string suffix;if(row>>suffix) throw std::runtime_error("Unexpected ARM control row suffix");
        check(ok,"original ARM control vector "+std::to_string(++count),true);
    }
    check(passCount==1296 && choiceCount==868 && dispatchCount==512 && actionCount==540,"all 3216 original ARM control cases replayed natively");
}
}
int main(int argc,char** argv) {
    try {synthetic();if(argc!=2) throw std::runtime_error("Expected ARM control fixture path");vectors(argv[1]);}
    catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
    std::cout<<checks<<" control checks, "<<failures<<" failures\n";return failures?1:0;
}
