#include "field_resources.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<std::size_t N>
void write(const fs::path& path,const std::array<std::uint8_t,N>& bytes) {
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
}
int main(){
    static constexpr std::array<std::uint8_t,70> red{{137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,6,0,0,0,31,21,196,137,0,0,0,13,73,68,65,84,120,156,99,248,207,192,240,31,0,5,0,1,255,137,153,61,29,0,0,0,0,73,69,78,68,174,66,96,130}};
    static constexpr std::array<std::uint8_t,70> blue{{137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,6,0,0,0,31,21,196,137,0,0,0,13,73,68,65,84,120,156,99,96,96,248,255,31,0,3,2,1,255,230,119,11,174,0,0,0,0,73,69,78,68,174,66,96,130}};
    const auto scratch=fs::temp_directory_path()/"ffseraph-graphics-overlay-contract";
    fs::remove_all(scratch);
    fs::create_directories(scratch/"obb_data");
    fs::create_directories(scratch/"sp_data");
    const auto original=scratch/"obb_data"/"mc12_0.png";
    const auto mobile=scratch/"sp_data"/"mc12_0.png";
    write(original,red);write(mobile,blue);
    setMobileGraphics(false);
    require(selectGraphicFile(scratch/"obb_data","mc12_0")==original,"Android graphics not authoritative by default");
    FieldResources resources([&](const std::string& prefix,int id,int palette){
        return loadFieldImage(scratch/"obb_data",prefix,id,palette);});
    resources.setChipImage(0,12,0);
    require(resources.chips()[0] && resources.chips()[0]->pixels.rgba[0]==255,"Original Android PNG is not red");
    const auto previousTexture=resources.palette.targets.mapChips[0];
    setMobileGraphics(true);
    require(selectGraphicFile(scratch/"obb_data","mc12_0")==mobile,"Approved Mobile PNG was not selected");
    resources.refreshPresentationImages(scratch/"obb_data");
    require(resources.chips()[0]->pixels.rgba[2]==255,"Live Mobile PNG was not reloaded");
    require(resources.palette.targets.mapChips[0]==previousTexture,"Graphics swap changed gameplay texture identity");
    require(selectGraphicFile(scratch/"obb_data","boot_data").empty(),"DAT may never override gameplay");
    fs::remove(mobile);
    resources.refreshPresentationImages(scratch/"obb_data");
    require(resources.chips()[0]->pixels.rgba[0]==255,"Missing Mobile PNG did not fall back to Android");
    setMobileGraphics(false);
    fs::remove_all(scratch);
    return 0;
}
