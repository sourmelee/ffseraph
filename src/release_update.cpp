#include "release_update.h"
#include "../third_party/picojson/picojson.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <vector>

namespace seraph {
namespace {
bool digit(char c) { return c >= '0' && c <= '9'; }
bool digits(std::string_view s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), digit);
}
struct Version {
    std::array<unsigned, 3> number{};
    std::vector<std::string_view> prerelease;
    bool operator<(const Version& other) const {
        if (number != other.number) return number < other.number;
        if (prerelease.empty()) return false;
        if (other.prerelease.empty()) return true;
        return std::lexicographical_compare(prerelease.begin(), prerelease.end(),
            other.prerelease.begin(), other.prerelease.end(), [](auto a, auto b) {
                if (digits(a) != digits(b)) return digits(a);
                if (digits(a) && a.size() != b.size()) return a.size() < b.size();
                return a < b;
            });
    }
};

// Project tags use vMAJOR.MINOR.PATCH with an optional SemVer prerelease.
std::optional<Version> version(std::string_view tag) {
    if (!tag.empty() && tag.front() == 'v') tag.remove_prefix(1);
    if (tag.empty() || tag.size() > 80) return {};
    Version result;
    const auto hyphen = tag.find('-');
    auto core = tag.substr(0, hyphen);
    for (std::size_t i = 0; i < result.number.size(); ++i) {
        const auto dot = core.find('.');
        if ((dot == core.npos) != (i == result.number.size() - 1)) return {};
        const auto part = core.substr(0, dot);
        if (!digits(part) || (part.size() > 1 && part.front() == '0')) return {};
        const auto parsed = std::from_chars(part.data(), part.data() + part.size(), result.number[i]);
        if (parsed.ec != std::errc{}) return {};
        if (dot != core.npos) core.remove_prefix(dot + 1);
    }
    if (hyphen == tag.npos) return result;
    tag.remove_prefix(hyphen + 1);
    for (;;) {
        const auto dot = tag.find('.');
        const auto part = tag.substr(0, dot);
        if (part.empty() || (digits(part) && part.size() > 1 && part.front() == '0') ||
            !std::all_of(part.begin(), part.end(), [](char c) {
                return digit(c) || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-';
            })) return {};
        result.prerelease.push_back(part);
        if (dot == tag.npos) return result;
        tag.remove_prefix(dot + 1);
    }
}

std::string member(const picojson::value& object, const char* key) {
    const auto& value = object.get(key);
    return value.is<std::string>() ? value.get<std::string>() : std::string{};
}
bool shallowJson(std::string_view input) {
    // Bound nesting before handing a network response to the recursive parser.
    bool string = false;
    bool escaped = false;
    int depth = 0;
    for (const char c : input) {
        if (string) {
            if (escaped) escaped = false;
            else if (c == '\\') escaped = true;
            else if (c == '"') string = false;
        } else if (c == '"') string = true;
        else if (c == '[' || c == '{') {
            if (++depth > 32) return false;
        } else if (c == ']' || c == '}') {
            if (--depth < 0) return false;
        }
    }
    return depth == 0 && !string;
}
}

std::string ReleaseUpdate::downloadUrl() const {
    return std::string(releasePage) + "/download/" + tag + "/" + asset;
}

std::optional<ReleaseUpdate> selectReleaseUpdate(std::string_view response,
    std::string_view current, std::string_view platform, std::string_view suffix) {
    auto best = version(current);
    if (!best || !shallowJson(response)) return {};
    const bool allowPreview = !best->prerelease.empty();
    picojson::value releases;
    const std::string input(response);
    auto cursor = input.cbegin();
    if (!picojson::parse(releases, cursor, input.cend()).empty() || !releases.is<picojson::array>() ||
        std::find_if_not(cursor, input.cend(), [](char c) {
            return c == ' ' || c == '\r' || c == '\n' || c == '\t';
        }) != input.cend()) return {};
    std::optional<ReleaseUpdate> result;
    for (const auto& release : releases.get<picojson::array>()) {
        if (!release.is<picojson::object>()) continue;
        const auto& draft = release.get("draft");
        const auto& preview = release.get("prerelease");
        if (!draft.is<bool>() || draft.get<bool>() || !preview.is<bool>()) continue;
        const auto tag = member(release, "tag_name");
        const auto candidate = version(tag);
        if (!candidate || !(*best < *candidate) ||
            (!allowPreview && (preview.get<bool>() || !candidate->prerelease.empty()))) continue;
        const std::string name = "FFSeraph-" + tag + "-" + std::string(platform) + std::string(suffix);
        const auto& assets = release.get("assets");
        if (!assets.is<picojson::array>()) continue;
        for (const auto& asset : assets.get<picojson::array>()) {
            if (!asset.is<picojson::object>() || member(asset, "name") != name ||
                member(asset, "state") != "uploaded") continue;
            const auto digest = member(asset, "digest");
            if (digest.size() != 71 || digest.compare(0, 7, "sha256:") != 0 ||
                digest.find_first_not_of("0123456789abcdef", 7) != std::string::npos) continue;
            const auto& size = asset.get("size");
            if (!size.is<double>()) continue;
            const auto bytes = size.get<double>();
            if (!std::isfinite(bytes) || bytes < 1 || bytes > maxUpdateSize || std::floor(bytes) != bytes) continue;
            result = ReleaseUpdate{tag, name, digest.substr(7), static_cast<std::uint64_t>(bytes)};
            // Version prerelease fields are views into the retained tag string.
            best = version(result->tag);
            break;
        }
    }
    return result;
}
}
