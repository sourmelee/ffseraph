#pragma once
// Game data packages for devices without the launcher (consoles, handhelds,
// Android). The desktop launcher prepares the data as usual, then exports a
// package folder the player copies to the device:
//
//   <package>/game/...                    the prepared game data (flat files)
//   <package>/ffseraph-music-loops.txt    retained loop points, when present
//   <package>/ffseraph-game.txt           a custom game's card (game_card.h)
//   <package>/ffseraph-data.txt           this manifest, written last
//
// The manifest records every file's size and both identities of the data
// (docs/NATIVE_SAVE_IDENTITY.md): the original replay fingerprint and the
// content identity. The game checks it on the device before playing, so a
// partial copy or different data is reported instead of failing later.
#include <cstdint>
#include <filesystem>
#include <functional>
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
    bool gameCard=false;                    // A custom game: ffseraph-game.txt and its title picture travel along.
    std::vector<GameDataPackageFile> files; // Sorted by name.
    // Optional Mobile textures in mobile/ beside game/ (mobile-file lines;
    // older builds ignore them). Sorted by name.
    std::vector<GameDataPackageFile> mobile;
};
// Describes prepared game data in place (root = the folder the game opens).
GameDataPackage describeGameData(const std::filesystem::path& root,const std::string& runtime);
std::string serializeGameDataPackage(const GameDataPackage&);
GameDataPackage parseGameDataPackage(const std::string&);
// Copies the data into destination (which must not hold another package)
// and writes the manifest last. Throws on any failure; a failed export
// leaves no manifest, so it never verifies. A mobile folder (the launcher's
// imported Mobile textures) is copied to destination/mobile when given.
GameDataPackage exportGameData(const std::filesystem::path& root,const std::filesystem::path& destination,const std::string& runtime,
                               const std::filesystem::path& mobile={});
struct GameDataCheck {
    bool ok=false;
    bool remembered=false;              // The content identity was not measured again (see record).
    GameDataPackage manifest;
    std::vector<std::string> problems; // Plain sentences for the player.
    // Mobile textures listed and present with their sizes. Their problems
    // never block play; the game then keeps the Android textures.
    bool mobileOk=false;
    std::vector<std::string> mobileProblems;
};
struct GameDataCheckOptions {
    // Where a passed check is remembered. Later checks of the same manifest
    // (same text and modification time) then compare only the file sizes.
    // Copying the folder again rewrites the manifest and repeats the full check.
    std::filesystem::path record;
    // Fraction (done, total). Sizes occupy the first quarter, content the rest.
    std::function<void(std::size_t,std::size_t)> progress;
};
// On the device: check the listed file sizes and recompute the gameplay
// content identity. Legacy replay compatibility is checked when needed.
GameDataCheck verifyGameDataPackage(const std::filesystem::path& package,const GameDataCheckOptions& options={});
// Shared command line for every frontend (the launcher calls the game):
//   --export-game-data GAME_DATA DESTINATION [MOBILE]   prints the package as JSON
//   --verify-game-data PACKAGE                 prints {"ok":...,"problems":[...]}
// Returns the exit code when args name one of these commands, else nothing.
std::string jsonText(const std::string&); // quoted and escaped
std::optional<int> runGameDataPackageCommand(const std::vector<std::filesystem::path>& args,const std::string& runtime);
}
