#include "artwork_overlay.h"
#include "sd_asset_directory.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <regex>
#include <vector>
#ifdef __WIIU__
#include <pthread.h>
#include <system_error>
#endif

namespace seraph {
namespace {
struct Artwork {const ArtworkOverlay* overlay=nullptr;MobileCategoryMask mask=0;};
// What the calling thread draws with now.
#ifdef __WIIU__
// devkitPPC's thread_local does not link into a Wii U program.
Artwork& current(){
    static const pthread_key_t key=[]{
        pthread_key_t made{};
        if(const int error=pthread_key_create(&made,[](void* value){delete static_cast<Artwork*>(value);}))
            throw std::system_error(error,std::generic_category(),"Cannot keep per-thread artwork");
        return made;
    }();
    auto* value=static_cast<Artwork*>(pthread_getspecific(key));
    if(!value){value=new Artwork;pthread_setspecific(key,value);}
    return *value;
}
#else
Artwork& current(){thread_local Artwork value;return value;}
#endif
const std::regex eligibleArtwork("(fldchr|mc|feimg|mon|btlbg|sysimg|efcimg)[0-9]+(_[0-9]+)+\\.png");
}
bool eligibleMobileTexture(const std::string& name){return std::regex_match(name,eligibleArtwork);}
std::set<std::filesystem::path> excludedArtwork(const std::filesystem::path& options) {
    std::ifstream input(options);
    std::string line;
    if(!std::getline(input,line)||line!="FFSERAPH_ARTWORK_OPTIONS 1")throw std::runtime_error("Invalid artwork preferences");
    std::set<std::filesystem::path> out;
    while(std::getline(input,line))if(line.rfind("skip ",0)==0&&std::regex_match(line.substr(5),eligibleArtwork))out.emplace(line.substr(5));
    return out;
}
ArtworkOverlay::ArtworkOverlay(const std::filesystem::path& directory,const std::set<std::filesystem::path>& excluded) {
    const auto add=[&](const std::filesystem::path& path){
        const auto name=path.filename().string();
        if(excluded.count(path.filename())||!std::regex_match(name,eligibleArtwork))return;
        const auto stem=path.stem().string();
        files_.emplace(stem,path);
        const auto category=mobileCategoryOf(stem);
        if(category!=MobileCategory::count)categories_|=mobileCategoryBit(category);
    };
#if defined(__3DS__) || defined(__vita__)
    if(const auto files=sdAssetDirectory(directory)){
        for(const auto& file:*files)if(!file.directory)add(file.path);
        return;
    }
#endif
    for(const auto& file:std::filesystem::directory_iterator(directory))
        if(std::filesystem::is_regular_file(file.symlink_status()))add(file.path());
}
const ImagePixels& ArtworkOverlay::pixels(const FieldImage& image,MobileCategoryMask mask) const {
    if(image.source.empty())return image.pixels;
    const auto stem=image.source.stem().string();
    const auto category=mobileCategoryOf(stem);
    if(category==MobileCategory::count||!(mask&mobileCategoryBit(category)))return image.pixels;
    const auto file=files_.find(stem);
    if(file==files_.end())return image.pixels;
    auto entry=images_.find(stem);
    if(entry==images_.end()) {
        Entry loaded;
        try{loaded.pixels=decodePng(Bytes::load(file->second));}
        catch(const std::exception& e){
            loaded.failed=true;
            std::cerr<<"Mobile texture "<<file->second.filename().string()<<" kept Android: "<<e.what()<<'\n';
        }
        decodedBytes_+=loaded.pixels.rgba.size();
        entry=images_.emplace(stem,std::move(loaded)).first;
    }
    entry->second.used=clock_;
    const auto& mobile=entry->second.pixels;
    if(entry->second.failed||mobile.width!=image.pixels.width||mobile.height!=image.pixels.height)return image.pixels;
    return mobile;
}
void ArtworkOverlay::trim(std::size_t budget) const {
    ++clock_;
    if(decodedBytes_<=budget)return;
    std::vector<std::map<std::string,Entry>::iterator> order;
    for(auto i=images_.begin();i!=images_.end();++i)order.push_back(i);
    std::sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a->second.used<b->second.used;});
    for(const auto& i:order) {
        if(decodedBytes_<=budget*3/4)break;
        decodedBytes_-=i->second.pixels.rgba.size();
        images_.erase(i);
    }
}
std::size_t artworkCacheBudget() {
#if defined(__3DS__)
    return 12u<<20;
#elif defined(__vita__) || defined(__PS3__) // both leave a program little more than 200 MiB
    return 48u<<20;
#elif defined(__SWITCH__) || defined(__PS4__) || defined(__WIIU__) || defined(__XSDK__)
    return 128u<<20;
#else
    return 512u<<20;
#endif
}
ArtworkFrame::ArtworkFrame(const ArtworkOverlay* overlay,MobileCategoryMask mask):previous_(current().overlay),previousMask_(current().mask){
    // Between frames on the outermost scope: earlier references are gone.
    if(overlay&&!previous_)overlay->trim(artworkCacheBudget());
    current()={overlay&&mask?overlay:nullptr,mask};
}
ArtworkFrame::~ArtworkFrame(){current()={previous_,previousMask_};}
const ImagePixels& artworkPixels(const FieldImage& image){
    const auto& now=current();
    return now.overlay?now.overlay->pixels(image,now.mask):image.pixels;
}
bool artworkActive(){return current().overlay!=nullptr;}
}
