#include "battle_enemy.h"
#include "battle_actors.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace seraph {
namespace {
std::uint32_t floatWord(float value) {std::uint32_t bits;std::memcpy(&bits,&value,4);return bits;}
int centre(int position,float size) {
    const float value=float(position)+size*0.5f;
    if(!std::isfinite(value) || double(value)<INT32_MIN || double(value)>INT32_MAX)
        throw Unsupported("Enemy centre outside original signed conversion range");
    return int(value); // Original SCVTF/FADD/FCVTZS: float32, toward zero.
}
void initializeController(BattlePlayerModel& model,BattleImageView a,unsigned bank) {
    const auto oldMode=model.mode18;const auto oldBox=model.box;
    model={};model.mode18=oldMode;model.box=oldBox;
    const unsigned base=0x650+bank*0xf0;
    // MtxAnmCtrl::Initialize's exact stores. Rect/flag18/unrelated bytes survive.
    for(const auto off:{0x28,0x48,0x50,0x58,0xa0,0xa8,0xc0,0xb8,0xd0,0xc8,0xe0,0xd8,0xe8}) a.put64(base+off,0);
    a.put32(base+0x30,0);a.put16(base+0x1e,1);a.put8(base+0x20,1);a.put32(base+0x1a,0x101);
    a.put64(base+0x70,0x3f800000);a.put64(base+0x68,0x3f8000003f800000ULL);a.put8(base+0x34,0);
    a.put64(base+0x60,0xffffffff00000000ULL);a.put64(base+0x78,0x3f8000003f800000ULL);
    a.put64(base+0x80,0x3f800000);a.put64(base+0x88,0xffffffff00000000ULL);
    a.put64(base+0xad,0);a.put64(base+0x90,0x3f800000bf800000ULL);a.put32(base+0x98,0);
    model.calls.push_back("MtxAnmCtrl.Initialize");
}
void copyController(BattlePlayerModel& destination,const BattlePlayerModel& source) {
    destination.data=source.data;destination.textures=source.textures;
    destination.clock=source.clock;destination.visible=true;destination.singleImage=source.singleImage;
    destination.sharedSizes=source.sharedSizes;destination.box=source.box;
    destination.animationPriority=source.animationPriority;destination.objectPriority=source.objectPriority;
    destination.visible=source.visible;destination.presentation.color=source.presentation.color;
    // CopyAnimeData preserves destination flag18, allocates an independent
    // image binding list and shares immutable animation parent data.
    destination.calls.push_back("MtxAnmCtrl.CopyAnimeData");
}
}
void copyBattleEnemyController(BattlePlayerModel& destination,const BattlePlayerModel& source){copyController(destination,source);}
bool setBattleMagicFloatStatus(BattleImageView a) {
    if((a.u32(0x98)&1U) || (a.u8(0x95)&32U))return false;
    a.put32(0xb4,a.u32(0xb4)|0x2000U);return true;
}
void setBattleEnemyModel(BattleEnemyModelWork& work,BattleImageView a,int image,int palette,
    bool alternate,FieldEffects& effects,FieldResources& resources,const BattleAnimationLoader& load,const BattlePlayerModel* currentObject) {
    const int current=a.i32(0x830);
    if(current<0 || current>1) throw Unsupported("Enemy controller index outside the original two owners");
    const auto bank=unsigned(alternate?1-current:current);const auto slot=a.i32(4);
    if(slot<5 || slot>=13) throw Unsupported("Enemy model requires an original enemy actor slot");
    const auto handle=a.u64(0x648);
    if(!handle || handle>effects.objects.size() || std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(handle-1))==effects.objectPool.used.end())
        throw Unsupported("Enemy model requires its scene-owned object");
    resources.loadBattleEnemyImage(unsigned(slot),bank,image,palette);
    a.put32(0x20,image);a.put32(0x24,palette);auto& model=work.controllers[bank];
    initializeController(model,a,bank);const unsigned base=0x650+bank*0xf0;
    if(a.u8(0x628)) {
        if(a.i32(0x1c)<0 || !load) throw Unsupported("Animated enemy requires original battle animation");
        model.data=load(unsigned(a.i32(0x1c)));if(!model.data) throw Unsupported("Enemy animation has no native owner");
        model.singleImage=false;model.sharedSizes=true;model.textures.assign(model.data->imageReferences.size(),-1);
        model.box={32,48};a.put8(base+0x20,0);
        a.put32(base+0x30,model.textures.size());a.put32(base+0xa8,model.data->sequences.size());
        a.put32(base+0xac,model.data->frames.size());a.put32(base+0xb0,model.textures.size());
        // Original address aliases are normalized to zero. Native parsed owners
        // and independent image lists above replace the ARM pointer graph.
        model.calls.push_back("MtxAnmCtrl.SetAnimeData");
    } else {
        const auto& asset=resources.battleEnemies()[(unsigned(slot)-5)*2+bank];
        if(!asset || !asset->logicalSize) throw Unsupported("Static enemy requires original texture logical dimensions");
        model.box={float((*asset->logicalSize)[0]),float((*asset->logicalSize)[1])};
        a.put8(base+0x34,1);a.put64(base+0x38,0);
        model.textures.resize(1,-1);
    }
    a.put8(0x834,0);a.put32(0x838,UINT32_MAX);model.mode18=false;a.put8(base+0x18,0);
    a.put32(base+0x40,floatWord(model.box[0]));a.put32(base+0x44,floatWord(model.box[1]));
    auto& object=effects.objects[std::size_t(handle-1)];object.width=model.box[0];object.height=model.box[1];
    if(!model.textures.empty()) model.textures[0]=slot*2+9+int(bank);
    a.put32(base+0x30,model.textures.size());model.calls.push_back("MtxAnmCtrl.SetImageList");
    model.objectPriority=model.animationPriority=1;a.put32(base+0x98,1);
    if(alternate){
        if(!currentObject)throw Unsupported("Enemy alternate controller requires current object color/visibility transfer");
        model.visible=currentObject->visible;model.presentation.color=currentObject->presentation.color;
        a.put8(base+0x1e,currentObject->visible);a.put32(base+0x60,currentObject->presentation.color);
    }
}
void setBattleEnemy(BattleEnemyObject& record,BattleEnemyModelWork& work,BattlePlayerModel& objectModel,
    BattleState& battle,unsigned slot,int id,int x,int y,int flags,
    BattlePersistentState& game,FieldEffects& effects,FieldResources& resources,const BattleAnimationLoader& load,
    const BattleEnemyTimedStatus& timedStatus) {
    if(slot<5 || slot>=13) throw Unsupported("Enemy initialization outside original eight actors");
    auto a=battle.actor(slot);initBattleActor(a);a.put8(0,1);
    const auto object=effects.objectPool.allocate();if(object<0) throw Unsupported("SetBtlEnemyParam original object-pool exhaustion");
    record={object,int(slot),id,{x,y},flags,true,true,false,false};
    a.put64(0x648,std::uint64_t(object)+1);a.put32(0x10,id);a.put32(0x14,1);a.put32(0x18,id);
    a.put32(0x63c,x);a.put32(0x640,y);
    const auto found=game.monsters.find(id);if(found==game.monsters.end()) throw Unsupported("SetBtlEnemyParam original NULL monster definition");
    const auto& monster=found->second;const auto m=monster.view();setBattleEnemyNumbers(a,monster,id,game.random);
    const auto image=(flags&2)?66:m.i16(0x46),palette=(flags&2)?0:m.i8(0x48);
    if(flags&2) a.put32(0xb8,a.u32(0xb8)|0x10000);
    if(m.i8(0x49)>0) a.put8(0x628,1);
    initializeController(work.controllers[0],a,0);initializeController(work.controllers[1],a,1);a.put32(0x830,0);
    setBattleEnemyModel(work,a,image,palette,false,effects,resources,load);
    copyController(objectModel,work.controllers[0]);
    a.put32(0x63c,centre(x,objectModel.box[0]));a.put32(0x640,centre(y,objectModel.box[1]));
    if(flags&1) {
        a.put32(0x30,0);a.put32(0xbc,a.u32(0xbc)|0x4000000);a.put32(0xb4,a.u32(0xb4)|128);
        if(a.u8(0x628)) {objectModel.clock.sequence=9;objectModel.clock.phase=0;objectModel.calls.push_back("MtxAnmCtrl.SetAnimeID(9)");}
        else objectModel.visible=false;
    } else battle.view().put32(0x7e00,battle.view().u32(0x7e00)+1);
    setBattleEquipmentParam(a,nullptr,game,{m.i16(0x4a),m.i16(0x4c)});
    for(unsigned hand=0;hand<2;++hand) {
        const auto itemId=a.i32(0x164+4*hand);const auto type=game.items.at(itemId).view().u8(0x10);
        battle.view().put64(0x8198+8*hand,type>=1 && type<=15?std::uint64_t(itemId)+1:0);
    }
    objectModel.calls.push_back("SetBtlEquipParam");
    for(unsigned bit=0;bit<18;++bit) if((a.u32(0x9c)>>bit)&1) {
        if(!bit)setBattleMagicFloatStatus(a);
        else if(!timedStatus||!timedStatus(slot,bit,10))
            throw Unsupported(std::string(battleEnemyStatusLegacyPrefix)+std::to_string(bit)+",10)");
    }
    record.complete=true;
}
}
