#pragma once
#include "field_story.h"
#include <memory>

namespace seraph {
// Native FFSeraph RPG saves (*.ffsave). Unlike StoryCheckpoint (*.ffs), which
// replays a whole input journal, this file holds the persistent game state
// itself and loads in time independent of play length. Specification:
// docs/NATIVE_SAVES.md. A load follows the original init_load (ModeInit
// 0x10001): scratch banks clear and the saved map loads at the saved spot, so
// every script stack starts empty, exactly as the retail Save/Load does.
inline constexpr std::uint16_t nativeSaveFormat=1;
inline constexpr const char* nativeSaveExtension=".ffsave";
inline constexpr std::size_t nativeSaveMaxBytes=4*1024*1024;
enum class NativeSaveKind:std::uint8_t {normal=0,quick=1};
// A chunk this build does not interpret. Optional ones are preserved by tools;
// a required one makes the file unloadable here (it needs a newer FFSeraph).
struct NativeSaveChunk {
    std::array<char,4> id{};
    std::uint32_t flags=0;
    std::vector<std::uint8_t> data;
};
struct NativeSaveMember {
    int id=0;
    MemberStatusImage image;
};
struct NativeMapEntry {
    std::array<std::int32_t,6> request{};
    std::uint32_t generation=0;
    std::array<std::uint32_t,4> flags0{};
    std::array<std::int32_t,128> vars0{};
    std::uint32_t appearanceObservers=0;
    std::uint32_t battleResultFlags=0;
    std::int32_t musicBank=0,musicId=0;
    std::uint32_t musicStarted=0;
    std::optional<std::uint32_t> musicStoppedAt;
};
struct NativeFieldActorResume {
    FieldActor actor;
    std::array<std::int32_t,32> commands{};
    int image=-1,palette=0;
    FieldActorAnimationState clock;
};
struct NativeFieldResume {
    int lookActorSlot=0,controlMember=-1;
    std::vector<NativeFieldActorResume> actors;
};
// The custom game a save belongs to (required GAME chunk; game_card.h). Saves
// of Final Fantasy Dimensions have none and stay as they always were.
struct NativeSaveGame {
    static constexpr std::size_t textLimit=200;
    std::string id,ruleset="ffd",title,version; // title and version are for display
    std::uint32_t saves=1;                      // the maker raises it when old saves cannot go on
};
// The game data a save was made with, or that is selected now.
// replayFingerprint(): storyReplayDataFingerprint, the byte-level identity (META).
// content: storyGameDataContent, the layout- and audio-encoding-independent
//          identity of docs/NATIVE_SAVE_IDENTITY.md (optional GDID chunk).
struct GameDataIdentity {
private:
    mutable std::uint64_t replay_=0;
    mutable std::function<std::uint64_t()> readReplay_;
public:
    std::optional<std::uint64_t> content;
    std::optional<NativeSaveGame> game; // the custom game this data belongs to
    GameDataIdentity()=default;
    GameDataIdentity(std::uint64_t replayFingerprint):replay_(replayFingerprint){}
    GameDataIdentity(std::uint64_t replayFingerprint,std::uint64_t contentIdentity):replay_(replayFingerprint),content(contentIdentity){}
    GameDataIdentity(std::uint64_t contentIdentity,std::function<std::uint64_t()> readReplay)
        :readReplay_(std::move(readReplay)),content(contentIdentity){}
    std::uint64_t replayFingerprint() const {
        if(readReplay_){
            replay_=readReplay_();
            readReplay_=nullptr;
        }
        return replay_;
    }
};
struct NativeSaveState {
    // META
    NativeSaveKind kind=NativeSaveKind::normal;
    std::string engine;                      // Creating FFSeraph version (informational).
    std::uint64_t gameData=0;                // storyReplayDataFingerprint: gameplay-data compatibility.
    std::optional<std::uint64_t> gameDataContent; // Optional GDID: content identity (GameDataIdentity).
    std::optional<NativeSaveGame> game;      // GAME (required when present): a custom game's save.
    std::uint64_t artwork=0;                 // storyAssetFingerprint: informational artwork identity.
    std::uint64_t savedAt=0;                 // Unix seconds.
    std::uint32_t frames=0;                  // FieldStoryRuntime::frame (30 Hz play counter).
    std::int32_t map=-1,layer=0,x=0,y=0,direction=0,facing=0;
    std::uint32_t debugProfile=0;
    std::string leader;                      // Display only.
    std::optional<int> mapNameId;             // Optional MPNM chunk, display only.
    // ASST (required when present): opt-in gameplay assists {encounters, text}
    // that were active; present once a session used any, so the save is never
    // shown or replayed as original-exact. Older builds refuse it.
    std::optional<std::array<std::int32_t,2>> assists;
    StoryBoosts boosts; // In ASST version 2; written only when any is on.
    std::optional<NativeMapEntry> mapEntry;   // Recovery before a fresh field transition.
    std::optional<NativeFieldResume> fieldResume; // Idle suspend, with logical actor ownership.
    // Required SUSP chunk: a versioned bounded session continuation owned by
    // story_save. Persistent chunks are its native anchor, not its endpoint.
    // Ordinary init_load must refuse this file rather than discard the session.
    std::optional<std::string> suspend;
    // BANK: event VM banks that survive init_load (banks 0 and work 0..31 are scratch).
    std::int32_t basePage=0,page=0,story=0,language=1,messageBank=0;
    std::array<std::array<std::uint32_t,16>,6> flags1{},flags3{};
    std::array<std::uint32_t,3> flags2{};
    std::array<std::uint32_t,6> flags4{};
    std::uint32_t flags5=0;
    std::array<std::array<std::int32_t,80>,6> vars1{};
    std::array<std::int32_t,24> vars3{};
    std::array<std::array<std::int32_t,8>,6> vars4{};
    // BAGS / GILS / PRTY
    std::uint32_t activeBag=0;
    std::array<std::array<std::int32_t,640>,3> counts{},slots{};
    std::uint32_t walletSide=0;
    std::array<std::int32_t,3> wallets{}; // The third wallet is stored in BAG3 when needed.
    std::uint32_t activeParty=0;
    std::array<std::array<int,8>,3> groups{};
    // MEMB / NAME
    std::vector<NativeSaveMember> members;
    std::vector<std::string> names;
    // PERS: BattlePersistentState scalars owned across battles and maps.
    std::uint32_t learnedJobs=0;
    std::array<std::int32_t,10> config{}; // active,battleSpeed,messageSpeed,commandMemory,bgm,se,movement,cursor,fixScreen,soundtrack
    std::array<std::array<std::uint8_t,16>,3> sharedAbilities{};
    std::array<std::array<std::uint8_t,32>,3> sharedMagic{};
    std::uint32_t entryMembers=0; // ENTR (required when present): op 0x14's entry bits, GameClass+0x2172c.
    std::uint32_t bagSide=0;
    std::array<std::int32_t,5> recollect{};
    std::array<std::int32_t,3> rates{}; // experience, gil, AP
    // WRLD
    std::optional<std::array<std::int32_t,4>> dungeon;
    std::array<std::int32_t,3> miniMapOptions{}; // FieldInitWork::miniMap[2..4], preserved by InitMiniMap.
    // RAND
    std::array<std::uint32_t,PortableMt19937::stateSize> random{};
    std::uint32_t randomIndex=PortableMt19937::stateSize,randomDraws=0;
    std::uint64_t battleRandomUsed=0;
    // PROF: behaviour profiles that older replay journals adopted.
    bool legacyFrequencyWaits=false,legacyRelativeWaits=false,legacyTeleport=false;
    std::vector<NativeSaveChunk> extensions;
};
struct NativeSaveSummary {
    bool suspended=false;
    NativeSaveKind kind=NativeSaveKind::normal;
    std::string engine,leader;
    std::uint64_t gameData=0,savedAt=0;
    std::optional<std::uint64_t> gameDataContent;
    std::optional<NativeSaveGame> game;
    std::uint32_t frames=0,debugProfile=0;
    bool assisted=false; // ASST present: shown on save cards.
    int map=-1;
    std::optional<int> mapNameId;
    std::array<std::optional<NativeSaveMember>,5> party;
    int gil=0,story=0;
};
// Safe-point predicate. Empty when the runtime is at a stable field state that
// a native save can represent; otherwise the reason it cannot be saved now.
std::string nativeSaveBlocker(const FieldStoryRuntime&);
NativeSaveState captureNativeSave(const FieldStoryRuntime&,NativeSaveKind,const GameDataIdentity& gameData,std::uint64_t artwork,std::uint64_t savedAt);
NativeSaveState captureNativeFieldResume(const FieldStoryRuntime&,NativeSaveKind,const GameDataIdentity& gameData,std::uint64_t artwork,std::uint64_t savedAt);
bool nativeMapEntryReady(const FieldStoryRuntime&);
NativeSaveState captureNativeMapEntry(const FieldStoryRuntime&,std::uint64_t savedAt);
std::vector<std::uint8_t> encodeNativeSave(const NativeSaveState&);
NativeSaveState decodeNativeSave(const std::vector<std::uint8_t>&);
NativeSaveSummary decodeNativeSaveSummary(const std::vector<std::uint8_t>&);
NativeSaveState readNativeSave(const std::filesystem::path&,bool* recovered=nullptr);
NativeSaveSummary readNativeSaveSummary(const std::filesystem::path&);
// LAN transfer is limited to player save files. Reading here leaves the
// source and its recovery copies exactly as they are.
std::vector<std::uint8_t> readNativeSaveTransfer(const std::filesystem::path&);
NativeSaveState decodeNativeSaveTransfer(const std::vector<std::uint8_t>&);
// Reads fall back to "<name>.bak" when the file is missing, torn or damaged.
// Saves are written with that backup; see file_replace.h.
bool nativeSaveExists(const std::filesystem::path&);
bool nativeSaveGameDataCompatible(std::uint64_t saved,std::uint64_t selected);
// A save loads when its content identity equals the selected one (both new
// builds), or its byte-level identity is compatible (older saves and builds).
// That is Final Fantasy Dimensions' rule. A custom game's save loads in its own
// game whatever its maker changed since, as long as the saves number is the
// same; it never loads elsewhere, and no other save loads there. A suspended
// session replays input, so it needs the very same data in both cases.
bool nativeSaveGameDataCompatible(const NativeSaveState& saved,const GameDataIdentity& selected);
bool nativeSaveGameDataCompatible(const NativeSaveSummary& saved,const GameDataIdentity& selected);
// Why a save does not load, for the player; empty when it does.
std::string nativeSaveGameDataProblem(const NativeSaveState& saved,const GameDataIdentity& selected);
std::string nativeSaveGameDataProblem(const NativeSaveSummary& saved,const GameDataIdentity& selected);
// Whether the data is the very data of the save (the rule above without the game).
bool nativeSaveSameGameData(const NativeSaveState& saved,const GameDataIdentity& selected);
// Makes a custom game's save from an earlier version the anchor of what is
// played now: `loaded` is the runtime loadNativeSave has just built from it.
void adoptNativeSaveGameData(NativeSaveState& saved,const FieldStoryRuntime& loaded,const GameDataIdentity& selected);
// "Resume on launch": the most recently saved file among the candidates that
// reads intact, belongs to the selected game data and is not a debug save.
// Missing or unreadable candidates are skipped. Ties keep the earlier path.
std::optional<std::filesystem::path> newestResumableNativeSave(
    const std::vector<std::filesystem::path>& candidates,const GameDataIdentity& selected);
// Temporary file plus atomic replacement; a failed write keeps the old file.
void writeNativeSave(const std::filesystem::path&,const NativeSaveState&);
// Canonical persistent-gameplay fingerprint: FNV-1a over the encoded
// persistent chunks only (no timestamp, engine string or artwork identity).
std::uint64_t nativePersistentFingerprint(const NativeSaveState&);
// The same fingerprint for a live runtime at any moment (no safe-point gate),
// for regression comparisons of continued gameplay.
std::uint64_t nativeRuntimeFingerprint(const FieldStoryRuntime&);
// Read persistent values at a verified endpoint, including during battle.
// This projection is for inspection and does not authorize a field save.
NativeSaveState inspectNativeRuntime(const FieldStoryRuntime&,std::uint64_t gameData);
// Builds and verifies a fresh candidate. Never touches any live runtime: the
// caller publishes the result only after this returns.
std::unique_ptr<FieldStoryRuntime> loadNativeSave(const NativeSaveState&,const std::filesystem::path& root,
    const std::function<void(FieldStoryRuntime&)>& configure,const GameDataIdentity& gameData);
}
