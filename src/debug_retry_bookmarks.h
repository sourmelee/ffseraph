#pragma once
#include "story_save.h"

namespace seraph {
inline constexpr std::size_t retryBookmarkNameLimit=36;
bool retryBookmarkNameCharacter(char);
void checkDebugRetryBookmarkName(const std::filesystem::path& root,const std::string& name);
struct DebugRetryBookmark {
    std::string name;
    std::filesystem::path path;
    std::uint64_t data=0;
    unsigned frame=0;
    int map=-1,story=0;
    std::optional<int> mapNameId;
    bool exact=false,scenario=false,valid=false;
};
std::vector<DebugRetryBookmark> debugRetryBookmarks(const std::filesystem::path& root);
std::filesystem::path writeDebugRetryBookmark(const std::filesystem::path& root,const std::string& name,const NativeSaveState&);
std::filesystem::path writeDebugRetryBookmark(const std::filesystem::path& root,const std::string& name,const StorySuspend&);
}
