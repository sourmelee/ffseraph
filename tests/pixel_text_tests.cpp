// Pixel-font sizing shared by the SDL and Windows frontends (pixel_text.h).
#include "pixel_text.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace {void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}}

int main(){
    try{
        check(pixelGlyphScale(12,1)==1&&pixelGlyphScale(12,2)==2&&pixelGlyphScale(12,3)==3,"12 px text follows the integer UI scale");
        check(pixelGlyphScale(19,2)==3&&pixelGlyphScale(14,2)==2&&pixelGlyphScale(9,1)==1,"Other sizes take the nearest whole number");
        check(pixelGlyphScale(1,0.5)==1&&pixelGlyphScale(0,2)==1&&pixelGlyphScale(12,0)==1,"Never below one device pixel per font pixel");
        for(const double scale:{0.75,1.0,1.333,2.0,2.4}){
            for(const int size:{9,12,13,16,19,24,26}){
                const double em=pixelFontEm(size,scale);
                const double device=em*scale;
                check(std::abs(device-12*pixelGlyphScale(size,scale))<1e-9,"The GDI+ em size lands on whole device pixels");
                check(std::abs(device/12-std::round(device/12))<1e-9,"Device glyph height is a multiple of 12");
            }
        }
        std::cout<<"pixel_text_tests passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"pixel_text_tests failed: "<<error.what()<<'\n';return 1;}
}
