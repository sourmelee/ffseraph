#pragma once
// Where a device without the launcher finds its game data and keeps saves.
// The launcher's "Export for device..." writes FFSeraph-data/ (see
// game_data_package.h); a device copies that folder beside the game or into
// its platform folder, and the game starts with no arguments:
//
//   <base>/FFSeraph-data/game/   game data (checked against its manifest)
//   <base>/saves/                saves and settings
//
// Bases are tried in order: the platform folder (consoles, where there is
// one), then the executable's folder, then the current folder.
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace seraph {
struct DeviceLayout {
    std::filesystem::path base,data,saves;
};
inline constexpr const char* devicePackageFolder="FFSeraph-data";

enum class ConsolePlatform {none, switchHomebrew, nintendo3ds, vita, ps4, wiiu, ps3, xbox360};
inline constexpr ConsolePlatform consolePlatform() {
#if defined(__SWITCH__)
    return ConsolePlatform::switchHomebrew;
#elif defined(__3DS__)
    return ConsolePlatform::nintendo3ds;
#elif defined(__vita__)
    return ConsolePlatform::vita;
#elif defined(__PS4__)
    return ConsolePlatform::ps4;
#elif defined(__WIIU__)
    return ConsolePlatform::wiiu;
#elif defined(__PS3__)
    return ConsolePlatform::ps3;
#elif defined(__XSDK__)
    return ConsolePlatform::xbox360;
#else
    return ConsolePlatform::none;
#endif
}
inline constexpr bool consoleFullscreen=consolePlatform()!=ConsolePlatform::none;

// The fixed folder a console port or macOS uses, or empty where the
// executable's folder is the place (desktop Linux, handheld Linux, Windows).
inline std::filesystem::path platformDataFolder() {
    switch(consolePlatform()){
    case ConsolePlatform::switchHomebrew:return "sdmc:/switch/FFSeraph";
    case ConsolePlatform::nintendo3ds:return "sdmc:/3ds/FFSeraph";
    case ConsolePlatform::vita:return "ux0:data/FFSeraph";
    case ConsolePlatform::ps4:return "/data/FFSeraph";
    // The SD card, as wut mounts it for a homebrew program.
    case ConsolePlatform::wiiu:return "/vol/external01/wiiu/apps/FFSeraph";
    // The installed package's own folder (its title ID is in build-ps3.sh).
    case ConsolePlatform::ps3:return "/dev_hdd0/game/FFSE00001/USRDIR";
    // The folder that holds the game's .xex, on the hard disk or a USB drive.
    case ConsolePlatform::xbox360:return "game:";
    default:break;
    }
#if defined(__APPLE__) && !defined(SERAPH_PORTABLE_MAC)
    // macOS: Application Support, the same folder the Mac launcher uses
    // (owner decision, 16 December). An app bundle's own folder is read-only.
    if(const char* home=std::getenv("HOME");home&&*home)
        return std::filesystem::path(home)/"Library"/"Application Support"/"FFSeraph";
    return {};
#else
    return {};
#endif
}
inline DeviceLayout deviceLayoutAt(const std::filesystem::path& base) {
    return {base,base/devicePackageFolder/"game",base/"saves"};
}
// The first base with the exported game's boot file.
inline std::optional<DeviceLayout> findDeviceLayout(const std::vector<std::filesystem::path>& bases) {
    for(const auto& base:bases){
        if(base.empty())continue;
        std::error_code error;
        const auto layout=deviceLayoutAt(base);
        if(std::filesystem::is_regular_file(layout.data/"boot_data.dat",error))return layout;
    }
    return std::nullopt;
}
// A console's own folder and the drives that a player can plug in.
inline std::vector<std::filesystem::path> platformBases() {
    std::vector<std::filesystem::path> bases;
    if(const auto platform=platformDataFolder();!platform.empty())bases.push_back(platform);
    if constexpr(consolePlatform()==ConsolePlatform::ps3)
        for(char port='0';port<='7';++port)bases.push_back(std::string("/dev_usb00")+port+"/FFSeraph");
    return bases;
}
inline std::vector<std::filesystem::path> deviceLayoutBases(const std::filesystem::path& executableFolder) {
    auto bases=platformBases();
    if(!executableFolder.empty())bases.push_back(executableFolder);
    std::error_code error;
    const auto here=std::filesystem::current_path(error);
    if(!error)bases.push_back(here);
    return bases;
}
}
