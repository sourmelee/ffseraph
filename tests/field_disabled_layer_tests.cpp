#include "field_motor.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
using Chips=std::array<std::vector<FieldChip>,2>;
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void rejects(F&& fn,const char* why) {bool refused=false;try{fn();}catch(const std::exception&){refused=true;}require(refused,why);}
bool sameClock(const FieldActorAnimationState& a,const FieldActorAnimationState& b) {return a.sequence==b.sequence && a.phase==b.phase && a.rate==b.rate && a.enabled==b.enabled;}
FieldTileMap blankMap() {FieldTileMap map;map.start.width=map.start.height=3;map.layers.resize(1);return map;}
Bytes animationTypes() {return Bytes{{0,1,0,1,5,9,13,0,1,2,3}};}
A actor() {
    A a;for(unsigned i=0;i<a.words.size();++i) a.words[i]=0x321000+int(i);
    a[A::id]=125;a[A::slot]=0;a[A::layer]=0;a[A::x]=a[A::y]=1;a[A::pixelX]=a[A::pixelY]=48;
    a[A::flags]=0x843;a[A::state]=3;a[A::action]=1;a[A::elapsed]=0;a[A::duration]=6;
    a[A::look]=a[A::previousLook]=a[A::moveDirection]=a[A::facing]=0;a[A::origin]=1|(1<<8);
    a[A::animeType]=0;a[A::animeBase]=1;a[A::anime]=1;return a;
}
void disabledTileFallback() {
    auto map=blankMap();Chips chips;chips[0]={{0x123abcdeU,0x800020U},{15,1}};
    for(int y=0;y<3;++y) for(int x=0;x<3;++x) {
        const auto cell=fieldCellCollision(map,chips,0,x,y);
        require(cell.directions==0x123abcdeU && cell.effects==32,"Disabled tile plane must use decoded chip0 attributes");
    }
    // A disabled plane's stale storage must never replace the original chip0 fallback.
    map.layers[0].tiles.assign(9,0xffff);const auto cell=fieldCellCollision(map,chips,0,1,1);
    require(cell.directions==0x123abcdeU && cell.effects==32,"Disabled tile plane dereferenced stale tile IDs");
    map.layers[0].enabled=true;map.layers[0].tiles.assign(9,1);
    const auto enabled=fieldCellCollision(map,chips,0,1,1);require(enabled.directions==15 && enabled.effects==1,"Enabled tile plane stopped selecting its actual tile");
}
void disabledEffectsOverride() {
    auto map=blankMap();Chips chips;chips[0]={{15,0x800020U}};map.layers[0].effects.assign(9,0);
    constexpr unsigned flags[]{0,1,2,8,4,64,128,16,32,1280,256,512,0,0,1024,0,2048,4096,8192};
    for(unsigned id=0;id<std::size(flags);++id) {
        map.layers[0].effects[4]=std::uint8_t(id);const auto cell=fieldCellCollision(map,chips,0,1,1);
        require(cell.directions==15 && cell.effects==(flags[id]?flags[id]:32),"Disabled tile plane effect override must retain original zero-mapping fallback");
    }
    map.layers[0].effects[4]=19;rejects([&]{fieldCellCollision(map,chips,0,1,1);},"Unknown disabled-layer effect index was guessed");
}
void idleMotorAndClock() {
    const auto map=blankMap();Chips chips;chips[0]={{15,0}};const auto types=animationTypes();
    for(unsigned mode=0;mode<3;++mode) {
        auto a=actor();auto expected=a;FieldActorAnimationState clock{7,2.25f,0.5f,mode!=1};const auto beforeClock=clock;
        if(mode==2) a[A::flags]&=~2;expected=a;expected[A::elapsed]=1;
        require(fieldActorMotor(a,clock,map,chips,types) && a.words==expected.words,"Idle motor changed unrelated words on disabled layer");
        require(clock.sequence==beforeClock.sequence && clock.phase==beforeClock.phase+(mode==0?0.5f:0.0f) && clock.rate==beforeClock.rate && clock.enabled==beforeClock.enabled,"Hidden actor clock/enable gate differs on disabled layer");
    }
    auto a=actor();a[A::look]=3;auto expected=a;expected[A::elapsed]=1;expected[A::previousLook]=3;expected[A::anime]=4;
    FieldActorAnimationState clock{7,2.25f,0.5f,true};fieldActorMotor(a,clock,map,chips,types);
    require(a.words==expected.words && clock.sequence==4 && clock.phase==2.75f && clock.rate==0.5f,"Disabled-layer look update must preserve animation phase/rate");
}
void walkingMotorAndDestination() {
    const auto map=blankMap();Chips chips;chips[0]={{15,0}};const auto types=animationTypes();
    auto a=actor();a[A::action]=2;a[A::moveDirection]=3;FieldActorAnimationState clock{7,0,0.5f,true};
    for(int tick=1;tick<=6;++tick) {
        const auto before=a;const auto destination=fieldActorDestination(a,map,chips);
        require(destination.layer==0 && destination.x==2 && destination.y==1 && a.words==before.words,"Disabled-layer destination must use original saved origin without mutating actor");
        auto expected=a;expected[A::elapsed]=tick;expected[A::pixelX]=48+tick*32/6;expected[A::x]=expected[A::pixelX]/32;
        require(fieldActorMotor(a,clock,map,chips,types)==(tick<6) && a.words==expected.words && clock.phase==tick*0.5f,"Disabled-layer walk progression differs from original cardinal motor");
    }
    require(a[A::pixelX]==80 && a[A::pixelY]==48 && a[A::x]==2 && a[A::y]==1,"Disabled-layer step failed exact destination center");
}
void retainedUnsupportedGuards() {
    auto map=blankMap();Chips chips;chips[0]={{15,0}};const auto types=animationTypes();
    for(unsigned guard=0;guard<4;++guard) {
        map=blankMap();chips[0][0].b=0;
        if(guard<2) {
            map.retainLegacyWrapBoundary=true;
            map.layers[0].wrapX=guard==0;
            map.layers[0].wrapY=guard==1;
        }
        if(guard==2) map.layers[0].attributes.assign(9,0);
        if(guard==3) {
            map.retainLegacyLayerBoundary=true;
            map.layers.resize(2);
            chips[0][0].b=8;
        }
        auto a=actor();a[A::action]=2;FieldActorAnimationState clock{7,2.25f,0.5f,true};const auto before=a;const auto beforeClock=clock;
        rejects([&]{fieldActorMotor(a,clock,map,chips,types);},"Unsupported terrain silently passed through disabled-layer motor");
        require(a.words==before.words && sameClock(clock,beforeClock),"Unsupported terrain advanced actor or animation clock");
        rejects([&]{fieldActorDestination(a,map,chips);},"Unsupported disabled-layer destination was guessed");
    }
    map=blankMap();chips[0].clear();rejects([&]{fieldCellCollision(map,chips,0,1,1);},"Disabled-layer fallback fabricated missing chip0 ownership");
    rejects([&]{fieldCellCollision(map,chips,1,1,1);},"Invalid layer was treated as disabled");
}
void disabledMapPass() {
    const auto map=blankMap();Chips chips;chips[0]={{15,0}};
    for(unsigned direction=0;direction<4;++direction) require(fieldMapPass(map,chips,0,1,1,direction),"Disabled plane ignored real chip0 open directions");
    chips[0][0].a=0;require(!fieldMapPass(map,chips,0,1,1,3),"Disabled plane was guessed universally passable");
    chips[0][0].b=2;require(fieldMapPass(map,chips,0,1,1,3),"Disabled chip0 force-pass effect was lost");
    chips[0][0]={15,1};require(!fieldMapPass(map,chips,0,1,1,3),"Disabled chip0 blocked effect was lost");
    chips[0][0]={15,0};require(!fieldMapPass(map,chips,0,2,1,3),"Disabled map edge was silently wrapped");
}
void retailMap301(const std::filesystem::path& root) {
    const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));const auto found=std::find_if(index.begin(),index.end(),[](const auto& e){return e.mapId==301;});
    require(found!=index.end() && found->pack==0 && found->offset==132018 && found->size==308,"Retail Map301 source location changed");
    const auto map=fieldTileMap(mapPackChunk(Bytes::load(root/"mpk0_0.dat"),*found));
    require(map.start.width==2 && map.start.height==2 && map.layers.size()==4 && map.images.ids==std::array<int,2>{2,-1},"Retail blank Map301 geometry/chip owners changed");
    Chips chips;chips[0]=fieldChipAttributes(Bytes::load(root/"capk.dat"),2);
    require(chips[0].size()==256 && chips[0][0].a==0x1000800f && chips[0][0].b==0,"Retail Map301 chip0 authority changed");
    for(unsigned i=0;i<map.layers.size();++i) {
        const auto& layer=map.layers[i];require(!layer.enabled && !layer.wrapX && !layer.wrapY && layer.tiles.empty() && layer.attributes.empty() && layer.effects.empty(),"Retail Map301 is not the reached empty-plane case");
        const auto cell=fieldCellCollision(map,chips,i,0,0);require(cell.directions==0x1000800f && cell.effects==0,"Retail disabled plane did not resolve real chip0");
    }
    auto a=actor();a[A::x]=a[A::y]=0;a[A::pixelX]=a[A::pixelY]=16;a[A::origin]=0;auto expected=a;expected[A::elapsed]=1;
    FieldActorAnimationState clock{1,0,1,true};fieldActorMotor(a,clock,map,chips,animationTypes());
    require(a.words==expected.words && clock.sequence==1 && clock.phase==1,"Retail blank Map301 idle actor did not progress without a fabricated tile plane");
}
struct ArmCounts {unsigned cells=0,motors=0;};
void replayTransitions(const char* path) {
    std::ifstream in(path);std::string line;
    require(bool(std::getline(in,line)) && line=="SERAPH_LAYER_TRANSITION_ARM_V1","Invalid ARM layer transition fixture");
    require(bool(std::getline(in,line)),"Missing ARM actor types");
    std::istringstream typeRow(line);Bytes types;
    for(int n;typeRow>>n;) {require(n>=0 && n<=255,"Invalid ARM actor type byte");types.data.push_back(std::uint8_t(n));}
    require(types.data.size()==11,"Invalid ARM actor type table");
    Chips chips;chips[0]={{15,0}};
    unsigned rows=0,changes=0;
    while(std::getline(in,line)) {
        std::istringstream row(line);int source=0,wrap=0,tx=0,ty=0,effect=0;
        FieldActorAnimationState clock;
        row>>source>>wrap>>tx>>ty>>effect>>clock.sequence>>clock.phase>>clock.rate;
        require(bool(row) && source>=0 && source<3 && tx>=0 && tx<3 && ty>=0 && ty<3 && effect>0 && effect<19,"Invalid ARM stair geometry");
        FieldTileMap map;map.start.width=map.start.height=3;map.layers.resize(3);
        for(auto& layer:map.layers) {layer.enabled=true;layer.tiles.assign(9,0);}
        auto& from=map.layers[source];from.wrapX=wrap!=0;from.effects.assign(9,0);from.effects[ty*3+tx]=std::uint8_t(effect);
        A a,expected;
        for(auto& w:a.words)row>>w;
        std::uint32_t packed=0;bool active=false;row>>packed>>active;
        for(auto& w:expected.words)row>>w;
        int seq=0;float phase=0,rate=0;row>>seq>>phase>>rate;
        std::string tail;require(bool(row) && !(row>>tail),"Invalid ARM layer transition row");
        const auto destination=fieldActorDestination(a,map,chips);
        const auto actual=unsigned(destination.x)|(unsigned(destination.y)<<8)|(unsigned(destination.layer)<<20);
        require(actual==packed,"Saved movement destination layer differs from ARM");
        changes+=a[A::layer]!=expected[A::layer];
        require(fieldActorMotor(a,clock,map,chips,types)==active && a.words==expected.words &&
                clock.sequence==seq && clock.phase==phase && clock.rate==rate,"Layer transition motor or animation clock differs from ARM");
        ++rows;
    }
    require(rows==24 && changes==4,"Incomplete ARM layer transition fixture");
    std::cout<<rows<<" ARM stair ticks and "<<changes<<" exact layer changes passed\n";
}
ArmCounts replayArm(const std::filesystem::path& file) {
    std::ifstream in(file);std::string line;std::getline(in,line);require(line=="SERAPH_DISABLED_LAYER_ARM_V1","Invalid disabled-layer ARM fixture");
    const auto bytes=[&]{std::getline(in,line);std::istringstream row(line);int n;Bytes b;while(row>>n) {require(n>=0 && n<=255,"Invalid ARM fixture byte");b.data.push_back(std::uint8_t(n));}return b;};
    const auto constants=bytes(),types=bytes();require(constants.data.size()==256 && types.data.size()==11,"Disabled-layer ARM setup changed");
    ArmCounts counts;unsigned record=0;
    while(std::getline(in,line)) {
        ++record;try {
            std::istringstream row(line);char kind=0;row>>kind;
            if(kind=='C') {
                int width,height,layer,x,y,tilePointerMode,effectEnabled,storedTile,effectId,expectedChip,expectedLayer;
                FieldChip chip0,chip1;std::uint32_t expectedDirections,expectedEffects;
                row>>width>>height>>layer>>x>>y>>tilePointerMode>>effectEnabled>>storedTile>>chip0.a>>chip0.b>>chip1.a>>chip1.b>>effectId>>expectedChip>>expectedDirections>>expectedEffects>>expectedLayer;
                require(bool(row),"Truncated disabled cell ARM row");std::string tail;require(!(row>>tail),"Unexpected disabled cell ARM row suffix");
                require(width>0 && height>0 && layer>=0 && layer<3 && x>=0 && x<width && y>=0 && y<height && (tilePointerMode==0 || tilePointerMode==1) && (effectEnabled==0 || effectEnabled==1),"Disabled cell ARM setup outside intended scope");
                FieldTileMap map;map.start.width=width;map.start.height=height;map.layers.resize(3);auto& plane=map.layers[unsigned(layer)];
                if(tilePointerMode) plane.tiles.assign(std::size_t(width)*height,std::uint16_t(storedTile));
                if(effectEnabled) plane.effects.assign(std::size_t(width)*height,std::uint8_t(effectId));
                Chips chips;chips[0]={chip0,chip1};const auto cell=fieldCellCollision(map,chips,unsigned(layer),x,y);
                require(expectedChip==0 && cell.directions==expectedDirections && cell.effects==expectedEffects,"Disabled cell lookup differs from original ARM");
                auto a=actor();a[A::layer]=layer;a[A::x]=x;a[A::y]=y;a[A::pixelX]=x*32+16;a[A::pixelY]=y*32+16;
                a[A::origin]=x|(y<<8)|(layer<<20);const auto before=a;FieldActorAnimationState clock{7,2.25f,0.5f,true};const auto beforeClock=clock;
                if(expectedLayer!=layer) {
                    map.retainLegacyLayerBoundary=true;
                    rejects([&]{fieldActorMotor(a,clock,map,chips,types);},"Legacy layer stop did not reproduce");
                    require(a.words==before.words && sameClock(clock,beforeClock),"Legacy layer stop partially mutated native owner");
                    map.retainLegacyLayerBoundary=false;
                }
                auto wanted=a;wanted[A::elapsed]=1;wanted[A::layer]=expectedLayer;
                fieldActorMotor(a,clock,map,chips,types);
                require(a.words==wanted.words && clock.phase==2.75f,"Disabled ARM cell changed idle motor layer/state");
                ++counts.cells;
            } else if(kind=='M') {
                int width,height,layer,effectEnabled,effectId,command,enabled,active,sequence;FieldChip chip0;
                A a,expected;FieldActorAnimationState clock;float expectedPhase,expectedRate;std::uint32_t destinationPacked;
                row>>width>>height>>layer>>effectEnabled>>effectId>>chip0.a>>chip0.b>>command>>enabled>>clock.phase>>clock.rate;
                for(auto& word:a.words) row>>word;row>>destinationPacked>>active;for(auto& word:expected.words) row>>word;row>>sequence>>expectedPhase>>expectedRate;
                require(bool(row),"Truncated disabled motor ARM row");std::string tail;require(!(row>>tail),"Unexpected disabled motor ARM row suffix");
                require(width>0 && height>0 && layer>=0 && layer<3 && (effectEnabled==0 || effectEnabled==1) && (enabled==0 || enabled==1),"Disabled motor ARM setup outside intended scope");
                FieldTileMap map;map.start.width=width;map.start.height=height;map.layers.resize(3);
                if(effectEnabled) map.layers[unsigned(layer)].effects.assign(std::size_t(width)*height,std::uint8_t(effectId));
                Chips chips;chips[0]={chip0};clock.enabled=enabled!=0;clock.sequence=2;
                if(command>=0) fieldActorKeyboardCommand(a,clock,command,constants,types);
                const auto destination=fieldActorDestination(a,map,chips);const auto packed=std::uint32_t(destination.x)|(std::uint32_t(destination.y)<<8)|(std::uint32_t(destination.layer)<<20);
                const bool running=fieldActorMotor(a,clock,map,chips,types);
                require(packed==destinationPacked && running==(active!=0) && a.words==expected.words && clock.sequence==sequence && clock.phase==expectedPhase && clock.rate==expectedRate && clock.enabled==(enabled!=0),"Complete disabled-layer actor/controller chain differs from original ARM");++counts.motors;
            } else throw std::runtime_error("Unknown disabled-layer ARM record kind");
        } catch(const std::exception& e) {throw std::runtime_error("disabled-layer ARM record "+std::to_string(record)+": "+e.what());}
    }
    require(counts.cells==120 && counts.motors==96,"Disabled-layer ARM inventory changed");return counts;
}
}
int main(int argc,char** argv) {
    if(argc==3 && std::string(argv[1])=="--transitions") {
        try {replayTransitions(argv[2]);return 0;}
        catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
    }
    unsigned groups=0,failures=0;ArmCounts arm;
    const std::pair<const char*,void(*)()> tests[]{{"disabled tile fallback",disabledTileFallback},{"disabled effects precedence",disabledEffectsOverride},{"idle actor and clock",idleMotorAndClock},{"walk and saved destination",walkingMotorAndDestination},{"retained terrain guards",retainedUnsupportedGuards},{"chip0 pass flags",disabledMapPass}};
    for(const auto& test:tests) try{test.second();++groups;}catch(const std::exception& e){++failures;std::cout<<"FAIL "<<test.first<<": "<<e.what()<<'\n';}
    try{require(argc==3,"Expected retail root and frozen disabled-layer ARM fixture");retailMap301(argv[1]);++groups;}catch(const std::exception& e){++failures;std::cout<<"FAIL retail Map301: "<<e.what()<<'\n';}
    try{require(argc==3,"Expected retail root and frozen disabled-layer ARM fixture");arm=replayArm(argv[2]);}catch(const std::exception& e){++failures;std::cout<<"FAIL ARM comparisons: "<<e.what()<<'\n';}
    std::cout<<groups<<" disabled-layer grouped tests, "<<arm.cells<<" ARM cell comparisons, "<<arm.motors<<" complete ARM motor chains, "<<failures<<" failures\n";return failures?1:0;
}
