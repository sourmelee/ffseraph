#include "look_ffseraph.h"
#include <algorithm>
#include <exception>

namespace seraph::neutral {
ImagePixels dimensionsHand(const std::filesystem::path& data){
    // Where the game shell cuts it from the interface's first sheet, with its shadow.
    constexpr int x=166,y=118,w=23,h=22;
    ImagePixels hand;
    try{
        const auto sheet=decodePngPortable(Bytes::load(data/"sysimg0_0.png"));
        if(sheet.width<x+w||sheet.height<y+h)return hand;
        hand={w,h,std::vector<std::uint8_t>(std::size_t(w)*h*4)};
        for(int row=0;row<h;++row)
            std::copy_n(sheet.rgba.data()+(std::size_t(y+row)*std::size_t(sheet.width)+x)*4,std::size_t(w)*4,hand.rgba.data()+std::size_t(row)*w*4);
    }catch(const std::exception&){return {};}
    return hand;
}
}
