#pragma once
#include "field_story.h"
#include "native_save.h"
#include <memory>

namespace seraph {
// PC session checkpoints reconstruct the real runtime from its seed and input
// journal. No pointers, resource owners or original Android save data are dumped.
inline constexpr const char* checkpointRuntime="0.3.10";
// Archived runtimes a checkpoint may carry besides the current one: 0.1.97 through this
// patch, without 0.1.176 (absent from the per-version lists this range replaces). Raise the
// last patch to the outgoing version whenever checkpointRuntime changes.
inline constexpr int checkpointFirstArchivedPatch=97,checkpointLastArchivedPatch=333,checkpointAbsentPatch=176;
inline constexpr std::uint64_t storyFixedWidth10Layout=10;
inline constexpr std::uint64_t storyWindows16Layout=3088041598417776957ULL;
void configureStoryWindows16(FieldStoryRuntime&);
void configureStoryFixedWidth10(FieldStoryRuntime&);
int ownGameTextWidth(const std::string& text); // for games with a card (docs/GAME_LIBRARY.md)
bool storyCheckpointRuntimeSupported(const std::string& runtime);
struct StoryInput {
    // Menu kinds retain their historical capabilities. New openings explicitly
    // record functional Items, Magic and Equipment, even in older journals.
    enum class Kind {tick,name,restore,scroll,fieldMenu,fieldMenuItems,fieldMenuMagic,fieldMenuEquipment,debugProfileSolNacht,fieldMenuEquipmentAuto,debugDragoonLoadout,debugMemorandomLoadout,actorFrequencyWaitProfile,fieldMenuSystem,menuHostAcknowledgement,menuSoundtrack,fieldMenuFormation,fieldMenuAbility,fieldMenuJob,actorRelativeWaitProfile,fieldTeleportProfile,fieldMenuRest,battleEffectAnchorProfile,chapterGateProfile,battlePointer,scriptButton,weaponFlagsProfile,actorLongWaitProfile,mapFlagsProfile,clearSaveResult,
        assists, // assists: amount = encounters | text << 4 (FieldStoryRuntime::Assists).
        boost};  // boost: amount = StoryBoosts::input(id, value).
    Kind kind=Kind::tick;
    std::uint32_t keys=0;
    bool confirm=false;
    int amount=0;
    std::string text;
    unsigned repeat=1;
};
class StoryJournal {
public:
    std::vector<StoryInput> inputs;
    unsigned ticks=0;
    void append(const StoryInput&);
    void clear(){inputs.clear();ticks=0;}
};
FieldDispatch applyStoryInput(FieldStoryRuntime&,const StoryInput&);
std::uint64_t storyStateFingerprint(const FieldStoryRuntime&);
std::uint64_t storyAssetFingerprint(const std::filesystem::path&);
std::uint64_t storyReplayDataFingerprint(const std::filesystem::path&);
// Content-based identity (GDID chunk); see docs/NATIVE_SAVE_IDENTITY.md.
std::uint64_t storyGameDataContent(const std::filesystem::path&);
// The same, reporting (files done, files listed) before each listed file and at the end.
using ContentProgress=std::function<void(std::size_t,std::size_t)>;
std::uint64_t storyGameDataContent(const std::filesystem::path&,const ContentProgress&);
// Both identities of one game-data folder, as saves record and compare them.
GameDataIdentity storyGameDataIdentity(const std::filesystem::path&);

// A short input suffix from a known native load, optionally with an armed
// retail encounter. The saved endpoint is verified before it becomes live.
struct StorySuspend {
    static constexpr unsigned maxInputs=12000;
    NativeSaveState anchor;
    std::string runtime=checkpointRuntime;
    int formation=-1,background=0;
    StoryJournal journal;
    std::uint64_t layout=0,state=0;
    unsigned frame=0;
    int map=-1;
};
struct SuspendRecording {
    StorySuspend save;
    unsigned actions=0;

