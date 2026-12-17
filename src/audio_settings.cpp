#include "audio_settings.h"
#include "file_replace.h"
#include <fstream>
#include <sstream>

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
    std::ostringstream out;
    out<<"FFSERAPH_AUDIO_OPTIONS 1\nvolume "<<preferences.volume<<"\nmuted "<<preferences.muted<<"\nsoundtrack "<<(preferences.soundtrack==Soundtrack::chiptune?"chiptune":"original")<<'\n';
    replaceFileContents(file,out.str(),{},"Audio settings");
}
}
