#include "field_view.h"
#include "field_actors.h"
#include "field_runtime.h"
#include <algorithm>

namespace seraph {
void FieldViewServices::useLegacyMapFlags(bool enabled) {
    if(legacyMapFlags&&!enabled&&map) {
        if(legacyCameraClamp)map->clampCamera=*legacyCameraClamp;
        legacyCameraClamp.reset();
        map->scriptCameraClampChanged=false;
        if(map->scriptReferenceFlagsChanged&&mapReferences&&*mapReferences)
            (*mapReferences)->flags={map->optionDc31,map->optionDc30};
    }
    legacyMapFlags=enabled;
}
void fieldFarScroll(std::array<int,12>& work,int sequences,unsigned factor,
    const std::array<int,2>& cells,const std::array<int,2>& base,const std::array<int,2>& previous) {
    if(sequences<=1) return;
    if(sequences>3 || factor>255) throw Unsupported("Far scroll outside original controller capacity");
    const auto wrap=[](std::int64_t v) {const auto bits=std::uint32_t(v);return bits<=0x7fffffffU?int(bits):int(std::int64_t(bits)-0x100000000LL);};
    auto next=work;
    for(unsigned axis=0;axis<2;++axis) {
        if(cells[axis]<=0) throw Unsupported("Far scroll requires map dimensions");
        const auto size=wrap(std::int64_t(cells[axis])*32);
        auto delta=wrap(std::int64_t(base[axis])-previous[axis]);
        const auto magnitude=delta<0?wrap(-std::int64_t(delta)):delta;
        if(wrap(std::int64_t(size)-32)<magnitude)
            delta=previous[axis]<0?wrap(std::int64_t(base[axis])-wrap(std::int64_t(size)+previous[axis])):
                wrap(std::int64_t(wrap(std::int64_t(size)+base[axis]))-previous[axis]);
        next[axis]=wrap(std::int64_t(delta)+work[axis]);
    }
    int scale=wrap(std::int64_t(sequences)*factor);
    for(int i=1;i<sequences;++i) {
        scale/=2;
        for(unsigned axis=0;axis<2;++axis) {
            const auto period=wrap(std::int64_t(scale)*work[4+axis]*(axis?2:1));
            const auto remainder=period?std::int64_t(next[axis])%std::int64_t(period):next[axis];
            next[std::size_t(6+i+axis*3)]=int(remainder);
        }
    }
    work=next;
}
bool FieldViewServices::apply(const FieldService& request) {
    const auto& a=request.arguments;
    if(request.opcode==0x42) {
        if(!currentMode || !nextMode) return false;
        *nextMode=*currentMode!=1;return true; // Deferred until after ModeMain.
    }
    if(request.opcode==0x1b) {
        if(!actors || !lookActorSlot) return false;
        // GetCharaOfEventID scans literal IDs, including indirect -1.
        const auto found=std::find_if(actors->slots().begin(),actors->slots().end(),
            [&](const FieldActor& actor){return actor[FieldActor::id]==a.at(0);});
        if(found!=actors->slots().end()) *lookActorSlot=(*found)[FieldActor::slot];
        return true; // The original missing-ID path returns without changes.
    }
    if(request.opcode==0x43) {
        if(!selectionWork || !constants) return false;
        if(a.at(1)!=0) throw Unsupported("Timed oblique changes require frame and wait ownership");
        const int minimum=constants->u8(0x9a),maximum=constants->u8(0x9b);
        const auto target=std::uint32_t(std::min<int>(std::max<int>(a.at(0),minimum),maximum));
        // SetOblique then IsObliqueActive: elapsed0 < duration0 is false,
        // including packets whose wait byte is nonzero.
        auto& work=*selectionWork;work[13]=work[12];work[14]=target;
        work[15]=0;work[16]=0;work[12]=target;return true;
    }
    if(request.opcode==0x2f) {
        if(!map) return false;
        fieldFillMapRect(*map,unsigned(a.at(0)),unsigned(a.at(1)),a.at(2),a.at(3),a.at(4),a.at(5));
        return true;
    }
    if(request.opcode==0x64) {
        if(!map) return false;
        const auto selectors=std::uint32_t(a.at(0))&0x3ffU;
        // MoveScript case 100 (libjniproxy_c.c 126746): selector bit i takes DAT_00419524[i] =
        // {4,0x10,0x40,0x20,0x800,0x100,0x200,0x80,0x1000,0x2000} from the value into FC+0xdc28.
        // Bits 1..3 rewrite layer records and bit 7 changes the camera clamp.
        if(selectors&~0x371U) throw Unsupported(fieldMapFlagsLegacyBoundary);
        if((selectors&0x231U)&&retainLegacyOverheadBoundary) {
            legacyOverheadBoundaryEncountered=true;
            throw Unsupported(fieldMapFlagsLegacyBoundary);
        }
        FieldMapReferences* references=nullptr;
        if((selectors&0x30U)&&mapReferences) {
            if(!*mapReferences)throw Unsupported("Map options require the live map reference owner");
            references=&**mapReferences;
        }
        if(selectors&0x30U) {
            map->scriptReferenceFlagsChanged=true;
            legacyMapFlagsEncountered|=legacyMapFlags;
        }
        if(selectors&1U) {
            const auto value=std::uint32_t(a.at(1))&4U;
            map->scriptFlags=(map->scriptFlags&~4U)|value;
            map->overhead=value!=0;
            map->scriptOverheadChanged=true;
        }
        if(selectors&0x10U) { // 0x800: FC+0xdc31 and GetReferenceMap type 1, index 0.
            const auto value=std::uint32_t(a.at(1))&0x800U;
            map->scriptFlags=(map->scriptFlags&~0x800U)|value;
            map->optionDc31=value!=0;
            if(references&&!legacyMapFlags)references->flags[0]=map->optionDc31;
        }
        if(selectors&0x20U) { // 0x100: FC+0xdc30, Teleport and GetReferenceMap type 1, index 1.
            const auto value=std::uint32_t(a.at(1))&0x100U;
            map->scriptFlags=(map->scriptFlags&~0x100U)|value;
            map->optionDc30=value!=0;
            if(references)references->flags[legacyMapFlags?0:1]=map->optionDc30;
            if(legacyMapFlags) {
                if(!legacyCameraClamp)legacyCameraClamp=map->clampCamera;
                map->clampCamera=map->optionDc30;
                map->scriptCameraClampChanged=true;
            }
        }
        if(selectors&0x40U) {
            const auto value=std::uint32_t(a.at(1))&0x200U;
            map->scriptFlags=(map->scriptFlags&~0x200U)|value;
            map->optionDc33=value!=0;
        }
        if(selectors&0x100U) {
            const auto value=std::uint32_t(a.at(1))&0x1000U;
            map->scriptFlags=(map->scriptFlags&~0x1000U)|value;
            map->optionDc34=value!=0;
        }
        if(selectors&0x200U)map->scriptFlags=(map->scriptFlags&~0x2000U)|(std::uint32_t(a.at(1))&0x2000U);
        return true;
    }
    return false;
}
}
