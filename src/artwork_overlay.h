#pragma once
#include "image_assets.h"
#include <map>
#include <set>

namespace seraph {
// A display-only frame scope. The runtime continues to own Android texture
// keys, palette controllers, rectangles and decoded source images.
class ArtworkOverlay {
public:
    explicit ArtworkOverlay(const std::filesystem::path& directory,const std::set<std::filesystem::path>& excluded={});
    const ImagePixels& pixels(const FieldImage&) const;
    bool empty() const {return images_.empty();}
private:
    std::map<std::filesystem::path,ImagePixels> images_;
};
class ArtworkFrame {
public:
    explicit ArtworkFrame(const ArtworkOverlay*);
    ~ArtworkFrame();
    ArtworkFrame(const ArtworkFrame&)=delete;
    ArtworkFrame& operator=(const ArtworkFrame&)=delete;
private:
    const ArtworkOverlay* previous_;
};
const ImagePixels& artworkPixels(const FieldImage&);
bool artworkActive();
std::set<std::filesystem::path> excludedArtwork(const std::filesystem::path& options);
}
