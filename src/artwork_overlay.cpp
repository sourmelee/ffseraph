#include "artwork_overlay.h"
#include <regex>

namespace seraph {
namespace {
thread_local const ArtworkOverlay* current=nullptr;
}
ArtworkOverlay::ArtworkOverlay(const std::filesystem::path& directory) {
    static const std::regex eligible("(fldchr|mc|feimg|mon|btlbg|sysimg|efcimg)[0-9]+(_[0-9]+)+");
    for(const auto& file:std::filesystem::directory_iterator(directory)) {
        const auto path=file.path();
        if(!std::filesystem::is_regular_file(file.symlink_status())||path.extension()!=".png"||
            !std::regex_match(path.stem().string(),eligible))continue;
        images_.emplace(path.stem(),decodePng(Bytes::load(path)));
    }
}
const ImagePixels& ArtworkOverlay::pixels(const FieldImage& image) const {
    if(!image.source.empty()){
        const auto match=images_.find(image.source.stem());
        if(match!=images_.end()&&match->second.width==image.pixels.width&&match->second.height==image.pixels.height)
            return match->second;
    }
    return image.pixels;
}
ArtworkFrame::ArtworkFrame(const ArtworkOverlay* overlay):previous_(current){current=overlay;}
ArtworkFrame::~ArtworkFrame(){current=previous_;}
const ImagePixels& artworkPixels(const FieldImage& image){return current?current->pixels(image):image.pixels;}
bool artworkActive(){return current!=nullptr;}
}
