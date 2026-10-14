#include "field_scene_ownership.h"
#include "battle_startup.h"
#include <iostream>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldSceneInitServices messages(int width) {
    return {[](int id){return id==32?"Menu":"Quick save";},[width](const std::string&){return width;}};
}
void originalOrderAndOwners() {
    FieldSceneOwnership owner;BattleAllocationTags tags;tags.current=6;tags.set(10);
    const auto savedStack=tags.previous;const auto savedCount=tags.count;
    owner.scalar40=1;owner.scalar48=2;owner.scalar50=3;owner.scalar58=4;owner.scalar60=5;owner.fbd0=6;
    std::vector<int> calls;
    const FieldSceneInitServices services{
        [&](int id){
            calls.push_back(id);
            require(owner.mainWidget && owner.slidePad && owner.mainWidget->items.size()==(id==443?2U:1U),"Message service called before its original widget ownership phase");
            require(!owner.secondaryWidget && !owner.primitives && tags.current==10,"Later field owners allocated ahead of system messages");
            return id==32?"Menu":"Quick save";
        },
        [&](const std::string& text){calls.push_back(-1);require(text=="Menu","Width did not use the original first message lookup");return 84;}
    };
    initFieldSceneOwnership(owner,tags,services);
    require(calls==std::vector<int>({32,-1,32,443}),"GetSystemMessage / GetStringWidth source order changed");
    require(owner.initialized && owner.mainWidget && owner.secondaryWidget && owner.slidePad && owner.system20 && owner.system443 && owner.primitives,"FieldSceneInit did not retain its real owners");
    require(owner.mainWidget->items==std::vector<std::uint64_t>({2,3,4}) && owner.secondaryWidget->items.empty(),"Widget insertion order changed");
    require(owner.fbd8==1 && owner.fbe0==2 && owner.fbf0==3 && owner.fbe8==4 && owner.fc00==5 && owner.dbb0==6,"Original field aliases do not resolve to native owners");
    require(owner.slidePad->id==1 && owner.slidePad->rect==std::array<int,4>{0,0,640,384} && owner.slidePad->active && owner.slidePad->visible && owner.slidePad->touch,"Original slide-pad setup changed");
    require(owner.slidePad->workA2==std::array<std::uint8_t,3>{} && owner.slidePad->workA8==0 && owner.slidePad->workB4==0 && owner.slidePad->workB8==1,"Slide-pad constructor scalar work changed");
    require(owner.system20->style==3 && owner.system20->id==3 && owner.system20->image==-1 && owner.system20->text=="Menu" && owner.system20->rect==std::array<int,4>{436,6,96,40},"Original short-label button changed");
    require(owner.system443->style==3 && owner.system443->id==2 && owner.system443->image==-1 && owner.system443->text=="Quick save" && owner.system443->rect==std::array<int,4>{540,6,96,40},"Original second field button changed");
    for(const auto* p:{owner.system20.get(),owner.system443.get()})
        require(!p->active && !p->visible && p->alpha==200 && !p->selected && !p->touch,"Field buttons were enabled before the original field frame");
    require(owner.fc10==5 && owner.fbf8==1 && !owner.scalar60 && !owner.fbd0 && !owner.scalar40 && !owner.scalar48 && !owner.scalar50 && !owner.scalar58,"FieldSceneInit scalar resets differ");
    require(tags.current==10 && tags.count==savedCount && tags.previous[0]==savedStack[0] && tags.previous[savedCount]==10,"Field primitive allocation did not restore its caller's category stack");
    require(owner.primitiveAllocationCategory==8,"Field primitive block allocated under wrong category");
    std::vector<std::string> expected{"MainWidget.Initialize","SlidePad.AddItem","SystemMessage32.AddItem","SystemMessage443.AddItem","fc10.fbf8","SecondaryWidget.Initialize","MemoryListType8"};
    for(int i=0;i<8;++i) expected.push_back("Primitive"+std::to_string(i)+".Init");
    expected.push_back("ScalarWork");expected.push_back("MemoryListType.Restore");
    require(owner.phases==expected,"FieldSceneInit phase order changed");
}
void primitiveAllocations() {
    FieldSceneOwnership owner;BattleAllocationTags tags;initFieldSceneOwnership(owner,tags,messages(120));
    for(auto& p:*owner.primitives) {
        require(p.kind==4 && p.attributes==1 && p.capacity==3276 && p.counts==std::array<int,4>{},"Field primitive declaration/counts differ");
        require(p.vertices && p.uv && !p.normals && !p.colors && p.color==std::array<float,4>{1,1,1,1},"Primitive Init(4,1,0xccc) buffer ownership differs");
        p.vertices[3276*3-1]=17;p.uv[3276*2-1]=29;
    }
    for(unsigned i=0;i<8;++i) for(unsigned j=i+1;j<8;++j)
        require((*owner.primitives)[i].vertices.get()!=(*owner.primitives)[j].vertices.get() && (*owner.primitives)[i].uv.get()!=(*owner.primitives)[j].uv.get(),"Field primitive buffers share ownership");
    auto& p=(*owner.primitives)[3];p.normals=std::make_unique<float[]>(3);p.colors=std::make_unique<std::uint32_t[]>(1);p.counts={3,4,5,6};p.color={2,3,4,5};p.initialize();
    require(!p.normals && !p.colors && p.vertices && p.uv && p.counts==std::array<int,4>{} && p.color==std::array<float,4>{1,1,1,1},"Primitive reinitialization did not release optional buffers/reset counts");
}
void widthThreshold() {
    for(int width:{0,84,85,120,600}) {
        FieldSceneOwnership owner;BattleAllocationTags tags;initFieldSceneOwnership(owner,tags,messages(width));
        const std::array<int,4> expected=width<85?std::array<int,4>{436,6,96,40}:std::array<int,4>{516-width,6,width+16,40};
        require(owner.system20->rect==expected,"Localized label uses wrong 85-pixel threshold or clipping");
    }
}
void rejectInvalidOwnership() {
    for(int variant=0;variant<8;++variant) {
        FieldSceneOwnership owner;BattleAllocationTags tags;auto services=messages(30);
        switch(variant) {
        case 0:owner.mainWidget=std::make_unique<BattleMenuWidget>();break;
        case 1:owner.slidePad=std::make_unique<FieldSceneSlidePad>();break;
        case 2:owner.system20=std::make_unique<BattleMenuButton>();break;
        case 3:owner.secondaryWidget=std::make_unique<BattleMenuWidget>();break;
        case 4:owner.primitives=std::make_unique<std::array<FieldScenePrimitive,8>>();break;
        case 5:services.systemMessage={};break;
        case 6:services.stringWidth={};break;
        case 7:tags.count=16;break;
        }
        const auto widget=owner.mainWidget.get(),secondary=owner.secondaryWidget.get();
        const auto primitives=owner.primitives.get();const auto count=tags.count;
        bool rejected=false;try {initFieldSceneOwnership(owner,tags,services);}catch(const Unsupported&){rejected=true;}
        require(rejected && owner.phases.empty() && owner.mainWidget.get()==widget && owner.secondaryWidget.get()==secondary && owner.primitives.get()==primitives && tags.count==count && tags.current==1,"Invalid initialization partially destroyed prior field ownership");
    }
    FieldSceneOwnership owner;BattleAllocationTags tags;initFieldSceneOwnership(owner,tags,messages(30));
    auto* widget=owner.mainWidget.get();bool rejected=false;
    try {initFieldSceneOwnership(owner,tags,messages(30));}catch(const Unsupported&){rejected=true;}
    require(rejected && owner.mainWidget.get()==widget && owner.mainWidget->items.size()==3,"Repeated FieldSceneInit silently replaced live ownership");
}
}
int main() {
    try {originalOrderAndOwners();primitiveAllocations();widthThreshold();rejectInvalidOwnership();
        std::cout<<"4 grouped FieldSceneInit ownership contracts, 0 failures; source-derived, not whole ARM execution\n";return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
