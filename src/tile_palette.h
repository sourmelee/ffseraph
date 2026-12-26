#pragma once
#include "field_palette.h"
#include <algorithm>

namespace seraph {
// White tint, full opacity and no fog. Build once per tinted chip sheet
// in a flat layer. Alpha has no additive term in the field renderer.
struct TilePalette {
    std::uint8_t channel[4][256];
    explicit TilePalette(const PaletteColor& color) {
        for(int k=0;k<4;++k)
            for(int i=0;i<256;++i)
                channel[k][i]=std::uint8_t(std::clamp(i*color.multiply[k]+(k==3?0.f:255*color.add[k]),0.f,255.f));
    }
    void blend(std::uint8_t* dst,const std::uint8_t* src) const {
        const unsigned a=channel[3][src[3]];
        if(!a)return;
        for(int k=0;k<3;++k){
            const auto ink=channel[k][src[k]];
            dst[k]=a==255?ink:std::uint8_t((ink*a+dst[k]*(255-a)+127)/255);
        }
    }
};
}
