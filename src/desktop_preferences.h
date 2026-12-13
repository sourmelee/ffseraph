#pragma once
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

namespace seraph {
inline std::filesystem::path desktopPreferenceTemporary(const std::filesystem::path& file){
    static std::atomic<unsigned> sequence{0};
    auto temporary=file;
    temporary+=".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+
        "-"+std::to_string(sequence++);
    return temporary;
}
inline bool finishDesktopPreference(const std::ofstream& stream,const std::filesystem::path& temporary,
    const std::filesystem::path& file){
    std::error_code error;
    if(stream){
#ifdef _WIN32
        if(MoveFileExW(temporary.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
#else
        std::filesystem::rename(temporary,file,error);
        if(!error)return true;
#endif
    }
    std::filesystem::remove(temporary,error);
    return false;
}
}
