#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#include "audio_settings.h"
#include <fstream>
#include <chrono>

namespace seraph {
AudioPreferences loadAudioPreferences(const std::filesystem::path& file) {
    std::ifstream in(file);std::string magic,volumeKey,muteKey,soundtrackKey,style,extra;int version=0,volume=0,muted=0;
    if(!(in>>magic>>version>>volumeKey>>volume>>muteKey>>muted>>soundtrackKey>>style) || in>>extra ||
        magic!="FFSERAPH_AUDIO_OPTIONS" || version!=1 || volumeKey!="volume" || muteKey!="muted" || soundtrackKey!="soundtrack" ||
        volume<0 || volume>100 || (muted!=0 && muted!=1) || (style!="original" && style!="chiptune"))return {};
    return {volume,muted!=0,style=="chiptune"?Soundtrack::chiptune:Soundtrack::original};
}
void saveAudioPreferences(const std::filesystem::path& file,const AudioPreferences& preferences) {
    if(preferences.volume<0 || preferences.volume>100 || (preferences.soundtrack!=Soundtrack::original && preferences.soundtrack!=Soundtrack::chiptune))throw Unsupported("Invalid audio preferences");
    auto temporary=file;temporary+=L".tmp-"+std::to_wstring(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        {std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
            out<<"FFSERAPH_AUDIO_OPTIONS 1\nvolume "<<preferences.volume<<"\nmuted "<<preferences.muted<<"\nsoundtrack "<<(preferences.soundtrack==Soundtrack::chiptune?"chiptune":"original")<<'\n';
            out.close();if(!out)throw std::runtime_error("Audio settings could not be saved");}
#ifdef _WIN32
        if(!MoveFileExW(temporary.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Audio settings could not be replaced");
#else
        std::filesystem::rename(temporary,file);
#endif
    }catch(...) {std::error_code ignored;std::filesystem::remove(temporary,ignored);throw;}
}
}
