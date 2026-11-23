#pragma once
#include "seraph.h"

namespace seraph {
struct ImagePixels {
    int width=0,height=0;
    std::vector<std::uint8_t> rgba;
};
struct FieldImage {
    ImagePixels pixels;
    std::optional<std::array<int,2>> logicalSize;
    std::optional<bool> nearest;
    std::filesystem::path source;
};
// The Android asset root is immutable. When enabled, only PNG files from
// sibling sp_data/ can override the corresponding Android image.
void setMobileGraphics(bool enabled);
bool mobileGraphicsEnabled();
std::filesystem::path selectGraphicFile(const std::filesystem::path& androidRoot,const std::string& stem);
FieldImage reloadPresentationImage(const std::filesystem::path& androidRoot,const FieldImage& original);
ImagePixels decodePng(const Bytes&);
// Pure original ICP unpacking, separated from the platform PNG decoder.
FieldImage decodeIcpPixels(const Bytes& header,const ImagePixels& embedded);
FieldImage decodeFieldImage(const Bytes&);
// Original missing-palette fallback. Converted .png represents the same .dat key;
// a present but corrupt requested file does not fall back to another palette.
// Native character loading may retain an image-info owner for an absent file.
// allowMissing returns empty pixels in that case; corrupt present files still fail.
FieldImage loadFieldImage(const std::filesystem::path&,const std::string& prefix,int image,int palette,bool allowMissing=false);
}
