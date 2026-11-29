#pragma once
#include "field_effect.h"

namespace seraph {
// Original 0xb4-byte evaluated state; untouched padding/history is preserved.
struct EffectKeyState {
    std::array<std::uint8_t,180> bytes{};
    float real(std::size_t) const;
    int integer(std::size_t) const;
    int half(std::size_t) const;
    void real(std::size_t,float);
    void integer(std::size_t,int);
};
struct EffectObjectView {
    float x=0,y=0,width=32,height=48;
    // MtxObjCtrl +0x1c / +0x20: the point MtxEfcData::CalcAnchorPosition reads for base / target
    // anchors (ARM-verified). The MovePos callers store their destination there; x / y are the drawn
    // position (+0x28 / +0x2c) that bound effect layers write. Unset: both are the same point.
    std::optional<std::array<float,2>> origin;
};
struct EffectView {
    int width=640,height=384;
    std::optional<EffectObjectView> base,target;
    std::array<float,2> baseStart{},targetStart{};
    bool nested=false;
    // Required only when a layer uses polar offsets. Never approximate original sine.
    const std::array<float,721>* sine=nullptr;
};
std::array<float,721> effectSineTable(const Bytes& originalLibrary);
void evaluateEffect(const EffectData&,std::vector<EffectKeyState>&,int frame,const EffectView&,const std::function<void(std::size_t,const EffectKeyState&)>& afterLayer={});
struct EffectDrawControl {
    int width=640,height=384,flip=0,variant=-1;
    std::uint32_t color=0xffffffff;
    std::array<float,3> position{};
    bool nested=false,matrix=true;
    bool nestedDraw=false; // Explicit battle owner; existing field draw boundary stays intact.
    std::vector<bool> bound;
};
// Typed graphics call stream. Numbers retain float32 results or exact integer args.
struct EffectDrawOp {std::string name;std::vector<double> args;int layer=-1;}; // Resource provenance, not a graphics-call argument.
std::vector<EffectDrawOp> effectDrawOps(const EffectData&,const std::vector<EffectKeyState>&,const EffectDrawControl&);
// MtxGraphics3D::Flip, in column order. CalcFlipMatrix leaves unknown values at identity.
std::array<double,4> effectGraphicsFlip(int);
}
