#pragma once
// Crash-safe file replacement shared by saves, recovery bundles and settings.
//
// The new contents go to a temporary file beside the target, are flushed to
// storage, and are then installed over the target. With keepBackup the
// previous contents are first copied to "<name>.bak", so at every step at
// least one complete copy exists on disk.
//
// Some platforms (devkitPro newlib on Switch, reportedly Vita) refuse to
// rename over an existing file. There the target is first renamed to
// "<name>.old"; a stop before the new file is installed leaves that copy,
// which restoreInterruptedReplace() moves back into place.
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace seraph {
// The time in a temporary file's name, in digits. The Xbox 360's hard disk
// takes names of 42 characters at most, so it gets three digits there; one
// program writes at a time, and a number that counts up follows the time.
inline std::string temporaryStamp() {
    auto time=std::chrono::steady_clock::now().time_since_epoch().count();
#ifdef __XSDK__
    time=time/1000000%1000;
#endif
    return std::to_string(time);
}
struct ReplaceOptions {
    bool keepBackup=false;
};
std::filesystem::path replaceBackupPath(const std::filesystem::path& target);
// Write `size` bytes and install them at `target`. Throws std::runtime_error with
// `what` as the message prefix on any failure; the previous file is then intact.
void replaceFileContents(const std::filesystem::path& target,const void* data,std::size_t size,
    ReplaceOptions options={},const std::string& what="File");
inline void replaceFileContents(const std::filesystem::path& target,const std::string& text,
    ReplaceOptions options={},const std::string& what="File") {
    replaceFileContents(target,text.data(),text.size(),options,what);
}
inline void replaceFileContents(const std::filesystem::path& target,const std::vector<std::uint8_t>& bytes,
    ReplaceOptions options={},const std::string& what="File") {
    replaceFileContents(target,bytes.data(),bytes.size(),options,what);
}
// Install an already written, closed temporary file. Returns false (and removes
// the temporary) instead of throwing; for callers that treat failure as soft.
bool commitReplacement(const std::filesystem::path& temporary,const std::filesystem::path& target,
    ReplaceOptions options={}) noexcept;
// If an earlier replace was interrupted after removing `target`, restore it from
// its backup. Returns true when `target` exists afterwards.
bool restoreInterruptedReplace(const std::filesystem::path& target) noexcept;

// Test seams. A fault hook runs after each step and may throw to simulate the
// process stopping there; nothing after the throw runs, not even cleanup.
// targetRemoved: the console fallback has moved the old file aside.
enum class ReplaceStep {temporaryWritten,backupWritten,targetRemoved,installed};
void setReplaceFaultForTesting(std::function<void(ReplaceStep)> hook);
// Emulate platforms whose rename refuses an existing destination.
void setRenameRefusesExistingForTesting(bool refuse);
}
