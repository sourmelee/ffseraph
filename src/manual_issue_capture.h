#pragma once
#include "story_save.h"
#include <iosfwd>

namespace seraph {
class ManualIssueInputs {
    enum class Result {attempted,completed,service};
    struct Entry {unsigned frame;StoryInput::Kind kind;std::uint32_t keys;int amount;bool confirm;Result result;};
    std::array<Entry,240> entries_{};
    std::size_t next_=0,count_=0;
public:
    void attempting(unsigned frame,const StoryInput&) noexcept;
    void finished(bool service) noexcept;
    void clear() noexcept {next_=count_=0;}
    void write(std::ostream&) const;
};

struct ManualIssueBundle {
    std::filesystem::path directory;
    bool screenshot=false;
};
ManualIssueBundle writeManualIssueBundle(const std::filesystem::path& root,const std::string& diagnostic,
    const ManualIssueInputs&,const std::function<void(const std::filesystem::path&)>& screenshot);
}
