#include "field_resources.h"
#include "field_walk.h"
#include "field_effect.h"
#include "effect_image_cache.h"
#include <mutex>
#include <algorithm>

namespace seraph {
void FieldResources::loadSystemNumberImage() {
    auto image=loader_("sysimg",1,0);
    palette.controllers.disposeImage(2);systemNumberImage_=std::move(image);
    palette.controllers.loadImage(2,systemNumberImage_->pixels.width>0,0);
}
int FieldResources::acquireEffectImage(const std::filesystem::path& root,int bank,int entry,int variant,std::array<unsigned,2> minimumCanvas) {
    if(bank<0 || bank>254 || entry<0 || entry>65535 || variant<0 || variant>255)
        throw Unsupported("Effect texture key outside original packed range");
    const auto key=(unsigned(bank+1)<<24)|unsigned(entry)|(unsigned(variant)<<16);
    int slot=-1;
    for(int i=referenceRange_[0];i<=referenceRange_[1];++i) {
        auto& t=effectTextures_[i];if(t.references && t.key==key) {++t.references;palette.controllers.setReferences(i,int(t.references));return i;}
        if(slot<0 && !t.references) slot=i;
    }
    if(slot<0) return -1;
    const EffectImageKey imageKey{bank,entry,variant};
    const auto read=[&]{return loadEffectImage(root,imageKey,minimumCanvas);};
#if defined(__3DS__) || defined(__SWITCH__) || defined(__vita__)
    // Console exports are fixed during play. Bound extra memory on handhelds.
    static EffectImageCache cache(2*1024*1024);
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock(mutex);
    auto image=cache.get(root,imageKey,minimumCanvas,read);
#else
    auto image=read();
#endif
    auto& t=effectTextures_[slot];t.key=key;t.references=1;t.image=std::move(image);
    palette.controllers.disposeImage(slot);palette.controllers.loadImage(slot,true,1);return slot;
}
int FieldResources::acquireCharacterEffectImage(int id) {
    if(id<0 || id>0x7fff) throw Unsupported("Effect character image outside original reference keys");
    const auto key=0x5000000U|unsigned(id);
    int slot=-1;
    for(int i=referenceRange_[0];i<=referenceRange_[1];++i) {
        auto& t=effectTextures_[i];if(t.references && t.key==key) {++t.references;palette.controllers.setReferences(i,int(t.references));return i;}
        if(slot<0 && !t.references) slot=i;
    }
    if(slot<0) return -1;
    auto image=loader_(id<0x200?"mon":"fldchr",id<0x200?id:id-0x200,0);
    auto& t=effectTextures_[slot];t.key=key;t.references=1;
    const bool valid=image.pixels.width>0 && image.pixels.height>0;if(valid)t.image=std::move(image);else t.image.reset();
    palette.controllers.disposeImage(slot);palette.controllers.loadImage(slot,valid,1);return slot;
}
void FieldResources::releaseEffectImage(int slot) {
    auto& t=effectTextures_.at(slot);if(!t.references) throw std::runtime_error("Effect texture release without reference");
    if(--t.references) palette.controllers.setReferences(slot,int(t.references));
    else {palette.controllers.releaseTexture(slot);t={};}
}
const FieldImage* FieldResources::effectImage(int slot) const {const auto& t=effectTextures_.at(slot);return t.image?&*t.image:nullptr;}
unsigned FieldResources::effectReferenceCount(int slot) const {return effectTextures_.at(slot).references;}

bool FieldResources::loadBattleBackgroundImage(int image,int variant,bool script) {
    if(image<0 || variant<0) throw Unsupported("Battle background key outside original owner");
    // ReadResourceImageForICP disposes texture and palette work before loading.
    palette.controllers.disposeImage(12);battleBackground_.reset();battleBackgroundKey_={-1,-1};
    battleBackgroundFromScript_=script;
    auto asset=loader_("btlbg",image,variant);const bool valid=asset.pixels.width>0 && asset.pixels.height>0;
    battleBackgroundOpaque_=valid;
    for(std::size_t i=3;i<asset.pixels.rgba.size()&&battleBackgroundOpaque_;i+=4)
        battleBackgroundOpaque_=asset.pixels.rgba[i]==255;
    if(valid) {battleBackground_=std::move(asset);battleBackgroundKey_={image,variant};}
    palette.controllers.loadImage(12,valid,0);return valid;
}
bool FieldResources::loadBattleCharacterImage(unsigned actorSlot,int image,int variant) {
    if(actorSlot>=battleCharacters_.size() || image<0 || variant<0) throw Unsupported("Battle character texture/key outside original owner");
    const auto texture=14+int(actorSlot);palette.controllers.resetEvent(texture);palette.controllers.disposeImage(texture);
    battleCharacters_[actorSlot].reset();
    auto asset=loader_("fldchr",image,variant);const bool valid=asset.pixels.width>0 && asset.pixels.height>0;
    if(valid) battleCharacters_[actorSlot]=std::move(asset);
    palette.controllers.loadImage(texture,valid,0);return valid;
}
void FieldResources::loadBattleEnemyImage(unsigned slot,unsigned controller,int image,int variant) {
    if(slot<5 || slot>=13 || controller>1 || image<0 || variant<0) throw Unsupported("Enemy image key/controller outside original owner");
    const auto texture=int(slot*2+9+controller);auto& owner=battleEnemies_[(slot-5)*2+controller];
    palette.controllers.disposeImage(texture);owner.reset();
    auto asset=loader_(image<512?"mon":"fldchr",image<512?image:image-512,variant);
    const bool valid=asset.pixels.width>0 && asset.pixels.height>0;if(valid) owner=std::move(asset);
    palette.controllers.loadImage(texture,valid,0);
}
void FieldResources::initBattleTextureWork(int first,int last) {
    first=std::max(0,first);last=std::min(511,last);referenceRange_={first,last};
    for(int i=first;i<=last;++i) {
        palette.controllers.releaseTexture(i);effectTextures_[i]={};
        if(i==12) {battleBackground_.reset();battleBackgroundKey_={-1,-1};}
        if(i>=14 && i<27) battleCharacters_[std::size_t(i-14)].reset();
        if(i>=19 && i<35) battleEnemies_[std::size_t(i-19)].reset();
        if(i>=44 && i<108) characters_[std::size_t(i-44)].asset.reset();
        else if(i>=108 && i<110) chips_[std::size_t(i-108)].reset();
        else if(i==110) miniMap_.reset();
        else if(i>=111 && i<127) resourceImages_[std::size_t(i-111)].asset.reset();
    }
}
void FieldResources::disposeBattleImages() {
    for(int i=12;i<512;++i) {
        const auto references=palette.controllers.texture(i).references;
        palette.controllers.resetEvent(i);palette.controllers.disposeImage(i);
        // MtxTexture::Release drops its manager attachment/pixels, retaining
        // reference key/count. Later effect finalizers skip FreeReferenceWork
        // for this detached texture. InitReferenceWork owns the eventual reset.
        palette.controllers.setReferences(i,references);effectTextures_[i].image.reset();
        if(i==12) battleBackground_.reset();
        if(i>=14 && i<27) battleCharacters_[std::size_t(i-14)].reset();
        if(i>=19 && i<35) battleEnemies_[std::size_t(i-19)].reset();
        if(i>=44 && i<108) characters_[std::size_t(i-44)].asset.reset();
        else if(i>=108 && i<110) chips_[std::size_t(i-108)].reset();
        else if(i==110) miniMap_.reset();
        else if(i>=111 && i<127) resourceImages_[std::size_t(i-111)].asset.reset();
    }
}
void FieldResources::disposeFieldSceneImages() {
    palette.controllers.disposeImage(43);
    for(unsigned i=0;i<2;++i) {
        palette.controllers.disposeImage(108+int(i));chips_[i].reset();
        palette.targets.mapChips[i]=-1;chipPalettes_[i]=0;opaqueChips_[i].reset();
    }
    disposeCharacterImages();disposeResourceImages();
    palette.controllers.disposeImage(110);miniMap_.reset();
}
void FieldResources::loadMiniMap(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,const Bytes& c) {
    const int width=map.start.width,height=map.start.height;
    if(width<=0 || height<=0 || width>32767 || height>32767) throw Unsupported("Invalid minimap dimensions");
    const auto pow2=[](int v){int n=1;while(n<v) n*=2;return n;};
    FieldMiniMapImage next;next.width=width;next.height=height;
    next.pixels.width=pow2(width);next.pixels.height=pow2(height);
    next.pixels.rgba.resize(std::size_t(next.pixels.width)*next.pixels.height*4);
    if(!map.layers.empty()) {next.wrapX=map.layers[0].wrapX;next.wrapY=map.layers[0].wrapY;}
    for(int y=0;y<next.pixels.height;++y) for(int x=0;x<next.pixels.width;++x) {
        unsigned tile=0;
        if(!map.layers.empty() && map.layers[0].enabled) tile=map.layers[0].tiles.at(std::size_t(x%width+(y%height)*width));
        const auto group=tile>>8,index=tile&255;
        if(group>=chips.size() || index>=chips[group].size()) throw Unsupported("Minimap chip outside loaded attributes");
        const auto color=c.u8(0xb8+(chips[group][index].a>>28));
        if(color>=c.u8(0xab)) throw Unsupported("Minimap color outside original palette");
        const auto output=(std::size_t(y)*next.pixels.width+x)*4;
        for(unsigned channel=0;channel<3;++channel) next.pixels.rgba[output+channel]=c.u8(0xac+color*3+channel);
        next.pixels.rgba[output+3]=color?255:0;
    }
    miniMap_=std::move(next);
    palette.controllers.replaceTexture(110,true,palette.controllers.texture(110).references);
}
namespace {
std::size_t slot(int value,std::size_t count) {
    if(value<0 || std::size_t(value)>=count) throw Unsupported("Field resource slot outside original array");
    return std::size_t(value);
}
}
void FieldResources::releaseCharacterImage(int actor) {
    auto& a=palette.targets.actors[slot(actor,64)];if(a.imageInfo==-1) return;
    const auto index=slot(a.imageInfo,64);auto& info=characters_[index];
    if(info.owners<=0) throw std::runtime_error("Field image ownership underflow");
    if(--info.owners==0) {info={};palette.controllers.disposeImage(int(index)+44);}
    a.imageInfo=-1;
}
void FieldResources::disposeCharacterImages() {
    // Dispose all 64 texture slots once, including unused/stale slots. This is
    // a registry invalidation, not 64 independent shared-owner decrements.
    for(int i=0;i<64;++i) {
        palette.controllers.disposeImage(44+i);
        characters_[std::size_t(i)]={};
        palette.targets.actors[std::size_t(i)].imageInfo=-1;
    }
}
void FieldResources::setCharacterImage(int actor,int image,int variant) {
    auto& a=palette.targets.actors[slot(actor,64)];
    if(image<0 || variant<0) throw Unsupported("Negative field character image key");
    for(std::size_t i=0;i<characters_.size();++i) {
        auto& info=characters_[i];if(info.image!=image || info.palette!=variant) continue;
        if(a.imageInfo==int(i)) return;
        ++info.owners;releaseCharacterImage(actor);a.imageInfo=int(i);return;
    }
    // Decode before mutating native ownership so a missing/corrupt asset leaves
    // an explicit resumable boundary instead of committing a half-loaded scene.
    auto asset=loader_("fldchr",image,variant);
    releaseCharacterImage(actor);
    const auto found=std::find_if(characters_.begin(),characters_.end(),[](const FieldCharacterImage& i){return i.image==-1;});
    if(found==characters_.end()) throw Unsupported("Original field character image registry exhausted");
    const auto index=std::size_t(found-characters_.begin());
    const bool valid=asset.pixels.width>0 && asset.pixels.height>0;
    *found={image,variant,1,valid?std::optional<FieldImage>(std::move(asset)):std::nullopt};a.imageInfo=int(index);
    palette.controllers.loadImage(int(index)+44,valid,0); // Manager ref-work count is separate from owners.
}
void FieldResources::setChipImage(int index,int image,int variant) {
    const auto i=slot(index,2);
    if(palette.targets.mapChips[i]==image && chipPalettes_[i]==variant) return;
    if(image==-1) {palette.targets.mapChips[i]=-1;return;} // Original keeps the unused texture allocated.
    auto asset=loader_("mc",image,variant);
    auto& opaque=opaqueChips_[i];
    opaque.reset();
    const auto& pixels=asset.pixels;
    for(unsigned j=0;j<opaque.size();++j){
        const int x=int(j%16)*32,y=int(j/16)*32;
        if(x+32>pixels.width||y+32>pixels.height)continue;
        bool solid=true;
        for(int row=0;row<32&&solid;++row)
            for(int col=0;col<32&&solid;++col)
                solid=pixels.rgba[(std::size_t(y+row)*pixels.width+x+col)*4+3]==255;
        opaque.set(j,solid);
    }
    // LoadChipImage uses MtxTexture directly: loading does not reset PaletteCtrl.
    chips_[i]=std::move(asset);palette.targets.mapChips[i]=image;chipPalettes_[i]=variant;
    palette.controllers.replaceTexture(108+index,true,0);
}
int FieldResources::loadResourceImage(int image,int variant) {
    for(std::size_t i=0;i<resourceImages_.size();++i) {
        auto& r=resourceImages_[i];
        if(r.owners>0 && r.image==image && r.palette==variant) {++r.owners;return int(i);}
    }
    for(std::size_t i=0;i<resourceImages_.size();++i) if(resourceImages_[i].owners==0) {
        auto asset=loader_("feimg",image,variant);
        resourceImages_[i]={image,variant,1,std::move(asset)};
        palette.controllers.loadImage(111+int(i),true,0);return int(i);
    }
    return -1;
}
void FieldResources::disposeResourceImages() {
    for(std::size_t i=0;i<resourceImages_.size();++i) {
        auto& r=resourceImages_[i];if(r.owners<=0) continue;
        palette.controllers.disposeImage(111+int(i));r.owners=0;r.asset.reset();
        // Original retains the image/palette keys; zero references make them reusable.
    }
}
FieldResources startingFieldResources(const std::filesystem::path& images,const Bytes& map,
    const std::vector<FieldEvent>& local,const Bytes& constants,const ScenarioStart& scenario,const StartingData& data) {
    const auto info=fieldMapImages(map);
    if(info.farEnabled || info.backgroundAnimationEnabled) throw Unsupported("Startup far/background animation resource ownership is not implemented");
    for(const auto& e:local) if(e.header[7]==0) throw Unsupported("Startup NPC image/appearance ownership is not implemented");
    FieldResources result([images](const std::string& prefix,int id,int variant){return loadFieldImage(images,prefix,id,variant);});
    // Fresh GameClass::init -> BattleClass::init resets texture reference work
    // 35..512. Field initialization has no effect images; map0 has no NPCs.
    for(int i=0;i<2;++i) result.setChipImage(i,info.ids[std::size_t(i)],info.palettes[std::size_t(i)]);
    result.palette.targets.actors[0]={constants.u8(11),-1,true}; // InitChara + InitPlayer.
    const auto party=scenarioInitialParty(scenario,data.characters.size());
    const auto& group=party.groups.at(party.active);
    const auto member=std::find_if(group.begin(),group.end(),[](int id){return id!=-1;});
    if(member!=group.end()) {
        const auto& appearance=data.characters.at(std::size_t(*member)).rawAppearance;
        result.setCharacterImage(0,appearance[0],appearance[1]);
    }
    // ARM LoadMap at 0x3b232c uses mask7; decompiled bool true loses bits1/2.
    fieldPaletteChange(result.palette.controllers,result.palette.targets,0,{0,0,0,255},0,1,0,7);
    return result;
}
}
