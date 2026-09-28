#include "field_actors.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
int checks=0,failures=0;
void check(bool ok,const std::string& name,bool quiet=false) {
    ++checks;if(!ok) ++failures;if(!ok || !quiet) std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';
}
template<class F> void rejects(F f,const char* label) {bool yes=false;try {f();} catch(const std::exception&) {yes=true;}check(yes,label);}
FieldImage image(const std::string&,int,int) {return {{1,1,{255,255,255,255}},{},{},{}};}
Bytes byteRow(std::istream& in) {
    std::string line;std::getline(in,line);std::istringstream row(line);Bytes b;int v;
    while(row>>v) {if(v<0 || v>255) throw std::runtime_error("Invalid byte");b.data.push_back(std::uint8_t(v));}return b;
}
void vectors(const std::filesystem::path& path) {
    std::ifstream in(path);std::string line;std::getline(in,line);
    if(line!="SERAPH_ACTOR_ARM_V1") throw std::runtime_error("Invalid actor fixture");
    const auto constants=byteRow(in),types=byteRow(in);unsigned count=0;
    while(std::getline(in,line)) {
        std::istringstream row(line);char kind;unsigned slot;row>>kind>>slot;
        if(kind=='I') {
            A expected;for(auto& v:expected.words) row>>v;
            check(initialFieldActor(constants,slot).words==expected.words,"ARM InitChara slot "+std::to_string(slot),true);
        } else {
            int appear;A before,expected;FieldEvent e{};row>>appear;
            for(auto& v:before.words) row>>v;
            for(auto& b:e.header) {int v;row>>v;b=std::uint8_t(v);}
            for(auto& v:expected.words) row>>v;
            int nrand,bound,nanime,anime;std::uint32_t ctrl84,ctrl88,rate;
            row>>nrand>>bound>>nanime>>anime>>ctrl84>>ctrl88>>rate;
            std::vector<int> draws,animations;std::uint32_t a84=51,a88=52,actualRate=0;
            FieldActorServices services;
            services.command=[&](A& a,int command) {
                fieldAppearanceCommand(a,command,constants,types,[&](unsigned s,int seq,unsigned rate16,bool preservePhase){
                    if(s!=slot) throw std::runtime_error("Wrong controller slot");
                    animations.push_back(seq);float rateFloat=float(rate16)*0.0625f;std::memcpy(&actualRate,&rateFloat,4);
                    if(!preservePhase) a88=0;
                });
            };
            services.random=[&](int n){draws.push_back(n);return expected[A::elapsed];};
            FieldResources resources(image);
            // Prescribed LoadCharaImage seam in the ARM fixture assigns slot7.
            for(int i=0;i<8;++i) resources.setCharacterImage(i,i==7?19:100+i,0);
            FieldActors actors(constants,resources,services);
            for(unsigned i=0;i<64;++i) actors.at(i)[A::id]=1000+int(i);
            actors.at(slot)=before;
            if(kind=='E') {const auto allocated=actors.initialize(e,12);if(allocated!=slot) throw std::runtime_error("Wrong allocation slot");}
            else if(kind=='A') fieldActorAppear(actors.at(slot),services);
            else if(kind=='H') fieldActorHide(actors.at(slot),services);
            else if(kind=='U') actors.update(e,appear!=0);
            else throw std::runtime_error("Unknown actor vector");
            const auto& actual=actors.at(slot);
            const bool ok=actual.words==expected.words && int(draws.size())==nrand &&
                (draws.empty() || draws[0]==bound) && int(animations.size())==nanime &&
                (animations.empty() || animations[0]==anime) && a84==ctrl84 && a88==ctrl88 && actualRate==rate;
            if(!ok) for(unsigned i=0;i<50;++i) if(actual.words[i]!=expected.words[i])
                std::cout<<"word"<<i<<" expected "<<expected.words[i]<<" got "<<actual.words[i]<<'\n';
            check(ok,std::string("ARM actor ")+kind+" row "+std::to_string(count),true);
        }
        if(!row) throw std::runtime_error("Truncated actor row");std::string tail;if(row>>tail) throw std::runtime_error("Actor row suffix");++count;
    }
    check(count==512,"all512 original actor lifecycle vectors replayed");
}
FieldEvent npc() {
    FieldEvent e{};e.header[1]=2;e.header[2]=4;e.header[3]=6;e.header[6]=1;
    e.header[8]=1;e.header[41]=1;e.header[44]=19;e.header[54]=1;e.header[55]=3;e.header[56]=3;e.header[59]=2;
    e.header[9]=1;e.header[10]=1;e.header[12]=50;e.header[13]=1;
    e.header[14]=1;e.header[15]=1;e.header[17]=61;e.header[18]=0;
    return e;
}
void integration(const Bytes& c,const Bytes& types,FieldEvent e,FieldResources& resources,bool retail) {
    unsigned draws=0,animationChanges=0;
    FieldActorServices s;
    s.command=[&](A& a,int cmd){fieldAppearanceCommand(a,cmd,c,types,[&](unsigned,int,unsigned,bool){++animationChanges;});};
    s.random=[&](int bound){++draws;return bound?bound-1:0;};
    FieldActors actors(c,resources,s);actors.at(0)[A::id]=125;actors.at(0)[A::flags]=0xc43;
    auto index=actors.initialize(e,0);check(index==1,"NPC takes first free slot after explicit control actor");
    const auto& a=actors.at(1);const int imageIndex=a[A::image];
    check(a[A::id]==2 && a[A::x]==4 && a[A::y]==6 && a[A::state]==5,"event actor retains original spawn and begins hidden");
    const auto owned=resources.characters()[imageIndex].owners;
    FieldBanks banks(0);actors.update({e},banks);
    check(!(a[A::flags]&0x4000) && draws==0,"false appearance does not consume random draw");
    banks.setFlag(1,50,true);actors.update({e},banks);
    check((a[A::flags]&0x4c00)==0x4c00 && a[A::state]==2 && draws==1 && resources.palette.targets.actors[1].active,
        "appearance enables collision/palette state and consumes exactly one explicit draw");
    actors.update({e},banks);check(draws==1,"unchanged appearance preserves phase and consumes no extra RNG");
    auto snap=actors.collision();
    check(fieldActorAt(snap,{0,4,6})==std::optional<std::size_t>{1},"persistent appeared actor is visible to shared position lookup");
    banks.setFlag(1,61,true);actors.update({e},banks);
    check(!(a[A::flags]&0x4c00) && a[A::state]==5 && resources.characters()[imageIndex].owners==owned,
        "hiding disables occupancy without releasing its shared image");
    check(!fieldActorAt(actors.collision(),{0,4,6}),"hidden actor no longer occupies its cell");
    // Explicit script fixture: keeps the retail event header, substitutes a tiny
    // talk body so appearance + dispatch is tested without acknowledging services.
    e.commands={FieldCommand{100,{0x04,0,0,0,0,9,0,1}},FieldCommand{110,{0x57}}};
    FieldEvent root{};root.header[1]=3;root.header[7]=1;root.header[8]=4;
    root.commands={FieldCommand{120,{0x04,0,0,1,0,61,0,0}},FieldCommand{130,{0x32,0,2}},FieldCommand{140,{0x57}}};
    FieldEventLoop loop({root,e},&actors);FieldSceneServices scene(c);
    loop.tick(banks,{},scene);
    check(scene.paletteState()==&resources.palette,"event loop uses the registry's live image/palette ownership");
    check(a[A::state]==2 && draws==2,"script flag update refreshes actor appearance before its same-pass wait");
    loop.tick(banks,{{0x19,2}},scene);check(!banks.flag(0,9),"bump does not start boot1 NPC talk script");
    loop.tick(banks,{{0x1e,2}},scene);check(banks.flag(0,9),"talk trigger reaches persistent NPC root through the native event loop");
    rejects([&]{FieldEventLoop missing({e});},"character root still requires a persistent actor registry");
    check(animationChanges>0,"appearance selects original animation through explicit controller service");
    if(retail) check(resources.characters()[imageIndex].asset && resources.characters()[imageIndex].image==19,"retail event2 owns decoded image19");
    auto shared=e;shared.header[1]=4;const auto other=actors.initialize(shared,1);
    check(other==2 && actors.at(2)[A::image]==imageIndex && resources.characters()[imageIndex].owners==owned+1,
        "two persistent actors share one decoded image with separate ownership");
    for(unsigned i=0;i<64;++i) actors.at(i)[A::id]=100+int(i);
    check(!actors.initialize(e,0),"full64-slot registry refuses allocation");
}
void synthetic() {
    Bytes c;c.data.resize(256);c.data[11]=125;c.data[0x35]=3;c.data[0x41]=2;c.data[0x44]=7;c.data[0x49]=1;c.data[0x4b]=16;c.data[0x59]=16;
    Bytes types{{0,1,0,1,5,9,13,0,1,2,3}};FieldResources resources(image);
    integration(c,types,npc(),resources,false);
    A a=initialFieldActor(c,0);a[A::state]=4;a[A::flags]=0x4c47;
    int commands=0;FieldActorServices s;
    s.command=[&](A&,int cmd){check(cmd==0x91,"hide issues original hidden command");++commands;};
    fieldActorHide(a,s);
    check((a[A::flags]&0x4c00)==0xc00 && a[A::eventOwner]==-1 && a[A::state]==5 && commands==1,
        "flag4 retains hidden collision bits; event exit clears queue without resetting controller");
    A b=initialFieldActor(c,1);rejects([&]{fieldActorAppear(b,{});},"appearance refuses missing RNG/command service");
    FieldActorServices unavailable;unavailable.command=[&](A& actor,int cmd){fieldAppearanceCommand(actor,cmd,c,types,{});};
    unavailable.random=[](int){return 0;};
    rejects([&]{fieldActorAppear(b,unavailable);},"changed animation refuses an absent controller service");
    check(b.words==initialFieldActor(c,1).words,"failed appearance preserves persistent actor state for retry");
    unsigned draws=0;FieldActorServices ordered;
    ordered.command=[&](A& actor,int cmd){fieldAppearanceCommand(actor,cmd,c,types,[](unsigned,int,unsigned,bool){});};
    ordered.random=[&](int){++draws;return 0;};FieldResources images(image);FieldActors actors(c,images,ordered);
    auto e=npc();actors.initialize(e,0);FieldBanks banks(0);banks.setFlag(1,50,true);
    auto hide=e;hide.header[13]=0;actors.update({e,hide},banks);
    check(actors.at(0)[A::state]==5 && draws==1,"ordered duplicate appearance records apply in file order");
    actors.at(0)[A::action]=2;
    check(!actors.collision()[0].after,"unported moving destination remains explicit rather than guessed");
}
void retail(const std::filesystem::path& root) {
    const auto entries=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
    const auto it=std::find_if(entries.begin(),entries.end(),[](const MapPackEntry& e){return e.mapId==501;});
    if(it==entries.end()) throw std::runtime_error("Missing map501");
    const auto events=fieldEvents(mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(it->pack)+".dat")),*it));
    const auto e=std::find_if(events.begin(),events.end(),[](const FieldEvent& v){return v.id()==2;});
    if(e==events.end()) throw std::runtime_error("Missing event2");
    const auto boot=Bytes::load(root/"boot_data.dat");const auto begin=boot.le32(0x38),end=boot.le32(0x3c);boot.require(begin,end-begin);
    const Bytes types{{boot.data.begin()+begin,boot.data.begin()+end}};
    FieldResources resources([&](const std::string& prefix,int id,int palette){return loadFieldImage(root,prefix,id,palette);});
    integration(Bytes::load(root/"field_constant.dat"),types,*e,resources,true);
}
}
int main(int argc,char** argv) {
    try {if(argc<2 || argc>3) throw std::runtime_error("Expected actor fixture and optional assets");vectors(argv[1]);synthetic();if(argc==3) retail(argv[2]);}
    catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
    std::cout<<checks<<" actor checks, "<<failures<<" failures\n";return failures?1:0;
}
