#pragma once
#include "app_graphics_menu.h"
#include "image_assets.h"
#include <map>
#include <set>
#include <string>

namespace seraph {
// A display-only frame scope. The runtime continues to own Android texture
// keys, palette controllers, rectangles and decoded source images.
//
// The overlay lists the Mobile textures of a folder and decodes each one the
// first time a frame draws it, so small devices only hold what is on screen.
class ArtworkOverlay {
public:
    explicit ArtworkOverlay(const std::filesystem::path& directory,const std::set<std::filesystem::path>& excluded={});
    // The Mobile texture for image when its category is in mask and its size
    // matches; otherwise the Android pixels.
    const ImagePixels& pixels(const FieldImage&,MobileCategoryMask mask=allMobileCategories) const;
    bool empty() const {return files_.empty();}
    std::size_t size() const {return files_.size();}
    // Categories that have at least one texture here.
    MobileCategoryMask categories() const {return categories_;}
    // Called between frames: forget decoded textures beyond budget bytes,
    // least recently drawn first. References from earlier frames end here.
    void trim(std::size_t budget) const;
    std::size_t decodedBytes() const {return decodedBytes_;}
private:
    struct Entry {ImagePixels pixels;std::uint64_t used=0;bool failed=false;};
    std::map<std::string,std::filesystem::path> files_;
    MobileCategoryMask categories_=0;
    mutable std::map<std::string,Entry> images_;
    mutable std::uint64_t clock_=0;
    mutable std::size_t decodedBytes_=0;
};
class ArtworkFrame {
public:
    explicit ArtworkFrame(const ArtworkOverlay*,MobileCategoryMask mask=allMobileCategories);
    ~ArtworkFrame();
    ArtworkFrame(const ArtworkFrame&)=delete;
    ArtworkFrame& operator=(const ArtworkFrame&)=delete;
private:
    const ArtworkOverlay* previous_;
    MobileCategoryMask previousMask_;
};
const ImagePixels& artworkPixels(const FieldImage&);
bool artworkActive();
// Decoded Mobile textures a device keeps between frames.
std::size_t artworkCacheBudget();
std::set<std::filesystem::path> excludedArtwork(const std::filesystem::path& options);
// A file name the overlay reads (fldchr12_3.png, mon5_0.png ...).
bool eligibleMobileTexture(const std::string& name);
}
