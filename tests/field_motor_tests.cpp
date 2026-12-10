#include "field_motor.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void wrappedMotor(const char* fixture) {
    std::ifstream input(fixture);
    std::string line;
    if(!std::getline(input,line) || line!="SERAPH_MOTOR_WRAP_ARM_V1") throw std::runtime_error("Invalid wrapped motor fixture");
    unsigned count=0;
    while(std::getline(input,line)) {
        std::istringstream row(line);
        FieldTileMap map;map.layers.resize(1);
        auto& layer=map.layers[0];
        FieldActorAnimationState clock;
        row>>map.start.width>>map.start.height>>layer.wrapX>>layer.wrapY>>clock.sequence>>clock.phase>>clock.rate;
        if(!row || map.start.width<1 || map.start.width>8 || map.start.height<1 || map.start.height>8)
            throw std::runtime_error("Invalid wrapped motor geometry");
        layer.enabled=true;layer.tiles.assign(map.start.width*map.start.height,0);
        std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};
        FieldActor a,expected;
        for(auto& word:a.words)row>>word;
        std::uint32_t packed=0;bool active=false;row>>packed>>active;
        for(auto& word:expected.words)row>>word;
        int sequence=0;float phase=0,rate=0;row>>sequence>>phase>>rate;
        std::string suffix;
        if(!row || row>>suffix)throw std::runtime_error("Invalid wrapped motor row");
        const auto destination=fieldActorDestination(a,map,chips);
        const auto actual=unsigned(destination.x)|(unsigned(destination.y)<<8)|(unsigned(destination.layer)<<20);
        const bool running=fieldActorMotor(a,clock,map,chips,{});
        ++count;
        if(actual!=packed || running!=active || a.words!=expected.words || clock.sequence!=sequence || clock.phase!=phase || clock.rate!=rate)
            throw std::runtime_error("Wrapped ARM motor mismatch at row "+std::to_string(count));
    }
    if(count!=48)throw std::runtime_error("Incomplete wrapped ARM motor fixture");
    std::cout<<count<<" wrapped ARM motor ticks passed\n";
}
}
int main(int argc,char** argv) {
    unsigned checks=0,failures=0;
    try {
        if(argc==3 && std::string(argv[1])=="--wrap") {wrappedMotor(argv[2]);return 0;}
        if(argc!=2) throw std::runtime_error("Expected motor fixture");
        std::ifstream in(argv[1]);std::string line;std::getline(in,line);
        if(line!="SERAPH_MOTOR_ARM_V1") throw std::runtime_error("Invalid motor fixture");
        auto bytes=[&]{std::getline(in,line);std::istringstream row(line);int v;Bytes b;while(row>>v) b.data.push_back(std::uint8_t(v));return b;};
        const auto c=bytes(),types=bytes();FieldTileMap map;map.start.width=map.start.height=8;map.layers.resize(1);
        map.layers[0].enabled=true;map.layers[0].tiles.assign(64,0);std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};
        while(std::getline(in,line)) {
            std::istringstream row(line);int cmd,enabled;FieldActorAnimationState animation;FieldActor a,expected;
            row>>cmd>>enabled>>animation.phase>>animation.rate;animation.enabled=enabled!=0;animation.sequence=2;
            for(auto& w:a.words) row>>w;
            std::uint32_t end;int active,seq;float phase,rate;row>>end>>active;
            for(auto& w:expected.words) row>>w;row>>seq>>phase>>rate;
            if(!row) throw std::runtime_error("Truncated motor vector");std::string tail;if(row>>tail) throw std::runtime_error("Motor vector suffix");
            if(cmd>=0) fieldActorKeyboardCommand(a,animation,cmd,c,types);
            const auto destination=fieldActorDestination(a,map,chips);
            const bool running=fieldActorMotor(a,animation,map,chips,types);
            const auto packed=unsigned(destination.x)|(unsigned(destination.y)<<8)|(unsigned(destination.layer)<<20);
            const bool ok=a.words==expected.words && packed==end && running==(active!=0) && animation.sequence==seq && animation.phase==phase && animation.rate==rate;
            ++checks;if(!ok) {
                ++failures;std::cout<<"FAIL motor "<<checks<<" command "<<cmd<<'\n';
                for(unsigned i=0;i<50;++i) if(a.words[i]!=expected.words[i]) std::cout<<" word"<<i<<" got "<<a.words[i]<<" expected "<<expected.words[i]<<'\n';
            }
        }
        if(checks!=576) throw std::runtime_error("Incomplete motor inventory");
        const auto check=[&](bool ok,const char* name){++checks;if(!ok) ++failures;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
        using A=FieldActor;A a=initialFieldActor(c,0);a[A::id]=125;a[A::x]=a[A::y]=4;
        a[A::pixelX]=a[A::pixelY]=144;a[A::speed]=a[A::normalSpeed]=3;a[A::flags]=0xc43;
        FieldActorAnimationState clock;fieldActorKeyboardCommand(a,clock,3,c,types);
        for(int tick=0;tick<3;++tick) fieldActorMotor(a,clock,map,chips,types);
        const auto destination=fieldActorDestination(a,map,chips);
        check(a[A::x]==5 && destination.x==5 && destination.y==4,"destination remains saved-origin based after the motor crosses the cell boundary");
        for(int tick=0;tick<3;++tick) fieldActorMotor(a,clock,map,chips,types);
        check(a[A::pixelX]==176 && a[A::elapsed]==6,"six incremental steps finish at the original destination center");
        for(unsigned direction:{1U,3U}){
            auto dash=a;auto dashClock=clock;
            fieldActorKeyboardCommand(dash,dashClock,int(direction),c,types);
            dash[A::duration]=2;
            check(fieldActorMotor(dash,dashClock,map,chips,types,true)&&
                !fieldActorMotor(dash,dashClock,map,chips,types,true),"Two-tick dash completes exactly one tile");
            const auto x=dash[A::pixelX],y=dash[A::pixelY];
            auto legacy=dash;auto legacyClock=dashClock;
            fieldActorMotor(legacy,legacyClock,map,chips,types);
            check(legacy[A::pixelX]!=x||legacy[A::pixelY]!=y,"Old dash journals reproduce the expired walk increment");
            for(int i=0;i<4;++i)fieldActorMotor(dash,dashClock,map,chips,types,true);
            check(dash[A::pixelX]==x&&dash[A::pixelY]==y&&dash[A::elapsed]==6,
                "A blocked short walk keeps the last accepted tile as its clock advances");
        }
        const auto before=a.words;map.layers[0].wrapX=true;map.retainLegacyWrapBoundary=true;bool refused=false;
        try {fieldActorMotor(a,clock,map,chips,types);} catch(const Unsupported&) {refused=true;}
        check(refused && a.words==before,"legacy wrap stops without advancing the actor");map.layers[0].wrapX=false;map.retainLegacyWrapBoundary=false;
        a[A::action]=4;a.words[35]=32;refused=false;try {fieldActorDestination(a,map,chips);} catch(const Unsupported&) {refused=true;}
        check(refused,"out-of-map jump destination stays an explicit boundary");
        clock.phase=16777216.0f;clock.rate=1;clock.advance();
        check(clock.phase==16777216.0f,"persistent animation retains float32 rounding instead of integer-clock extrapolation");
        std::cout<<checks<<" motor checks, "<<failures<<" failures\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
    return failures?1:0;
}
