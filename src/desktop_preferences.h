#pragma once
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include "file_replace.h"

namespace seraph {
// The GDI desktop saved the same formats under earlier names. Read those
// until SDL writes its own preference. Never move or overwrite the old file.
inline std::filesystem::path desktopPreferenceSource(const std::filesystem::path& current,const char* previous){
    std::error_code error;
    if(std::filesystem::exists(current,error)||error)return current;
    return current.parent_path()/previous;
}

inline std::filesystem::path desktopPreferenceTemporary(const std::filesystem::path& file){
    static std::atomic<unsigned> sequence{0};
    auto temporary=file;
    temporary+=".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+
        "-"+std::to_string(sequence++);
    return temporary;
}
inline bool finishDesktopPreference(const std::ofstream& stream,const std::filesystem::path& temporary,
    const std::filesystem::path& file){
    if(stream)return commitReplacement(temporary,file);
    std::error_code error;std::filesystem::remove(temporary,error);
    return false;
}
}
