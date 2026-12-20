#pragma once
// Game data packages for devices without the launcher (consoles, handhelds,
// Android). The desktop launcher prepares the data as usual, then exports a
// package folder the player copies to the device:
//
//   <package>/game/...                    the prepared game data (flat files)
//   <package>/ffseraph-music-loops.txt    retained loop points, when present
//   <package>/ffseraph-data.txt           this manifest, written last
//
// The manifest records every file's size and both identities of the data
// (docs/NATIVE_SAVE_IDENTITY.md): the original replay fingerprint and the
// content identity. The game checks it on the device before playing, so a
// partial copy or different data is reported instead of failing later.
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace seraph {
inline constexpr char gameDataManifestName[]="ffseraph-data.txt";
inline constexpr char gameDataMusicLoopsName[]="ffseraph-music-loops.txt";
struct GameDataPackageFile {std::string name;std::uint64_t size=0;};
struct GameDataPackage {
    std::uint64_t replay=0,content=0;
    std::string runtime;                    // FFSeraph build that wrote it (information only).
    bool musicLoops=false;
    std::vector<GameDataPackageFile> files; // Sorted by name.
};
// Describes prepared game data in place (root = the folder the game opens).
GameDataPackage describeGameData(const std::filesystem::path& root,const std::string& runtime);
std::string serializeGameDataPackage(const GameDataPackage&);
GameDataPackage parseGameDataPackage(const std::string&);
// Copies the data into destination (which must not hold another package)
// and writes the manifest last. Throws on any failure; a failed export
// leaves no manifest, so it never verifies.
GameDataPackage exportGameData(const std::filesystem::path& root,const std::filesystem::path& destination,const std::string& runtime);
struct GameDataCheck {
    bool ok=false;
    GameDataPackage manifest;
    std::vector<std::string> problems; // Plain sentences for the player.
};
// On the device: check the listed file sizes and recompute the gameplay
// content identity. Legacy replay compatibility is checked when needed.
GameDataCheck verifyGameDataPackage(const std::filesystem::path& package);
// Shared command line for every frontend (the launcher calls the game):
//   --export-game-data GAME_DATA DESTINATION   prints the package as JSON
//   --verify-game-data PACKAGE                 prints {"ok":...,"problems":[...]}
// Returns the exit code when args name one of these commands, else nothing.
std::optional<int> runGameDataPackageCommand(const std::vector<std::filesystem::path>& args,const std::string& runtime);
}
