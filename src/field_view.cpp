#include "field_view.h"
#include "field_actors.h"
#include "field_runtime.h"
#include <algorithm>

namespace seraph {
bool FieldViewServices::apply(const FieldService& request) const {
    const auto& a=request.arguments;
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
        const auto target=std::uint32_t(std::min(std::max(a.at(0),minimum),maximum));
        // SetOblique then IsObliqueActive: elapsed0 < duration0 is false,
        // including packets whose wait byte is nonzero.
        auto& work=*selectionWork;work[13]=work[12];work[14]=target;
        work[15]=0;work[16]=0;work[12]=target;return true;
    }
    if(request.opcode==0x64) {
        if(!map) return false;
        const auto selectors=std::uint32_t(a.at(0))&0x3ffU;
        if(selectors&~0x40U) throw Unsupported("Map flag selection requires unsupported field owners");
        if(selectors&0x40U) {
            const auto value=std::uint32_t(a.at(1))&0x200U;
            map->scriptFlags=(map->scriptFlags&~0x200U)|value;
            map->optionDc33=value!=0;
        }
        return true;
    }
    return false;
}
}
