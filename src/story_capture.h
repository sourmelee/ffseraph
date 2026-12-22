#pragma once
#include "story_save.h"

namespace seraph {
struct StoryCaptureConfig {
    std::filesystem::path directory,assets;
    std::uint64_t layout=0;
    // Identities the caller already knows (a checked device package). The
    // writer measures any that are missing from the game data, once.
    std::optional<std::uint64_t> knownAssets,knownReplay,knownContent;
    unsigned interval=900,recentSlots=3,stopSlots=5;
    bool portable=false;
    bool nativeRecovery=false;
    // Legacy Replay States (*.ffs): rolling recent captures and the .ffs
    // members of stop bundles. Off everywhere since H3 (.ffsave only); kept
    // so the regression tests can still exercise the historical writer.
    bool legacyReplayStates=false;
};
struct StoryCaptureStatus {
    std::string warning;
    std::filesystem::path lastReport;
    unsigned queued=0,droppedRecent=0;
    bool busy=false;
};
enum class StoryStopKind {runtime,display,pendingService,host};
// Desktop evidence only. No owner pointers/callbacks cross to the writer thread.
// Failure to retain evidence never changes the gameplay error or running state.
class StoryCapture {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    explicit StoryCapture(StoryCaptureConfig);
    ~StoryCapture();
    StoryCapture(const StoryCapture&)=delete;
    StoryCapture& operator=(const StoryCapture&)=delete;
    void startSession(const FieldStoryRuntime&,const StoryJournal&,std::uint32_t seed);
    void startNativeSession();
    void startNativeSession(const FieldStoryRuntime&,const StorySuspend&);
    void attempting(const StoryInput&);
    void succeeded(const FieldStoryRuntime&,const StoryJournal&);
    void stopped(const FieldStoryRuntime&,const StoryJournal&,const std::string& reason,
        StoryStopKind,const std::string& diagnostic);
    StoryCaptureStatus status()const;
    void flush(); // Tests/shutdown only; live input never waits for disk I/O.
};
// Only completed recovery bundles are offered by the launcher.
// Accepts recoveries whose content identity matches, or whose original
// fingerprint is compatible (see nativeSaveGameDataCompatible).
std::optional<std::filesystem::path> latestNativeRecovery(const std::filesystem::path&,const GameDataIdentity& gameData);
}
