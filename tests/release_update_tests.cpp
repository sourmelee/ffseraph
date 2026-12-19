#include "../src/release_update.h"

#include <iostream>
#include <stdexcept>

namespace {
std::string release(std::string tag, std::string platform = "Windows-x64",
    bool preview = false, bool draft = false, std::string digest = "sha256:" + std::string(64, '0')) {
    return "{\"tag_name\":\"" + tag + "\",\"draft\":" + (draft ? "true" : "false") +
        ",\"prerelease\":" + (preview ? "true" : "false") + ",\"assets\":[{\"name\":\"FFSeraph-" +
        tag + "-" + platform + "-game-update.exe\",\"size\":4096,\"state\":\"uploaded\",\"digest\":\"" +
        digest + "\",\"browser_download_url\":\"https://example.com/ignored\"}]}";
}
void check(bool value) {
    if (!value) throw std::runtime_error("Release selection contract failed.");
}
}

int main() {
    try {
        const auto catalog = "[" + release("v0.2.24", "Windows-x64", false, true) + "," +
            release("v0.2.23", "Windows-arm64") + "," + release("v0.2.22-rc.2", "Windows-x64", true) + "," +
            release("v0.2.22-rc.10", "Windows-x64", true) + "," + release("v0.2.21") + "]";
        const auto select = [](const std::string& data, const std::string& version) {
            return seraph::selectReleaseUpdate(data, version, "Windows-x64", "-game-update.exe");
        };
        auto stable = select(catalog, "0.2.20");
        check(stable && stable->tag == "v0.2.21" && stable->size == 4096);
        check(stable->downloadUrl() == "https://github.com/sourmelee/ffseraph/releases/download/v0.2.21/FFSeraph-v0.2.21-Windows-x64-game-update.exe");
        auto preview = select(catalog, "0.2.22-rc.1");
        check(preview && preview->tag == "v0.2.22-rc.10");
        check(!select(catalog, "0.2.22-rc.10"));
        check(!select(catalog, "0.2.21"));
        check(!select("{\"message\":\"rate limited\"}", "0.2.20"));
        check(!select(catalog + " garbage", "0.2.20"));
        check(!select(std::string(40, '[') + catalog + std::string(40, ']'), "0.2.20"));
        check(!select("[" + release("v0.2.22/..") + "]", "0.2.20"));
        check(!select("[" + release("v0.2.22", "Windows-x64", false, false, "bad hash") + "]", "0.2.20"));
        check(select("[" + release("v0.2.22") + "]", "0.2.22-rc.1").has_value());
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
