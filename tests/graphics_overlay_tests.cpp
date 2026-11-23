#include "image_assets.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(){
    const auto scratch=fs::temp_directory_path()/"ffseraph-graphics-overlay-contract";
    fs::remove_all(scratch);
    fs::create_directories(scratch/"obb_data");
    fs::create_directories(scratch/"sp_data");
    const auto original=scratch/"obb_data"/"mc12_0.png";
    const auto mobile=scratch/"sp_data"/"mc12_0.png";
    {std::ofstream out(original,std::ios::binary);out<<"android";}
    {std::ofstream out(mobile,std::ios::binary);out<<"mobile";}
    setMobileGraphics(false);
    require(selectGraphicFile(scratch/"obb_data","mc12_0")==original,"Android graphics not authoritative by default");
    setMobileGraphics(true);
    require(selectGraphicFile(scratch/"obb_data","mc12_0")==mobile,"Approved Mobile PNG was not selected");
    require(selectGraphicFile(scratch/"obb_data","boot_data").empty(),"Gameplay DAT must never be redirected");
    require(selectGraphicFile(scratch/"obb_data","mc12_1").empty(),"Missing Mobile and Android graphic must remain missing");
    fs::remove(mobile);
    require(selectGraphicFile(scratch/"obb_data","mc12_0")==original,"Missing Mobile graphic did not fall back to Android");
    setMobileGraphics(false);
    fs::remove_all(scratch);
    return 0;
}
