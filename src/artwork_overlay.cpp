#include "artwork_overlay.h"
#include <fstream>
#include <regex>

namespace seraph {
namespace {
thread_local const ArtworkOverlay* current=nullptr;
const std::regex eligibleArtwork("(fldchr|mc|feimg|mon|btlbg|sysimg|efcimg)[0-9]+(_[0-9]+)+\\.png");
}
std::set<std::filesystem::path> excludedArtwork(const std::filesystem::path& options) {
    std::ifstream input(options);
    std::string line;
    if(!std::getline(input,line)||line!="FFSERAPH_ARTWORK_OPTIONS 1")throw std::runtime_error("Invalid artwork preferences");
    std::set<std::filesystem::path> out;
    while(std::getline(input,line))if(line.rfind("skip ",0)==0&&std::regex_match(line.substr(5),eligibleArtwork))out.emplace(line.substr(5));
    return out;
}
ArtworkOverlay::ArtworkOverlay(const std::filesystem::path& directory,const std::set<std::filesystem::path>& excluded) {
    for(const auto& file:std::filesystem::directory_iterator(directory)) {
        const auto path=file.path();
        if(!std::filesystem::is_regular_file(file.symlink_status())||excluded.count(path.filename())||
            !std::regex_match(path.filename().string(),eligibleArtwork))continue;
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
