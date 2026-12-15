// H6: can stb_image replace GDI+ as the only PNG decoder?
//   seraph_png_decoder_parity_tests <game-data-dir>
// Everywhere: the portable decoder must read every PNG in the game data.
// On Windows it also decodes each file with GDI+ (what Windows plays with
// today) and fails, listing the files, if any pixel differs. Run it on Windows
// with retail data before switching Windows to stb.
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
        std::size_t pixels=0,differing=0,shown=0;
        for(const auto& file:files){
            const auto bytes=Bytes::load(file);
            const auto portable=decodePngPortable(bytes);
            pixels+=std::size_t(portable.width)*portable.height;
#ifdef _WIN32
            const auto gdiplus=decodePngGdiplus(bytes);
            if(gdiplus.width!=portable.width||gdiplus.height!=portable.height)
                throw std::runtime_error(file.filename().string()+": decoders disagree on size");
            std::size_t changed=0;int largest=0;
            for(std::size_t i=0;i<portable.rgba.size();i+=4){
                int worst=0;
                for(int c=0;c<4;++c)worst=std::max(worst,std::abs(int(portable.rgba[i+c])-int(gdiplus.rgba[i+c])));
                // Fully transparent pixels draw nothing; their colour cannot show.
                if(worst&&!(portable.rgba[i+3]==0&&gdiplus.rgba[i+3]==0)){++changed;largest=std::max(largest,worst);}
            }
            if(changed){
                ++differing;
                if(shown++<40)std::cout<<"DIFF "<<file.filename().string()<<" pixels="<<changed<<" largest="<<largest<<'\n';
            }
#endif
        }
        std::cout<<"png_decoder_parity files="<<files.size()<<" pixels="<<pixels<<" differing_files="<<differing<<'\n';
#ifdef _WIN32
        if(differing)throw std::runtime_error(std::to_string(differing)+" PNGs decode differently with stb_image and GDI+");
        std::cout<<"stb_image and GDI+ agree on every visible pixel\n";
#else
        std::cout<<"Portable decoder reads every PNG (GDI+ comparison runs on Windows)\n";
#endif
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"png_decoder_parity failed: "<<error.what()<<'\n';
        return 1;
    }
}
