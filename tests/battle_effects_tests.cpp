#include "battle_effects.h"
#include "battle_main.h"
#include "effect_sine_table.h"
#include <iostream>
#include <cstring>
using namespace seraph;
namespace {
void require(bool v,const char* text) {if(!v) throw std::runtime_error(text);}
void put(Bytes& b,unsigned p,std::uint32_t n) {if(b.data.size()<p+4) b.data.resize(p+4);for(unsigned i=0;i<4;++i) b.data[p+i]=std::uint8_t(n>>(i*8));}
void real(Bytes& b,unsigned p,float f) {std::uint32_t n;std::memcpy(&n,&f,4);put(b,p,n);}
void boundLifetime() {
    FieldEffects f({},{});FieldResources resources({});BattleState b;std::array<BattlePlayerModel,13> models;BattleEffects effects;
    const int object=f.objectPool.allocate();f.objects[object]={100,200,32,48};b.actor(0).put8(0,1);b.actor(0).put64(0x648,object+1);
    auto d=std::make_shared<EffectData>();d->duration=2;
    EffectLayer event;event.category=1;event.tracks.resize(4);event.tracks[1].keys={{0,0,0}};event.tracks[3].keys={{0,1,0},{2,0,1}};
    d->sections[22].data={9,0};put(d->sections[20],0,0);put(d->sections[20],4,0xff000000);put(d->sections[20],8,0);put(d->sections[20],12,0xff0000ff);
    EffectLayer layer;layer.type=3;layer.bank=0;layer.entry=0;layer.tracks.resize(3);
    for(auto& t:layer.tracks) t.keys={{0,0,0}};
    put(d->sections[8],0,1);put(d->sections[8],4,3U<<16);put(d->sections[8],8,5);real(d->sections[8],12,2);
    d->sections[13].data={1,1,1,1};real(d->sections[14],0,10);real(d->sections[14],4,20);real(d->sections[14],8,99);
    d->layers={event,layer};const int id=f.playPrepared(d,object,-1,0,1,{});effects.bindings[id]={};
    require(battleMainEffectsPlaying(f),"Allocated active effect must block before its first evaluation");
    unsigned sounds=0;effects.exec(f,resources,b,models,[&](int n){require(n==9,"Effect sound value");++sounds;});
    require(f.controllers[id].elapsed==1 && models[0].placement.current==std::array<float,3>{110,220,0} && models[0].presentation.position==models[0].placement.current,"Evaluate before increment; anchor/offset and forced zero Z");
    require(models[0].visible && models[0].clock.sequence==3 && models[0].clock.phase==5 && sounds==1 && battleMainEffectsPlaying(f),"Object animation and one exact-key sound");
    f.controllers[id].notCheckPlaying=true;require(!battleMainEffectsPlaying(f),"Flag3c bit0 is excluded from blocking query");f.controllers[id].notCheckPlaying=false;
    f.controllers[id].releaseProtected=true;require(!battleMainEffectsPlaying(f),"Protected byte1c excluded from blocking query");f.controllers[id].releaseProtected=false;
    effects.exec(f,resources,b,models,[&](int){++sounds;});
    require(effects.released==1 && effects.executed==2 && sounds==1 && f.active.empty() && f.controllerPool.used.empty() && !battleMainEffectsPlaying(f),"Completion removes controller on duration tick without a repeated sound");
    require(f.objectPool.used==std::vector<int>{object} && b.actor(0).u64(0x648)==std::uint64_t(object)+1 && models[0].clock.phase==7 && models[0].placement.current==std::array<float,3>{120,240,0},"Finalize preserves borrowed actor and last evaluated key state");
    float alpha;const auto n=b.view().u32(0xe0);std::memcpy(&alpha,&n,4);require(alpha==.5f,"Original event flash interpolation");
}
void imageReferences(const std::filesystem::path& root) {
    FieldResources r({});r.initBattleTextureWork(35,511);
    const auto a=r.acquireEffectImage(root,0,2,0),b=r.acquireEffectImage(root,0,2,0);
    require(a==35 && b==35 && r.effectReferenceCount(35)==2 && r.palette.controllers.texture(35).references==2,"Original first-free ascending slot and shared packed-key reference count");
    r.releaseEffectImage(a);require(r.effectImage(35) && r.palette.controllers.texture(35).valid,"Shared image released too early");
    r.releaseEffectImage(b);require(!r.effectImage(35) && !r.effectReferenceCount(35) && !r.palette.controllers.texture(35).valid,"Last reference must release image and texture");
    require(r.acquireEffectImage(root,0,2,0)==35,"Freed original texture slot not reused");
}
void fusedActorClock() {
    FieldEffects f({},{});FieldResources r({});BattleState b;std::array<BattlePlayerModel,13> m;BattleEffects e;
    const int object=f.objectPool.allocate();b.actor(0).put8(0,1);b.actor(0).put64(0x648,object+1);
    auto d=std::make_shared<EffectData>();d->duration=10;
    EffectLayer layer;layer.type=3;layer.bank=0;layer.entry=0;layer.tracks.resize(3);
    for(auto& t:layer.tracks) t.keys={{0,0,0}};
    put(d->sections[8],0,1);put(d->sections[8],4,3U<<16);put(d->sections[8],8,0xffff);real(d->sections[8],12,1.f/3.f);
    d->sections[13].data={0,0,0,0};d->sections[14].data.resize(12);d->layers={layer};
    const int id=f.playPrepared(d,object,-1,0,1,{});e.bindings[id]={};f.controllers[id].elapsed=3;
    e.exec(f,r,b,m,{});
    std::uint32_t bits;std::memcpy(&bits,&m[0].clock.phase,4);
    require(bits==0x33000000U,"Bound actor clock must fuse float(1/3)*3-1; separately rounded arithmetic returns zero");
}
void damageNumbers(const std::filesystem::path& root) {
    FieldResources r([&](const std::string& name,int id,int p){return loadFieldImage(root,name,id,p);});r.loadSystemNumberImage();
    FieldEffects f({},{});f.sine=&originalEffectSineTable;BattleState b;BattlePersistentState game;std::array<BattlePlayerModel,13> models;BattleEffects effects;
    const int object=f.objectPool.allocate();f.objects[object]={400,80,32,48};auto a=b.actor(0);a.put64(0x648,object+1);a.put32(0xbc,0x19);a.put32(0xc8,std::uint32_t(-8));
    const int id=effects.damageNumber(root,f,r,b,game,models,0,true);auto& c=f.controllers[id];c.notCheckPlaying=true;
    const auto& binding=effects.bindings.at(id);
    require(c.duration==30 && c.baseStart==std::array<float,2>{400,80} && f.animationPool.used.size()==5 && binding.ownedReferences.empty(),"Retail number duration, anchor and five borrowed-image animations");
    require(binding.numberRects[1].visible && binding.numberRects[1].x==128 && binding.numberRects[1].y==0 && binding.numberRects[1].offset==32 && !binding.numberRects[2].visible,"Original single digit crop/offset and remaining hidden cells");
    ImagePixels out{640,384,std::vector<std::uint8_t>(640*384*4)};
    for(unsigned tick=0;tick<30;++tick) {
        effects.exec(f,r,b,models,[](int){});
        if(tick<29) {const auto before=b.words;effects.draw(id,out,f,r);require(before==b.words,"Number drawing changed gameplay");}
    }
    require(effects.released==1 && effects.executed==30 && effects.bindings.empty() && f.active.empty() && f.animationPool.used.empty() && f.objectPool.used==std::vector<int>{object},"Number completion must release all five controllers and preserve borrowed object");
    require(r.systemNumberImage() && r.palette.controllers.texture(2).valid && r.effectReferenceCount(35)==0,"Number release must preserve the startup image and avoid temporary texture references");
}
}
int main(int argc,char** argv) {try {if(argc!=2) throw std::runtime_error("Expected retail assets");boundLifetime();fusedActorClock();imageReferences(argv[1]);damageNumbers(argv[1]);std::cout<<"4 grouped effect ownership/evaluation contracts, 0 failures\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
