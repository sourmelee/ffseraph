// Launcher-less devices find FFSeraph-data/ beside the game (device_layout.h).
// No game data needed.
#include "device_layout.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
namespace {void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}}

int main(int argc,char** argv){
    try{
        if(argc!=2)throw std::runtime_error("Expected a scratch folder");
        const fs::path root=fs::path(argv[1])/"device-layout";
        fs::remove_all(root);
        const auto first=root/"first",second=root/"second",empty=root/"empty";
        fs::create_directories(first/"FFSeraph-data"); // No game/ inside: not a package.
        fs::create_directories(second/"FFSeraph-data"/"game");
        std::ofstream(second/"FFSeraph-data"/"game"/"boot_data.dat") << "test marker";
        fs::create_directories(empty);
        check(!findDeviceLayout({empty,first}),"A folder without FFSeraph-data/game is not a device layout");
        const auto found=findDeviceLayout({{},empty,first,second});
        check(found&&found->base==second&&found->data==second/"FFSeraph-data"/"game"&&found->saves==second/"saves",
            "The first base holding FFSeraph-data/game wins, with saves beside it");
        fs::create_directories(first/"FFSeraph-data"/"game");
        check(findDeviceLayout({first,second})->base==second,"A partial copy cannot shadow usable data");
        std::ofstream(first/"FFSeraph-data"/"game"/"boot_data.dat") << "test marker";
        check(findDeviceLayout({first,second})->base==first,"Bases are tried in order");
        const auto bases=deviceLayoutBases(second);
        check(!bases.empty()&&bases.front()==(platformDataFolder().empty()?second:platformDataFolder()),
            "The platform folder, where there is one, comes before the executable folder");
        fs::remove_all(root);
        std::cout<<"device_layout_tests passed\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"device_layout_tests failed: "<<error.what()<<'\n';
        return 1;
    }
}
