#include <filesystem>
#include <iostream>

namespace seraph {
void testUpdateInstall(const std::filesystem::path&);
}

int main() {
    try {
        for (const auto& entry : std::filesystem::directory_iterator(".")) {
            const auto name = entry.path().filename();
            if (name == "FFSeraphGame" || name == "FFSeraphGame.exe") {
                seraph::testUpdateInstall(std::filesystem::canonical(name));
                return 0;
            }
        }
        throw std::runtime_error("Missing update installer probe.");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
