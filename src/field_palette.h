#pragma once
#include "seraph.h"
#include <bitset>

namespace seraph {
struct PaletteColor {
    int blend=0x2100;
    std::array<float,4> multiply{1,1,1,1},add{0,0,0,1};
    bool staticDisappearance=false; // Adapter tag for the verified disappearance raster profile.
    bool eventBlend=false; // Native GL_BLEND texture environment for scripted fades.
};
struct PaletteController {
    std::uint32_t flags=0;
    std::int32_t elapsed=0,duration=0,loops=0;
    bool reverse=false;
    int eventMode=0,eventLoops=0; // Original+4/+18; shares elapsed/duration/reverse with change work.
    bool staticAttackFlash=false; // Adapter tag for the one verified fixed event profile.
    bool staticDisappearance=false;
    bool scriptFade=false;
    bool magicRotate=false; // Original target spell event2, duration8, restored by SetStatusPal.
    bool statusRotate=false; // Original timed-status event2, duration6, restored on expiry.
    bool statusColor=false; // Native static status palette; full work enters the fingerprint.
    PaletteColor target;
    PaletteColor eventStart,eventEnd; // Native event work at+40/+64, distinct from change target+1c.
};
struct PaletteTexture {
    bool valid=false;
    int references=0; // Texture-manager references, not field character owners.
    PaletteColor color;
};
// Owns SetPaletteChange/Sync and the verified attack/disappearance event profiles.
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
    void setStaticDisappearance(int id); // Original color0/event1/duration20, no delay.
    void setEnemyReturnFade(int id);
    void setEventFade(int id,std::uint32_t rgba,int strength,int duration,bool reverse,int delay=0);
    void setMagicTargetRotate(int id,std::uint32_t rgba,int delay=0);
    void setScriptTargetFade(int id,std::uint32_t rgba);
    void setStatusFactorRotate(int id,std::uint32_t rgba);
    void setStatusRegenRotate(int id);
    void setStatusSapRotate(int id);
    void setStatusReflectRotate(int id);
    void setStatusStateRotate(int id,std::uint32_t rgba); // State / act events: strength 96 like Reflect, Sap and Regen.
    void setStatusStopColor(int id);
    void setStatusStoneColor(int id);
    void setStatusGradualStoneColor(int id,int count);
    void setStatusAilmentFade(int id,std::uint32_t rgba);
    bool changing(int id) const;
    std::int32_t time(int id) const;
    void pause(int id);
    void restart(int id);
    void resetChange(int id);
    void sync(); // Original GameClass frame tail, after MainFunc / field pass.
    void exec(); // Original PaletteExec: inactive scan and fixed verified profiles.
private:
    // Scene snapshots copy these owners by value. Keep the original 512 slots
    // off the Windows stack as native event start/end color work grows.
    std::vector<PaletteController> controllers_=std::vector<PaletteController>(512);
    std::vector<PaletteTexture> textures_=std::vector<PaletteTexture>(512);
};
struct FieldPaletteActor {
    int eventId=-1,imageInfo=-1;
    bool active=false; // Native actor enabled bit 0x800, independent of visibility 0x400.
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
// FieldClass::UpdatePaletteChange(0, kind, selection) (op 0x28): every selected slot
// 44..511 in ID order, PausePaletteChange while IsPaletteChange, else RestartPaletteChange.
void fieldPaletteUpdate(PaletteControllers&,const FieldPaletteTargets&,int kind,int selection);
struct FieldPaletteScene { PaletteControllers controllers;FieldPaletteTargets targets; };
}
