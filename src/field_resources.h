#pragma once
#include "field_palette.h"
#include "image_assets.h"
#include <bitset>

namespace seraph {
struct FieldTileMap;
struct FieldChip;
struct FieldMiniMapImage {ImagePixels pixels;int width=0,height=0;bool wrapX=false,wrapY=false;};
struct FieldCharacterImage {int image=-1,palette=0,owners=0;std::optional<FieldImage> asset;};
class FieldResources {
public:
    using Loader=std::function<FieldImage(const std::string&,int,int)>;
    explicit FieldResources(Loader loader):loader_(std::move(loader)) {}
    FieldPaletteScene palette;
    void loadSystemNumberImage(); // Startup sysimg1_0 -> persistent texture2.
    const std::optional<FieldImage>& systemNumberImage() const {return systemNumberImage_;}
    const std::array<FieldCharacterImage,64>& characters() const {return characters_;}
    const std::array<std::optional<FieldImage>,2>& chips() const {return chips_;}
    bool opaqueChip(unsigned sheet,unsigned index) const {return opaqueChips_.at(sheet).test(index);}
    const std::array<FieldCharacterImage,16>& resourceImages() const {return resourceImages_;}
    const std::array<std::optional<FieldImage>,13>& battleCharacters() const {return battleCharacters_;}
    bool loadBattleCharacterImage(unsigned actorSlot,int image,int palette); // Fixed texture14+actorSlot, independent of field registry.
    const std::array<std::optional<FieldImage>,16>& battleEnemies() const {return battleEnemies_;}
    void loadBattleEnemyImage(unsigned actorSlot,unsigned controller,int image,int palette);
    const std::optional<FieldImage>& battleBackground() const {return battleBackground_;}
    bool battleBackgroundOpaque() const {return battleBackground_&&battleBackgroundOpaque_;}
    std::array<int,2> battleBackgroundKey() const {return battleBackgroundKey_;}
    bool loadBattleBackgroundImage(int image,int palette,bool script=false); // InitBtl's (or BSC LOAD_BG's) texture12 load.
    bool battleBackgroundFromScript() const {return battleBackgroundFromScript_;}
    int acquireEffectImage(const std::filesystem::path&,int bank,int entry,int variant,std::array<unsigned,2> minimumCanvas={});
    // EffectPlay btlanm bank 5 image list: reference key 0x5000000 | id, mon{id}_0 below 0x200,
    // otherwise the character image id - 0x200 (LoadCharaImage).
    int acquireCharacterEffectImage(int id);
    void releaseEffectImage(int texture);
    const FieldImage* effectImage(int texture) const;
    unsigned effectReferenceCount(int texture) const;
    int loadResourceImage(int image,int variant);
    void disposeResourceImages();
    // Shared MtxTextureManager range, inclusive/clamped like InitReferenceWork.
    // Field registry keys/bindings remain old-scene metadata until field reload.
    void initBattleTextureWork(int first,int last);
    // EndBattle: ResetPaletteEvent then DisposeImage for12..511. Registry keys,
    // raw reference counts and field actor bindings are not cleared here.
    void disposeBattleImages();
    void disposeFieldSceneImages(); // FieldImageDispose: includes chip cache invalidation.
    std::array<int,2> referenceRange() const {return referenceRange_;}
    void setCharacterImage(int actor,int image,int variant);
    void releaseCharacterImage(int actor);
    // InitInit's character-image phase, after animation/event release. Map-chip
    // textures and other palette slots survive; this is not full scene teardown.
    void disposeCharacterImages();
    void setChipImage(int slot,int image,int variant);
    void loadMiniMap(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,const Bytes&);
    const std::optional<FieldMiniMapImage>& miniMap() const {return miniMap_;}
private:
    Loader loader_;
    std::optional<FieldImage> systemNumberImage_;
    struct EffectTexture {std::uint32_t key=0;unsigned references=0;std::optional<FieldImage> image;};
    std::array<EffectTexture,512> effectTextures_{};
    std::array<int,2> referenceRange_{127,511};
    std::array<FieldCharacterImage,64> characters_{};
    std::array<std::optional<FieldImage>,2> chips_{};
    std::array<int,2> chipPalettes_{};
    std::array<std::bitset<256>,2> opaqueChips_{};
    std::array<FieldCharacterImage,16> resourceImages_{};
    std::array<std::optional<FieldImage>,13> battleCharacters_{};
    std::array<std::optional<FieldImage>,16> battleEnemies_{}; // Two slots per enemy, shared textures19..34.
    std::optional<FieldImage> battleBackground_;
    std::array<int,2> battleBackgroundKey_{-1,-1};
    bool battleBackgroundFromScript_=false;
    bool battleBackgroundOpaque_=false;
    std::optional<FieldMiniMapImage> miniMap_; // Texture110; ReleaseMiniMap is empty in the original.
};
// Fresh startup only. NPC, far background and background-animation resource
// lifecycles remain explicit boundaries; no existing scene is silently reset.
FieldResources startingFieldResources(const std::filesystem::path& images,const Bytes& map,
    const std::vector<FieldEvent>& local,const Bytes& constants,const ScenarioStart&,const StartingData&);
}
