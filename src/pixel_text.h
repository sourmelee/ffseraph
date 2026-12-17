#pragma once
// Pixel-font text on every frontend (owner rule: pixel art, fonts included,
// scales only by whole numbers with nearest neighbour). PixelMplus12 is a
// 12 px bitmap design: text is drawn with 12 px glyphs, each font pixel
// becoming an n x n block of device pixels, where n is the whole number
// closest to the size a screen asks for.
#include <algorithm>
#include <cmath>

namespace seraph {
inline constexpr int pixelFontPixels=12;
// Device pixels per font pixel for text asked at `size` logical pixels when
// one logical pixel spans `deviceScale` device pixels.
inline int pixelGlyphScale(double size,double deviceScale) {
    if(!(size>0)||!(deviceScale>0))return 1;
    return std::max(1,int(std::lround(size*deviceScale/pixelFontPixels)));
}
// The em size to request from a vector renderer (GDI+) so the glyphs come out
// at exactly pixelGlyphScale device pixels per font pixel.
inline double pixelFontEm(double size,double deviceScale) {
    const double scale=deviceScale>0?deviceScale:1;
    return double(pixelFontPixels*pixelGlyphScale(size,scale))/scale;
}
}
