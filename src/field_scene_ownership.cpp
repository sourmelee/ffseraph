#include "field_scene_ownership.h"
#include "battle_startup.h"
#include <cstring>

namespace seraph {
namespace {
int signedWord(std::uint32_t value) {std::int32_t result;std::memcpy(&result,&value,sizeof result);return result;}
std::unique_ptr<BattleMenuButton> fieldButton(int id,std::string text,std::array<int,4> rect) {
    auto button=std::make_unique<BattleMenuButton>();
    button->style=3;button->id=id;button->image=-1;button->text=std::move(text);button->rect=rect;
    button->active=false;button->visible=false;button->alpha=200;
    return button;
}
}
void FieldScenePrimitive::initialize() {
    // MtxPrimitive::Init clears counts and releases all four optional buffers
    // before allocating positions and texture coordinates for attribute bit0.
    kind=attributes=capacity=0;counts={};vertices.reset();normals.reset();uv.reset();colors.reset();
    kind=4;attributes=1;capacity=0xccc;color={1,1,1,1};
    vertices=std::unique_ptr<float[]>(new float[std::size_t(capacity)*3]);
    uv=std::unique_ptr<float[]>(new float[std::size_t(capacity)*2]);
}
void initFieldSceneOwnership(FieldSceneOwnership& owner,BattleAllocationTags& tags,
    const FieldSceneInitServices& services) {
    if(owner.initialized || owner.mainWidget || owner.slidePad || owner.system20 ||
       owner.system443 || owner.secondaryWidget || owner.primitives)
        throw Unsupported("FieldSceneInit requires released field presentation owners");
    if(!services.systemMessage || !services.stringWidth)
        throw Unsupported("FieldSceneInit requires original system messages and string width");
    if(tags.count>=tags.previous.size())
        throw Unsupported("FieldSceneInit allocation-category stack exceeds sixteen cells");
    owner.mainWidget=std::make_unique<BattleMenuWidget>();owner.fbd8=FieldSceneOwnership::mainWidgetHandle;
    owner.phases.push_back("MainWidget.Initialize");
    owner.slidePad=std::make_unique<FieldSceneSlidePad>();owner.fbe0=FieldSceneOwnership::slidePadHandle;
    owner.mainWidget->items.push_back(owner.fbe0);owner.phases.push_back("SlidePad.AddItem");
    const int width=services.stringWidth(services.systemMessage(0x20));
    const auto text20=services.systemMessage(0x20);
    const int x=width<85?436:signedWord(516U-std::uint32_t(width));
    const int buttonWidth=width<85?96:signedWord(std::uint32_t(width)+16U);
    owner.system20=fieldButton(3,text20,{x,6,buttonWidth,40});owner.fbf0=FieldSceneOwnership::system20Handle;
    owner.mainWidget->items.push_back(owner.fbf0);owner.phases.push_back("SystemMessage32.AddItem");
    owner.system443=fieldButton(2,services.systemMessage(443),{540,6,96,40});owner.fbe8=FieldSceneOwnership::system443Handle;
    owner.mainWidget->items.push_back(owner.fbe8);owner.phases.push_back("SystemMessage443.AddItem");
    owner.fc10=5;owner.fbf8=1;owner.phases.push_back("fc10.fbf8");
    owner.secondaryWidget=std::make_unique<BattleMenuWidget>();owner.fc00=FieldSceneOwnership::secondaryWidgetHandle;
    owner.phases.push_back("SecondaryWidget.Initialize");
    tags.set(8);owner.phases.push_back("MemoryListType8");
    owner.primitives=std::make_unique<std::array<FieldScenePrimitive,8>>();
    owner.dbb0=FieldSceneOwnership::primitivesHandle;owner.primitiveAllocationCategory=tags.current;
    for(unsigned i=0;i<owner.primitives->size();++i) {
        (*owner.primitives)[i].initialize();owner.phases.push_back("Primitive"+std::to_string(i)+".Init");
    }
    owner.scalar60=0;owner.fbd0=0;owner.scalar48=0;owner.scalar40=0;owner.scalar58=0;owner.scalar50=0;
    owner.phases.push_back("ScalarWork");
    tags.restore();owner.phases.push_back("MemoryListType.Restore");
    owner.initialized=true;
}
}
