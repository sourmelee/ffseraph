#include "effect_runtime.h"
#include <algorithm>
#include <iostream>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldEffects effects(int objects=4,int controllers=4,int animations=8) {
    return FieldEffects([](int,int)->std::shared_ptr<const EffectData>{return {};},
        [](int,int){return std::vector<std::array<int,2>>{};},objects,controllers,animations);
}
std::shared_ptr<const EffectData> observed(int id,std::vector<int>& order,const std::function<void()>& check={}) {
    return {new EffectData,[id,&order,check](const EffectData* p){if(check) check();order.push_back(id);delete p;}};
}
void physicalOrderAndBorrowedState() {
    auto e=effects();const int object3=e.objectPool.allocate(),object2=e.objectPool.allocate();
    require(object3==3 && object2==2,"Object allocation fixture");
    e.objects[2].x=42;e.objects[3].x=73;
    for(int i=0;i<3;++i) e.controllerPool.allocate();
    const int a7=e.animationPool.allocate(),a6=e.animationPool.allocate(),unrelated=e.animationPool.allocate();
    require(a7==7 && a6==6 && unrelated==5,"Animation allocation fixture");
    std::reverse(e.particlePool.free.begin(),e.particlePool.free.end());
    std::vector<int> order;bool particleFirst=true,objectsLast=true;
    const auto duringEffect=[&]{
        particleFirst=particleFirst && e.particlePool.free.front()==511;
        objectsLast=objectsLast && e.objects[2].x==42 && e.objects[3].x==73;
    };
    for(int id:{1,2,3}) e.controllers[id].data=observed(id,order,duringEffect);
    e.controllers[1].animations={a7};e.controllers[1].nested={-1};
    e.controllers[3].animations={a6};e.controllers[3].nested={-1};
    e.active={3,1,2}; // Neither active-list nor allocation order is physical order.
    e.records[4].state=7;e.records[4].controller=3;e.present[4]=1;e.actorObject[4]=object3;
    e.view.camera={11,22};e.language=4;
    e.releaseBattleManagers([&](int id){
        require(order==std::vector<int>({1,2,3}) || order==std::vector<int>({1,2,3,102}),"Object finalization must follow all effect finalizers");
        require(e.controllerPool.used.empty() && e.active.empty(),"Effect initialization must precede object finalization");
        order.push_back(100+id);
    });
    require(particleFirst && objectsLast,"Particle/effect/object phase order differs");
    require(order==std::vector<int>({1,2,3,102,103}),"ReleaseEffectWork physical slot order differs");
    require(e.animationPool.used==std::vector<int>({unrelated}) && e.animationPool.free==std::vector<int>({6,7,4,3,2,1,0}),"Animation manager was reset instead of returning actual bindings");
    require(e.controllerPool.free==std::vector<int>({3,2,1,0}) && e.objectPool.free==std::vector<int>({3,2,1,0}),"Initialized manager free-list order differs");
    require(e.records[4].state==7 && e.records[4].controller==3 && e.present[4]==1 && e.actorObject[4]==object3,"Borrowed field record/actor metadata was reset");
    require(e.view.camera==std::array<float,2>{11,22} && e.language==4,"Global effect configuration was reset");
    require(e.objects[2].x==0 && e.objects[3].x==0 && !e.controllers[1].data,"Manager-owned payload survived initialization");
}
void nestedAndSharedOwnership() {
    auto e=effects();for(int i=0;i<3;++i) e.controllerPool.allocate();
    const int a7=e.animationPool.allocate(),a6=e.animationPool.allocate(),a5=e.animationPool.allocate();
    std::vector<int> order;for(int id:{1,2,3}) e.controllers[id].data=observed(id,order);
    e.controllers[1].animations={-1,a6};e.controllers[1].nested={2,-1};
    e.controllers[2].animations={a7};e.controllers[2].nested={-1};
    e.controllers[3].animations={-1,a5,a7};e.controllers[3].nested={1,-1,-1};
    e.active={3};e.releaseBattleManagers();
    require(order==std::vector<int>({2,1,3}),"Nested child release must occur at its parent's layer before physical scan continues");
    require(e.animationPool.used.empty() && e.animationPool.free==std::vector<int>({5,6,7,4,3,2,1,0}),"Shared/already-finalized animation binding was released twice");
    require(e.controllerPool.used.empty() && e.controllerPool.free==std::vector<int>({3,2,1,0}),"Nested child was released twice or lost from initialized pool");
}
void explicitBoundaries() {
    for(int kind=0;kind<6;++kind) {
        auto e=effects();const int id=e.controllerPool.allocate();e.controllers[id].data=std::make_shared<EffectData>();e.active={id};e.objects[0].x=19;
        if(kind==0) e.particlePool.allocate();
        if(kind==1) e.textureReferences.push_back({3,4,0});
        if(kind==2) {e.controllers[id].animations={-1};e.controllers[id].nested={id};}
        if(kind==3) e.controllers[id].animations={0};
        if(kind==4) e.objectPool.free.push_back(0);
        if(kind==5) e.objectPool.allocate();
        const auto controllerFree=e.controllerPool.free,controllerUsed=e.controllerPool.used,particleFree=e.particlePool.free;
        bool rejected=false;try {e.releaseBattleManagers();}catch(const Unsupported&){rejected=true;}
        require(rejected,"Unknown manager ownership was silently discarded");
        require(e.controllerPool.free==controllerFree && e.controllerPool.used==controllerUsed && e.particlePool.free==particleFree && e.controllers[id].data && e.objects[0].x==19,"Unsupported preflight partially released ownership");
    }
}
void emptyAndRepeatedRelease() {
    auto e=effects(0,0,0);e.releaseBattleManagers();e.releaseBattleManagers();
    require(e.objectPool.free.empty() && e.controllerPool.free.empty() && e.animationPool.free.empty() && e.particlePool.free.size()==512,"Empty manager release manufactured slots");
    auto live=effects();live.animationPool.allocate();const auto free=live.animationPool.free,used=live.animationPool.used;
    live.releaseBattleManagers();live.releaseBattleManagers();
    require(live.animationPool.free==free && live.animationPool.used==used,"Repeated release reset unrelated animation ownership");
}
void fieldEndpointRelease() {
    auto e=effects();const int id=e.objectPool.allocate();
    e.objects[id].x=71;e.objects[id].origin=std::array<float,2>{3,4};e.leakedObjects.push_back(id);
    e.releaseFieldManagers();
    require(e.objectPool.used.empty()&&e.leakedObjects.empty()&&e.objects[id].x==0&&!e.objects[id].origin,
        "Field cleanup finalizes and releases a retained endpoint");
    e.releaseFieldManagers();
    const int other=e.objectPool.allocate();e.objects[other].x=39;
    bool rejected=false;try{e.releaseFieldManagers();}catch(const Unsupported&){rejected=true;}
    require(rejected&&e.objectPool.used==std::vector<int>{other}&&e.objects[other].x==39,
        "Field cleanup preserves unowned objects");
    e.leakedObjects={other,other};rejected=false;
    try{e.releaseFieldManagers();}catch(const Unsupported&){rejected=true;}
    require(rejected&&e.objects[other].x==39,"Duplicate endpoint ownership is rejected");
}
}
int main() {
    try {
        physicalOrderAndBorrowedState();nestedAndSharedOwnership();explicitBoundaries();emptyAndRepeatedRelease();fieldEndpointRelease();
        std::cout<<"5 grouped manager release contracts, 0 failures; source-derived ownership, not whole ARM execution\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
