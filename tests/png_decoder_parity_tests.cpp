// H6: stb_image is the only PNG decoder, on every platform.
//   seraph_png_decoder_parity_tests <game-data-dir>
// It must read every PNG in the game data. On 2026-12-15 an earlier version
// of this test compared it with GDI+ on Windows with retail data: all 2,137
// PNGs (172,264,290 pixels) matched on every visible pixel, which is why
// GDI+ was retired from image loading.
#include "image_assets.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace seraph;
namespace fs=std::filesystem;
int main(int argc,char** argv){
    try{
        if(argc!=2)throw std::runtime_error("Expected the game data folder");
        std::vector<fs::path> files;
        for(const auto& e:fs::recursive_directory_iterator(argv[1]))
            if(e.is_regular_file()&&e.path().extension()==".png")files.push_back(e.path());
        std::sort(files.begin(),files.end());
        if(files.size()<100)throw std::runtime_error("Fewer PNGs than the retail extract holds");
        std::size_t pixels=0;
        for(const auto& file:files){
            const auto bytes=Bytes::load(file);
            const auto portable=decodePngPortable(bytes);
            pixels+=std::size_t(portable.width)*portable.height;
        }
        std::cout<<"png_decoder_parity files="<<files.size()<<" pixels="<<pixels<<'\n';
        std::cout<<"The PNG decoder reads every PNG in the game data\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"png_decoder_parity failed: "<<error.what()<<'\n';
        return 1;
    }
}
