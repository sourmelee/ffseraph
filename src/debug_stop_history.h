#pragma once
#include "story_save.h"
#include <variant>

namespace seraph {
struct DebugStopBundle {
    enum class Prefix {none,native,legacy};
    std::filesystem::path base;
    std::uint64_t sequence=0;
    int map=-1;
    unsigned frame=0;
    std::string runtime,reason;
    Prefix prefix=Prefix::none;
    bool pinned=false;
};
std::vector<DebugStopBundle> debugStopHistory(const std::filesystem::path& rolling,const std::filesystem::path& pins);
std::variant<StorySuspend,StoryCheckpoint> readDebugStopPrefix(const DebugStopBundle&);
std::string readDebugStopDiagnostic(const DebugStopBundle&);
void pinDebugStop(const DebugStopBundle&,const std::filesystem::path& pins);
}
