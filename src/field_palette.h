#pragma once
#include "seraph.h"
#include <bitset>

namespace seraph {
struct PaletteColor {
    int blend=0x2100;
    std::array<float,4> multiply{1,1,1,1},add{0,0,0,1};
};
struct PaletteController {
    std::uint32_t flags=0;
    std::int32_t elapsed=0,duration=0,loops=0;
    bool reverse=false;
    int eventMode=0,eventLoops=0; // Original+4/+18; shares elapsed/duration/reverse with change work.
    bool staticAttackFlash=false; // Adapter tag for the one verified fixed event profile.
    PaletteColor target;
};
struct PaletteTexture {
    bool valid=false;
    int references=0; // Texture-manager references, not field character owners.
    PaletteColor color;
};
// Owns SetPaletteChange/Sync and the fixed verified static-attack event profile.
// Other active PaletteExec profiles remain explicit implementation boundaries.
class PaletteControllers {
public:
    const PaletteController& controller(int id) const;
    const PaletteTexture& texture(int id) const;
    // Explicit resource lifecycle. No asset is considered loaded by default.
    void disposeImage(int id);
    void loadImage(int id,bool valid,int references);
    void replaceTexture(int id,bool valid,int references); // Direct MtxTexture path: preserves controller work.
    void setReferences(int id,int references);
    void releaseTexture(int id); // MtxTexture::Release + reference work; preserves PaletteCtrl.
    void resetWork(int id);
    void resetEvent(int id); // ResetPaletteEvent: preserves flag/change loop/color words.
    void setOriginal(int id);
    void setChange(int id,int mode,const std::array<std::uint8_t,4>& rgba,
        std::int32_t duration,std::int32_t loops,bool forward);
    void setStaticAttackFlash(int id); // Original mode2,white multiply/add,duration1,no delay.
    bool changing(int id) const;
    std::int32_t time(int id) const;
    void pause(int id);
    void restart(int id);
    void resetChange(int id);
    void sync(); // Original GameClass frame tail, after MainFunc / field pass.
    void exec(); // Original PaletteExec: inactive scan and fixed static-attack profile.
private:
    std::array<PaletteController,512> controllers_{};
    std::array<PaletteTexture,512> textures_{};
};
struct FieldPaletteActor {
    int eventId=-1,imageInfo=-1;
    bool active=false;
};
// This snapshot must come from native field resource ownership. Constructing it
// empty is useful for tests but is not evidence of the retail startup state.
struct FieldPaletteTargets {
    std::array<FieldPaletteActor,64> actors{};
    std::array<int,2> mapChips{-1,-1};
    std::bitset<512> select(int kind,int maskOrEvent,const PaletteControllers&) const;
};
// Select in original ID order, apply to every target, return first selected
// controller even if it has no valid texture. Field wrapper always passes true.
int fieldPaletteChange(PaletteControllers&,const FieldPaletteTargets&,int modeIndex,
    const std::array<std::uint8_t,4>& rgba,int duration,int loops,int kind,int maskOrEvent);
struct FieldPaletteScene { PaletteControllers controllers;FieldPaletteTargets targets; };
}
