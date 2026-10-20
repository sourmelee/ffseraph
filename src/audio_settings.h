#pragma once
#include "audio_assets.h"

namespace seraph {
struct AudioPreferences {int volume=50;bool muted=false;Soundtrack soundtrack=Soundtrack::original;};
AudioPreferences loadAudioPreferences(const std::filesystem::path&);
void saveAudioPreferences(const std::filesystem::path&,const AudioPreferences&);
}
