#include "player_update.h"
#include "release_update.h"

#include <SDL.h>
#include <array>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <future>
#include <random>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#elif defined(__ANDROID__)
#include <jni.h>
#else
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <stdio.h>
#elif defined(__FreeBSD__)
#include <sys/types.h>
#include <sys/sysctl.h>
#endif
extern char** environ;
#endif

namespace seraph {
namespace {
namespace fs = std::filesystem;

struct Target { const char* platform; const char* suffix; };
Target target() {
#ifdef SERAPH_ROCKNIX_R36S
    return {"ROCKNIX-R36S-arm64", "-game-update"};
#elif defined(__ANDROID__)
#if defined(__aarch64__) || defined(__arm__)
    return {"Android-arm", ".apk"};
#else
    return {"Android-intel", ".apk"};
#endif
#elif defined(_WIN32)
#if defined(_M_ARM64) || defined(__aarch64__)
    return {"Windows-arm64", "-game-update.exe"};
#elif defined(_M_X64) || defined(__x86_64__)
    return {"Windows-x64", "-game-update.exe"};
#else
    return {"Windows-x86", "-game-update.exe"};
#endif
#elif defined(__APPLE__)
#if defined(__aarch64__) || defined(__arm64__)
    return {"macOS-arm64", ".zip"};
#else
    return {"macOS-x86_64", ".zip"};
#endif
#elif defined(__linux__) && defined(__aarch64__)
    return {"Linux-arm64", "-game-update"};
#elif defined(__linux__) && defined(__x86_64__)
    return {"Linux-x86_64", "-game-update"};
#elif defined(__FreeBSD__) && defined(__aarch64__)
    return {"FreeBSD-arm64", "-game-update"};
#elif defined(__FreeBSD__) && defined(__x86_64__)
    return {"FreeBSD-x86_64", "-game-update"};
#elif defined(__FreeBSD__) && defined(__i386__)
    return {"FreeBSD-x86", "-game-update"};
#else
    return {"", ""};
#endif
}

struct Scratch {
    fs::path path;
    explicit Scratch(const fs::path& parent) {
        std::random_device random;
        const auto candidate = parent / ("ffseraph-update-" + std::to_string(random()) + "-" + std::to_string(random()));
        if (!fs::create_directory(candidate)) throw std::runtime_error("Could not create update folder.");
        path = candidate;
    }
    ~Scratch() {
        std::error_code ignored;
        if (!path.empty()) fs::remove_all(path, ignored);
    }
    Scratch(const Scratch&) = delete;
    Scratch& operator=(const Scratch&) = delete;
};

std::string read(const fs::path& file) {
    std::ifstream input(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

#ifdef __ANDROID__
std::string javaUpdate(const char* method, const std::string& value,
    const fs::path& file = {}, int limit = 0) {
    auto* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if (!env || env->PushLocalFrame(12) < 0) throw std::runtime_error("Android updater is unavailable.");
    struct Frame { JNIEnv* env; ~Frame() { env->PopLocalFrame(nullptr); } } frame{env};
    auto activity = static_cast<jobject>(SDL_AndroidGetActivity());
    if (!activity) throw std::runtime_error("Android activity is unavailable.");
    const auto type = env->GetObjectClass(activity);
    const auto signature = limit ? "(Ljava/lang/String;Ljava/lang/String;I)Ljava/lang/String;" :
        "(Ljava/lang/String;)Ljava/lang/String;";
    const auto call = env->GetMethodID(type, method, signature);
    if (!call) {
        env->ExceptionClear();
        throw std::runtime_error("Android updater is unavailable.");
    }
    const auto text = env->NewStringUTF(value.c_str());
    const auto result = static_cast<jstring>(limit ?
        env->CallObjectMethod(activity, call, text, env->NewStringUTF(file.string().c_str()), limit) :
        env->CallObjectMethod(activity, call, text));
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        throw std::runtime_error("Android could not complete the update.");
    }
    if (!result) throw std::runtime_error("Android could not complete the update.");
    const auto* utf = env->GetStringUTFChars(result, nullptr);
    if (!utf) throw std::runtime_error("Android could not read the update result.");
    std::string output(utf);
    env->ReleaseStringUTFChars(result, utf);
    return output;
}
#elif defined(_WIN32)
std::wstring quoted(const std::wstring& argument) {
    std::wstring result = L"\"";
    std::size_t slashes = 0;
    for (wchar_t c : argument) {
        if (c == L'\\') { ++slashes; continue; }
        result.append(c == L'"' ? 2 * slashes + 1 : slashes, L'\\');
        slashes = 0;
        result.push_back(c);
    }
    result.append(2 * slashes, L'\\');
    return result + L'"';
}

void run(const fs::path& program, const std::vector<std::wstring>& args) {
    auto command = quoted(program.wstring());
    for (const auto& arg : args) command += L" " + quoted(arg);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE,
        CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
        throw std::runtime_error("Windows could not start curl.");
    CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD status = 1;
    GetExitCodeProcess(process.hProcess, &status);
    CloseHandle(process.hProcess);
    if (status != 0) throw std::runtime_error("The update download failed.");
}

fs::path curlPath() {
    wchar_t windows[MAX_PATH];
    if (!GetWindowsDirectoryW(windows, MAX_PATH)) throw std::runtime_error("Windows directory is unavailable.");
    const fs::path root(windows);
    const auto native = root / "Sysnative" / "curl.exe";
    return fs::exists(native) ? native : root / "System32" / "curl.exe";
}
#else
void run(const std::string& program, const std::vector<std::string>& args, const fs::path& output = {}) {
    std::vector<char*> argv{const_cast<char*>(program.c_str())};
    for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
    argv.push_back(nullptr);
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions) != 0) throw std::runtime_error("Could not prepare update command.");
    int status = posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    if (!status && !output.empty())
        status = posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, output.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    pid_t pid{};
    if (!status) status = posix_spawn(&pid, program.c_str(), &actions, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    if (status) throw std::runtime_error("Could not run " + program + ".");
    pid_t ended;
    do { ended = waitpid(pid, &status, 0); } while (ended < 0 && errno == EINTR);
    if (ended != pid || !WIFEXITED(status) || WEXITSTATUS(status))
        throw std::runtime_error("Update command failed: " + program + ".");
}
#endif

void fetch(const std::string& url, const fs::path& output, std::uint64_t limit, bool metadata) {
#ifdef __ANDROID__
    (void)metadata;
    const auto error = javaUpdate("fetchUpdateFile", url, output, static_cast<int>(limit));
    if (!error.empty()) throw std::runtime_error(error);
#else
    const std::vector<std::string> arguments{"-q", "--fail", "--silent", "--show-error", "--location",
        "--max-redirs", "4", "--proto", "=https", "--proto-redir", "=https",
        "--connect-timeout", "4", "--max-time", metadata ? "8" : "120",
        "--max-filesize", std::to_string(limit), "--user-agent", "FFSeraph/" SERAPH_RELEASE_VERSION,
        url};
#ifdef _WIN32
    std::vector<std::wstring> wide;
    for (const auto& arg : arguments) wide.emplace_back(arg.begin(), arg.end());
    wide.insert(wide.end(), {L"--output", output.wstring()});
    run(curlPath(), wide);
#else
    auto args = arguments;
    args.insert(args.end(), {"--output", output.string()});
#ifdef __FreeBSD__
    const std::string curl = "/usr/local/bin/curl"; // the package; the base system has none
    if (!fs::exists(curl)) throw std::runtime_error("Updates need curl: run pkg install curl.");
    run(curl, args);
#else
    run("/usr/bin/curl", args);
#endif
#endif
#endif
    if (fs::file_size(output) > limit) throw std::runtime_error("The update exceeds the expected size.");
}

std::string sha256(const fs::path& file) {
#ifdef __ANDROID__
    return javaUpdate("hashUpdateFile", file.string());
#elif defined(_WIN32)
    struct Hash {
        BCRYPT_ALG_HANDLE algorithm{};
        BCRYPT_HASH_HANDLE handle{};
        ~Hash() { if (handle) BCryptDestroyHash(handle); if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0); }
    } hash;
    if (BCryptOpenAlgorithmProvider(&hash.algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0 ||
        BCryptCreateHash(hash.algorithm, &hash.handle, nullptr, 0, nullptr, 0, 0) < 0)
        throw std::runtime_error("Could not start the SHA-256 check.");
    std::ifstream input(file, std::ios::binary);
    std::vector<unsigned char> buffer(65536);
    while (input.read(reinterpret_cast<char*>(buffer.data()), buffer.size()) || input.gcount()) {
        if (BCryptHashData(hash.handle, buffer.data(), static_cast<ULONG>(input.gcount()), 0) < 0)
            throw std::runtime_error("Could not hash the update.");
    }
    std::array<unsigned char, 32> digest{};
    if (!input.eof() || BCryptFinishHash(hash.handle, digest.data(), digest.size(), 0) < 0)
        throw std::runtime_error("Could not verify the update.");
    std::string result;
    const auto hex = "0123456789abcdef";
    for (auto byte : digest) { result.push_back(hex[byte >> 4]); result.push_back(hex[byte & 15]); }
    return result;
#else
    const auto output = file.parent_path() / "digest.txt";
#ifdef __APPLE__
    run("/usr/bin/shasum", {"-a", "256", file.string()}, output);
#elif defined(__FreeBSD__)
    run("/sbin/sha256", {"-q", file.string()}, output);
#else
    run("/usr/bin/sha256sum", {file.string()}, output);
#endif
    return read(output).substr(0, 64);
#endif
}

fs::path scratchParent() {
#ifdef __ANDROID__
    const auto path = javaUpdate("updateCachePath", "");
    if (path.empty()) throw std::runtime_error("Android update folder is unavailable.");
    return fs::path(path);
#else
    return fs::temp_directory_path();
#endif
}

void install(const fs::path& file) {
#ifdef __ANDROID__
    const auto error = javaUpdate("installUpdateFile", file.string());
    if (!error.empty()) throw std::runtime_error(error);
#elif defined(__APPLE__)
    std::vector<char> image(4096);
    auto size = static_cast<std::uint32_t>(image.size());
    if (_NSGetExecutablePath(image.data(), &size) != 0) throw std::runtime_error("Could not find FFSeraph.app.");
    const auto executable = fs::canonical(image.data());
    const auto app = executable.parent_path().parent_path().parent_path();
    if (app.extension() != ".app" || executable.filename() != "FFSeraphGame")
        throw std::runtime_error("Install the new FFSeraph.app from GitHub for this build.");
    Scratch stage(app.parent_path());
    run("/usr/bin/ditto", {"-x", "-k", file.string(), stage.path.string()});
    const auto next = stage.path / "FFSeraph.app";
    run("/usr/bin/codesign", {"--verify", "--deep", "--strict", next.string()});
    if (renameatx_np(AT_FDCWD, app.c_str(), AT_FDCWD, next.c_str(), RENAME_SWAP) != 0)
        throw std::runtime_error("Could not replace the app bundle. Check its folder permissions.");
    stage.path.clear(); // Keep the previous bundle.
#else
#ifdef _WIN32
    std::vector<wchar_t> path(32768);
    const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length >= path.size()) throw std::runtime_error("Could not find the game executable.");
    const fs::path executable(path.data());
    if (executable.filename() != L"FFSeraphGame.exe")
        throw std::runtime_error("Use the portable FFSeraphGame.exe to install this update.");
#else
#ifdef __FreeBSD__
    int name[4]{CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1};
    std::vector<char> image(4096);
    auto length = image.size();
    if (sysctl(name, 4, image.data(), &length, nullptr, 0) != 0)
        throw std::runtime_error("Could not find the game executable.");
    const auto executable = fs::canonical(image.data());
#else
    const auto executable = fs::canonical("/proc/self/exe");
#endif
    if (executable.filename() != "FFSeraphGame")
        throw std::runtime_error("Use the portable FFSeraphGame to install this update.");
#endif
    Scratch stage(executable.parent_path());
    const auto next = stage.path / executable.filename();
    auto previous = executable;
    previous += ".previous";
#ifdef _WIN32
    fs::copy_file(file, next);
    if (!MoveFileExW(executable.c_str(), previous.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Could not set aside the old game. Check its folder permissions.");
    if (!MoveFileExW(next.c_str(), executable.c_str(), MOVEFILE_WRITE_THROUGH)) {
        if (!MoveFileExW(previous.c_str(), executable.c_str(), MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Could not restore the executable. The old game is in FFSeraphGame.exe.previous.");
        throw std::runtime_error("Could not install the new game executable.");
    }
#else
    const auto permissions = fs::status(executable).permissions() & fs::perms::all;
    const auto stageExecutable = [permissions](const fs::path& source, const fs::path& destination) {
        // On FAT and exFAT the mount controls permission bits and hard links
        // are unavailable. Copy bytes and keep the mode if it already matches.
        std::ifstream input(source, std::ios::binary);
        std::ofstream output(destination, std::ios::binary);
        output << input.rdbuf();
        output.close();
        if (!input || !output || fs::file_size(source) != fs::file_size(destination))
            throw std::runtime_error("Could not stage the game executable.");
        if ((fs::status(destination).permissions() & fs::perms::all) != permissions)
            fs::permissions(destination, permissions);
    };
    stageExecutable(file, next);
    stageExecutable(executable, stage.path / "previous");
    fs::rename(stage.path / "previous", previous);
    fs::rename(next, executable);
#endif
#endif
}

void verifyDownload(const fs::path& file, const ReleaseUpdate& offer) {
    if (fs::file_size(file) != offer.size || sha256(file) != offer.sha256)
        throw std::runtime_error("The update failed its SHA-256 check.");
}

template<class T> bool ready(const std::future<T>& future) {
    return future.valid() && future.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}
}

#ifdef SERAPH_TEST_UPDATE_INSTALL
void testUpdateInstall(const fs::path& executable) {
    Scratch stage(executable.parent_path());
    const auto payload = stage.path / "payload";
    {
        std::ofstream output(payload, std::ios::binary);
        output << "abc";
    }
    ReleaseUpdate offer{"v0.0.1", "payload", std::string(64, '0'), 3};
    bool rejected = false;
    try { verifyDownload(payload, offer); }
    catch (const std::exception&) { rejected = true; }
    if (!rejected) throw std::runtime_error("Updater accepted a wrong SHA-256.");
    offer.sha256 = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    verifyDownload(payload, offer);
    auto old = executable;
    old += ".previous";
    install(payload);
    if (read(executable) != "abc" || fs::file_size(old) <= 3)
        throw std::runtime_error("Updater did not replace the live executable and retain its backup.");
}
#endif

struct PlayerUpdate::State {
    std::future<std::optional<ReleaseUpdate>> check;
    std::future<std::unique_ptr<Scratch>> download;
    std::optional<ReleaseUpdate> accepted;
    std::string error;
};

PlayerUpdate::PlayerUpdate(bool enabled) {
    const auto build = target();
    if (!enabled || !*build.platform) return;
    state_ = std::make_shared<State>();
    state_->check = std::async(std::launch::async, [build] {
        try {
            Scratch stage(scratchParent());
            const auto response = stage.path / "releases.json";
            fetch(releaseApi, response, 2 * 1024 * 1024, true);
            return selectReleaseUpdate(read(response), SERAPH_RELEASE_VERSION, build.platform, build.suffix);
        } catch (const std::exception&) {
            return std::optional<ReleaseUpdate>{}; // Offline launches continue normally.
        }
    });
}

std::optional<UpdatePrompt> PlayerUpdate::nextPrompt() {
    if (!state_) return {};
    if (!state_->error.empty()) {
        std::string message;
        message.swap(state_->error);
        return UpdatePrompt{std::move(message), false, true};
    }
    if (ready(state_->download)) {
        try {
            auto files = state_->download.get();
            install(files->path / state_->accepted->asset);
#ifndef __ANDROID__
            return UpdatePrompt{"Update installed. Save your progress and restart FFSeraph."};
#endif
        } catch (const std::exception& e) {
            return UpdatePrompt{e.what(), false, true};
        }
    }
    if (!ready(state_->check)) return {};
    state_->accepted = state_->check.get();
    if (!state_->accepted) return {};
    return UpdatePrompt{"FFSeraph " + state_->accepted->tag + " is available.", true};
}

void PlayerUpdate::respond(bool install) {
    if (!state_ || !state_->accepted || state_->download.valid()) return;
    if (!install) {
        state_->accepted.reset();
        return;
    }
    try {
        state_->download = std::async(std::launch::async, [offer = *state_->accepted] {
            auto files = std::make_unique<Scratch>(scratchParent());
            const auto download = files->path / offer.asset;
            fetch(offer.downloadUrl(), download, offer.size, false);
            verifyDownload(download, offer);
            return files;
        });
    } catch (const std::exception& e) {
        state_->error = e.what();
    }
}

void PlayerUpdate::poll(SDL_Window* window) {
    const auto prompt = nextPrompt();
    if (!prompt) return;
    if (!prompt->offer) {
        SDL_ShowSimpleMessageBox(prompt->error ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION,
            "FFSeraph update", prompt->text.c_str(), window);
        return;
    }
    const std::string text = prompt->text + " Download and install it?";
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Later"},
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Install update"}
    };
    const SDL_MessageBoxData dialog{SDL_MESSAGEBOX_INFORMATION, window, "FFSeraph update", text.c_str(), 2, buttons, nullptr};
    int choice = 0;
    respond(SDL_ShowMessageBox(&dialog, &choice) == 0 && choice == 1);
}
}
