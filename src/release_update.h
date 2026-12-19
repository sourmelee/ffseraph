#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace seraph {
struct ReleaseUpdate {
    std::string tag;
    std::string asset;
    std::string sha256;
    std::uint64_t size;
    std::string downloadUrl() const;
};

inline constexpr auto releaseApi =
    "https://api.github.com/repos/sourmelee/ffseraph/releases?per_page=30";
inline constexpr auto releasePage = "https://github.com/sourmelee/ffseraph/releases";
inline constexpr std::uint64_t maxUpdateSize = 256 * 1024 * 1024;

std::optional<ReleaseUpdate> selectReleaseUpdate(std::string_view response,
    std::string_view current, std::string_view platform, std::string_view suffix);
}