    void append(const StoryInput& input) {
        if(actions<StorySuspend::maxInputs){save.journal.append(input);++actions;}
        else actions=StorySuspend::maxInputs+1;
    }
};
std::unique_ptr<FieldStoryRuntime> loadStorySuspendAnchor(const StorySuspend&,const std::filesystem::path&,
    const std::function<void(FieldStoryRuntime&)>&,const GameDataIdentity& gameData);
StorySuspend readStorySuspend(const std::filesystem::path&);
// Unified FFSV container: native persistent anchor plus required SUSP continuation.
StorySuspend storySuspendFromNativeSave(NativeSaveState);
void writeNativeStorySuspend(const std::filesystem::path&,const StorySuspend&);
// Historical text writer retained for fixtures/tools; new frontend captures use FFSV.
void writeStorySuspend(const std::filesystem::path&,const StorySuspend&);
class StorySuspendReplay {
    StorySuspend save_;
    std::unique_ptr<FieldStoryRuntime> candidate_;
    std::size_t index_=0;
    unsigned repetition_=0;
public:
    // Player loads select a known layout from the session, never an arbitrary ID.
    StorySuspendReplay(StorySuspend,const std::filesystem::path&,const GameDataIdentity&);
    StorySuspendReplay(StorySuspend,const std::filesystem::path&,
        const std::function<void(FieldStoryRuntime&)>&,const GameDataIdentity& gameData,std::uint64_t layout);
    bool step(unsigned maxActions=256);
    std::unique_ptr<FieldStoryRuntime> take(bool verify=true);
    StorySuspend releaseSave(){return std::move(save_);}
};
struct StoryCheckpoint {
    std::string runtime=checkpointRuntime;
    std::uint64_t assets=0,layout=0,state=0,savedAt=0;
    std::optional<std::uint64_t> replayData;
    std::uint32_t seed=0x53455241;
    unsigned frame=0,generation=0;
    int map=-1;
    std::string boundary;
    StoryJournal journal;
};
bool storyReplayAssetsMatch(const StoryCheckpoint&,std::uint64_t selected,std::optional<std::uint64_t> replayData);
StoryCheckpoint readStoryCheckpoint(const std::filesystem::path&);
void writeStoryCheckpoint(const std::filesystem::path&,const StoryCheckpoint&);
// Owns a candidate until all actions and the final state have been verified.
// A failed/cancelled load never replaces the running session.
class StoryReplay {
    StoryCheckpoint checkpoint_;
    std::uint64_t selectedAssets_;
    std::optional<std::uint64_t> selectedReplayData_;
    std::unique_ptr<FieldStoryRuntime> candidate_;
    std::size_t index_=0;
    unsigned repetition_=0,completed_=0;
    std::string boundary_;
    bool ready_=false;
    bool autoTargetCompatibility_=false,autoCommandCompatibility_=false;
    bool legacy_=false,legacyInputBoundary_=false,rebuildingPrefix_=false,versionUpgrade_=false,consumableCompatibility_=false,basicStatusCompatibility_=false,sleepIntervalCompatibility_=false;
    bool legacyFrequencyJournal_=false;
    bool legacyRelativeJournal_=false;
    bool legacyTeleportJournal_=false;
    bool legacyAnchorJournal_=false;
    bool legacyChapterGateJournal_=false;
    bool legacyWeaponFlagsJournal_=false;
    bool legacyActorLongWaitJournal_=false;
    bool legacyMapFlagsJournal_=false;
    bool systemMessageCompatibility_=false;
    bool weaponStatusCompatibility_=false;
    bool mapOverheadCompatibility_=false;
    bool battleVariableTextCompatibility_=false,staticCursePaletteCompatibility_=false;
    bool battleScriptScalarCompatibility_=false,battleScriptFormulaCompatibility_=false;
    bool battleScriptEscapeCompatibility_=false;
    std::filesystem::path root_;
    std::function<void(FieldStoryRuntime&)> configure_;
public:
    StoryReplay(StoryCheckpoint,std::uint64_t assets,std::uint64_t layout,
        const std::filesystem::path&,const std::function<void(FieldStoryRuntime&)>&,
        std::optional<std::uint64_t> replayData={});
    bool step(unsigned maxActions=256);
    unsigned completed()const{return completed_;}
    unsigned total()const{return checkpoint_.journal.ticks;}
    const StoryCheckpoint& checkpoint()const{return checkpoint_;}
    std::unique_ptr<FieldStoryRuntime> take();
};
}
