#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <array>
#include <optional>
#include <functional>
#include <limits>

namespace seraph {
// Runtime calculations use signed 32-bit int even on libraries where
// int32_t is a distinct 32-bit long. File fields keep their explicit widths.
static_assert(std::numeric_limits<int>::digits==31 && std::numeric_limits<int>::min()==INT32_MIN);
struct Unsupported : std::runtime_error { using std::runtime_error::runtime_error; };
// Observe every Bytes::load path (tests of the save game-data identity).
void setAssetReadObserver(std::function<void(const std::filesystem::path&)> observer);
struct Bytes {
    std::vector<std::uint8_t> data;
    static Bytes load(const std::filesystem::path& path);
    // One shared copy of a large game file that play reads again and again
    // (battle effects, text tables). The copy is read again if the file's
    // size or modification time changes.
    static std::shared_ptr<const Bytes> shared(const std::filesystem::path& path);
    void require(std::size_t at, std::size_t count) const;
    std::uint8_t u8(std::size_t at) const;
    std::uint16_t be16(std::size_t at) const;
    std::int32_t sbe16(std::size_t at) const;
    std::uint32_t be32(std::size_t at) const;
    std::uint32_t le32(std::size_t at) const;
};
struct ScriptEntry { std::size_t section, record, pc, sectionEnd; };
// StartBattleScript mode 100: bank LE pointer, script BE relative pointer, +8.
ScriptEntry mainEntry(const Bytes&, std::uint32_t bank, std::uint32_t script);
struct Formation { int script=0; bool autoOff=false; std::vector<int> enemyIds; std::vector<std::uint8_t> enemyFlags;
    std::vector<std::array<int,2>> enemyPositions;
    bool found=false;
    std::vector<std::array<int,3>> partyEntries; // slot, member, signed parameter.
};
Formation formation(const Bytes&, std::uint32_t bank, std::uint32_t id);
struct Monster { std::uint8_t level; std::int32_t maxHp; std::uint32_t initialStatus;
    std::int32_t modelId=0, modelVariant=0, modelSub=0;
};
// Animated enemy branch only; logical battle coordinates, before encounter/camera effects.
std::array<int,2> animatedEnemyBasePosition(const std::array<int,2>& formationPosition);
// DrawBtlBg steady scene, no shake/entry zoom. {x,y,width,height} on the 640x384 canvas.
std::array<int,4> battleBackgroundRect(int imageWidth,int imageHeight);
struct EnemyWaitState {
    std::uint32_t flagsB4=0,flagsB8=0,flagsBC=0,flagsC0=0;
    int baseSequence=0;
    bool locked=false,actionActive=false;
};
struct EnemyWaitAppearance { int sequence; bool flipX,animationFlag1f; };
// SetChrWaitAnim enemy selection only; effect allocation/release is separate.
std::optional<EnemyWaitAppearance> enemyWaitAppearance(const EnemyWaitState&);
struct SpriteRect { unsigned texture,x,y,width,height; };
std::vector<SpriteRect> battleSpriteFrames(const Bytes&,unsigned bank,unsigned entry);
struct AnimationPart { int sprite,x,y,flip; std::uint32_t color; float rotation; };
struct AnimationKey { int duration; std::vector<AnimationPart> parts; };
struct AnimationLoop { int start,end,limit; };
struct AnimationSequence { std::vector<AnimationKey> keys; std::vector<AnimationLoop> loops; };
struct BattleAnimation {
    std::vector<SpriteRect> frames;
    std::vector<unsigned> imageSlots;
    // Original header stores signed (resource group, entry) pairs, four bytes each.
    // imageSlots retains the group component for existing externally bound previews.
    std::vector<std::array<int,2>> imageReferences;
    std::vector<AnimationSequence> sequences;
};
BattleAnimation battleAnimation(const Bytes&,unsigned bank,unsigned entry);
BattleAnimation fieldAnimation(const Bytes&,unsigned entry);
std::size_t animationKeyAt(const AnimationSequence&,std::int32_t tick);
std::vector<std::optional<Monster>> monsters(const Bytes& boot);
struct StartingCharacter {
    std::vector<std::uint8_t> sourceName; // source encoding; localized names loaded separately
    std::array<std::uint8_t,2> rawIdentity;
    std::uint8_t job, level;
    std::array<std::uint8_t,7> attributes;
    std::uint8_t rawEquipmentFlag;
    std::array<std::uint16_t,5> equipment;
    std::uint8_t rawAbilityFlag;
    std::array<std::int32_t,6> abilities;
    std::array<std::uint8_t,6> rawAppearance;
};
struct StartingData {
    std::vector<StartingCharacter> characters;
    Bytes abilitySection; // retained source bytes
};
struct ScenarioStart {
    std::size_t sourceOffset=0;
    std::array<std::vector<std::uint8_t>,4> titles;
    std::array<std::uint8_t,18> metadata{};
    std::array<std::uint8_t,46> tail{};
    std::array<unsigned,2> leaders{};
    unsigned activeParty=0,beforeStory=0,tileX=0,tileY=0;
    int map=0;
};
std::vector<ScenarioStart> scenarioStarts(const Bytes& boot);
struct InitialParty {
    unsigned active=0;
    std::array<std::array<int,8>,3> groups{};
};
// Only InitGameData's party seed; field events and battle roster are not applied.
InitialParty scenarioInitialParty(const ScenarioStart&,std::size_t characterCount);
struct MapPackEntry { unsigned pack; int mapId; std::size_t offset,size; };
std::vector<MapPackEntry> mapPackIndex(const Bytes&);
Bytes mapPackChunk(const Bytes& pack,const MapPackEntry&);
struct FieldMapStart {
    int width,height,x,y;
    unsigned layer,direction;
    std::array<std::uint8_t,7> environment{};
    std::size_t afterSpawn=0;
};
// LoadMapInfo prefix through default spawn; rendering and trailing map options are separate.
FieldMapStart fieldMapStart(const Bytes& chunk);
struct FieldMapImages {std::array<int,2> ids{},palettes{};bool farEnabled=false,backgroundAnimationEnabled=false;};
FieldMapImages fieldMapImages(const Bytes& chunk);
struct FieldMapReferences {
    std::array<std::int32_t,12> values{};
    std::array<bool,2> flags{};
    bool scriptEnvironment=false;
    // LoadEncountData: set ID, rate, inclusive x1/y1/x2/y2, six words per area.
    std::vector<std::array<std::int32_t,6>> areas;
};
FieldMapReferences fieldMapReferences(const Bytes& chunk);
// Command sourceOffset points to payload bytes, after the one-byte length prefix.
struct FieldCommand { std::size_t sourceOffset; std::vector<std::uint8_t> bytes; };
struct FieldEvent {
    std::size_t sourceOffset;
    std::array<std::uint8_t,63> header;
    std::vector<FieldCommand> commands;
    int id() const {
        const int value=int(header[0])*256+int(header[1]);
        return value<32768 ? value : value-65536;
    }
};
std::vector<FieldEvent> fieldEvents(const Bytes& chunk);
StartingData startingData(const Bytes&);
struct StartingKnowledge {
    std::vector<std::int32_t> abilityIds, magicIds; // preserve order, including skipped high IDs
    std::array<std::uint8_t,16> abilityBits{}; // MEMBER_STATUS +0x9c
    std::array<std::uint8_t,32> magicBits{}; // MEMBER_STATUS +0x5c
};
// Decodes learned sets only; slot refresh/stat callbacks remain separate.
std::vector<StartingKnowledge> startingKnowledge(const StartingData&);
struct LevelRow { std::int32_t hp, mp, stat, experience; };
std::vector<LevelRow> levelRows(const Bytes&);
struct JobDefinition {
    std::array<std::uint8_t,7> growth;
    std::array<std::uint8_t,6> innateAbilities;
    std::uint8_t baseSlotCount;
    std::uint32_t flags;
};
std::vector<JobDefinition> jobDefinitions(const Bytes&);
std::vector<std::array<std::uint8_t,7>> jobGrowth(const Bytes&);
// Explicit zero mastery, no permanent boosts, before equipment/ability effects.
std::array<std::int32_t,7> initialBaseStats(const LevelRow&,
    const std::array<std::uint8_t,7>& growth,const std::array<std::uint8_t,7>& additions);
struct EquipmentRecord {
    std::array<std::uint8_t,54> body;
    std::array<std::int32_t,5> attributeBonuses;
};
std::vector<EquipmentRecord> equipmentRecords(const Bytes&);
// Direct five-attribute item pass only; input must already include passive effects.
std::array<std::int32_t,7> directEquipmentStats(std::array<std::int32_t,7>,
    const std::array<std::uint16_t,5>& slots,const std::vector<EquipmentRecord>&);
struct PassiveRecord { std::array<std::uint8_t,24> body{}; };
std::vector<PassiveRecord> passiveRecords(const Bytes&);
struct AbilitySlots { std::array<std::int16_t,6> cells{}; unsigned capacity=0; };
bool setAbilitySlot(AbilitySlots&,int position,int ability,const std::vector<PassiveRecord>&);
bool addAbilitySlot(AbilitySlots&,int ability,const std::vector<PassiveRecord>&);
void releaseAbilitySlot(AbilitySlots&,int position);
bool abilitySlotFits(const AbilitySlots&,int position,int ability,const std::vector<PassiveRecord>&);
int findUpperAbilitySlot(AbilitySlots&,int position,int ability,const std::vector<PassiveRecord>&);
std::vector<int> innateJobAbilities(const JobDefinition&,const std::vector<PassiveRecord>&,
    const std::array<std::uint8_t,16>& shared,const std::array<std::uint8_t,16>& personal);
std::vector<std::uint32_t> commandCategoryMasks(const Bytes&);
// AddPassiveAbility list stage. Return whether caller must apply incoming effects.
bool selectPassive(std::vector<int>& selected,int incoming,const std::vector<PassiveRecord>&);
// Numeric stat stage only, using the final selected list and a fixed base snapshot.
std::array<std::int32_t,7> passiveStatBonuses(const std::array<std::int32_t,7>&,
    const std::vector<int>& selected,const std::vector<PassiveRecord>&);
struct PassiveEffects {
    std::vector<int> selected;
    std::uint32_t flags124=0, flags128=0, flags12c=0, flags130=0;
    std::array<std::int32_t,32> modifiers{}; // MEMBER_STATUS +0x138..+0x1b4
    std::array<std::uint16_t,20> commandLevels{}; // +0x28c
};
struct PassiveContext {
    std::vector<std::uint32_t> commandCategoryMasks; // command runtime +0x20
    std::array<std::uint8_t,16> sharedLearned{}, memberLearned{};
};
// Requires explicit learned masks and command data; commits only a supported operation.
void addPassive(PassiveEffects&,int,const std::vector<PassiveRecord>&,const PassiveContext&);
struct PassiveSources {
    std::vector<int> jobAbilities, equippedAbilities;
    std::array<std::uint16_t,5> equipment{};
    std::uint32_t jobFlags=0; // initial MEMBER_STATUS +0x128
    // Full IsMagicLearn results required, including linked-spell knowledge.
    std::optional<std::vector<bool>> learnedMagic;
};
std::vector<std::uint8_t> magicCategories(const Bytes&);
struct MagicLink { std::uint16_t spell, prerequisite; };
std::vector<MagicLink> magicLinks(const Bytes&);
std::vector<bool> resolvedMagicKnowledge(const std::vector<std::uint8_t>& categories,
    const std::vector<MagicLink>&,const std::array<std::uint8_t,32>& shared,
    const std::array<std::uint8_t,32>& personal);
PassiveEffects collectPassives(const PassiveSources&,const std::vector<PassiveRecord>&,
    const std::vector<EquipmentRecord>&,const std::vector<std::uint8_t>& magic,
    const PassiveContext&);
struct InitialTables {
    std::vector<LevelRow> levels;
    std::vector<JobDefinition> jobs;
    std::vector<EquipmentRecord> items;
    std::vector<PassiveRecord> passives;
    std::vector<std::uint32_t> commands;
    std::vector<std::uint8_t> categories;
    std::vector<MagicLink> links;
};
InitialTables initialTables(const Bytes&);
struct InitialSnapshot {
    AbilitySlots slots;
    std::vector<int> rejectedAbilities, innate;
    std::vector<bool> knownMagic;
    PassiveEffects effects;
    std::array<std::int32_t,7> base;
    std::optional<std::array<std::int32_t,7>> partialStats;
    std::string numericBoundary;
};
// Explicit probe: zero mastery/boosts, base slot capacity; NOT full ReadStartData.
InitialSnapshot initialSnapshot(const StartingCharacter&,const StartingKnowledge&,const InitialTables&,
    const std::array<std::uint8_t,16>& sharedAbilities,const std::array<std::uint8_t,32>& sharedMagic);

struct Vitals { std::int32_t level, maxHp, hp, maxMp, mp; };
struct Actor {
    int slot, side, contentId;
    bool active = true;
    std::optional<Vitals> vitals;
    // BSC_GetStatus fields 0..9; unknown until initialized from actual actor state.
    std::optional<std::array<std::uint32_t,10>> scriptStatus;
};
// Recovered enemy life-stat initialization only; not a complete battle actor.
Actor enemyVitals(int slot, int id, const Monster&, std::uint8_t formationFlags);
std::int32_t actorParameter(const Actor&, std::uint32_t key);
struct BattleScriptFormula;
struct State {
    // BSC_Get/SetValue type 3: +0x87cc, within InitBattleScript's 0x280 clear.
    std::array<std::int32_t, 128> variables{};
    std::array<std::uint8_t, 128> flags{}; // type 2: +0x874c to +0x87cb
    std::vector<Actor> actors;
    int ownerSlot = -1, selectedSlot = -1;
    std::array<int,2> effectRoles{-1,-1}; // BSC frame +0x1c / +0x20, base and target.
    bool rosterKnown = false;
    std::uint32_t pending = 0; // +0x7df4, NOT a frame countdown
    bool schedulerOwnsPending=false;
    int waitAmount = 0;        // +0x7df8; scheduler decoded upstream, not integrated here
    std::optional<std::uint32_t> battleStartFlags; // +0x7de8, bank5 low-nibble selector
    std::optional<std::uint32_t> controlFlags; // +0x7dec, InitBtl clears this word
    // Bank5 byte flags 0x8000..0x8003: +0x6e0c/+0x6e7b/+0x6e7c/+0x6e7d.
    // Keep raw bytes: reads normalize truth, while even a rewrite stores0/1.
    std::optional<std::array<std::uint8_t,4>> battleByteFlags;
    std::optional<std::array<std::int32_t,4>> schedulerTransition; // +0x6dfc..+0x6e08
    std::optional<unsigned> partySize;
    std::optional<std::vector<int>> targetSlots;
    std::function<std::uint32_t()> randomWord; // original GetRand input; no fallback RNG
    std::function<bool(int,int)> queueAction; // BSC_SetAction service; true only if queued
    std::function<void(unsigned)> selectTargets; // native BSC_SetTarget; owns physical lists/frame
    std::function<void(unsigned)> endAction; // non-mode100 FF/FE lifecycle service
    // Optional live bank1 binding; receives the current selected actor slot.
    std::function<bool(int,int)> actorFlagRead;
    std::function<void(int,int,bool)> actorFlagWrite;
    // IF_HIT_BY reads the selected slot's last command and effect IDs.
    std::function<std::pair<std::int32_t,std::int32_t>(unsigned)> lastHit;
    // Native parameters outside the isolated life-stat snapshot can bind to
    // their actual actor word. An empty result keeps the existing fallback.
    std::function<std::optional<std::int32_t>(int,std::uint32_t)> actorParameterRead;
    std::function<void(int,std::uint32_t,std::int32_t)> actorParameterWrite;
    std::function<bool(int,unsigned)> commandChange;
    std::function<void(unsigned)> clearCommand;
    std::function<void(bool,unsigned,unsigned,unsigned)> scriptShake;
    std::function<void(int,unsigned,int,int,unsigned)> scriptMove; // selected slot, mode 0..3, x, y, frames
    std::function<void(int,unsigned,int,int)> scriptPosition;
    std::function<bool(int,int,int,bool)> scriptEnemyModel; // selected slot, image, variant, animate; returns whether to yield
    std::function<void(int,unsigned,unsigned,unsigned)> scriptPlayerModel;
    std::function<void(int,unsigned)> actorOrder;
    std::function<void(int,unsigned,bool)> actorAnimation;
    std::function<void(int,unsigned,unsigned,unsigned,unsigned,bool)> paletteFade;
    std::function<void(int,unsigned)> paletteNormal;
    std::function<void(unsigned,bool,unsigned,int,unsigned,unsigned)> actorEffect;
    // Opcode 0x34 LOAD_BG: btlbg image, variant into texture 12 (and the battlefield element reset).
    std::function<void(unsigned,unsigned)> loadBackground;
    // Opcode 0x36 BG_EFFECT: mode, slot, kind index, entry, variant.
    std::function<void(unsigned,unsigned,unsigned,int,unsigned)> backgroundEffect;
    std::function<void(unsigned)> reserveBgm;
    std::function<void(unsigned)> secondarySound;
    std::function<void(unsigned,unsigned,unsigned,unsigned,unsigned,bool)> screenFade;
    std::function<void(unsigned)> clearScreenFade;
    std::function<void(int,int)> topMessage;
    std::function<void(int)> bottomMessage;
    std::function<void()> closeBottomMessage;
    std::function<void()> closeTopMessage,waitTopMessage;
    std::function<std::optional<std::int32_t>(unsigned,std::uint32_t)> externalValueRead;
    std::function<std::int32_t(int,std::uint32_t)> itemValueRead;
    std::function<void(int,std::uint32_t,std::int32_t)> itemValueWrite;
    std::function<bool(int,unsigned,int)> learned;
    std::function<void(std::uint32_t,std::int32_t)> otherValueWrite;
    std::function<void(unsigned)> targetSave,targetLoad;
    std::function<void(int,unsigned,unsigned,int)> attackModifiers;
    std::function<void(int)> clearAttackModifiers;
    std::function<void(int,int,int)> scriptMagicAttack;
    std::function<void(int,const BattleScriptFormula&,const std::function<std::int32_t(int)>&)> scriptFormulaAttack;
    std::function<void(int,int)> scriptStealAttack;
    std::function<void(int,int,unsigned,unsigned,int,bool)> scriptPhysicalAttack;
    bool bottomMessageWait=false; // Opcode 0x11; false retains its archived boundary.
    // Opcodes 0xdc / 0xdd SHOW / HIDE and 0xfa / 0xfc EVENT_START_ON / _OFF: selected actor, selector, on.
    std::function<void(int,unsigned,bool)> showActors,eventStart;
    std::function<void(int,unsigned)> eventStartRevive;
    bool statusBits=false; // Opcode 0x37 STATUS_BITS; false retains its archived boundary.
    bool retainStatusConditionBoundary=false; // Replay an archived IF_STATUS stop.
    // Value bank 1: the selected actor's sixteen script words (BTLACT +0x270 + 4 * key).
    std::function<std::int32_t(int,std::uint32_t)> actorVariableRead;
    std::function<void(int,std::uint32_t,std::int32_t)> actorVariableWrite;
    // ATTACK sub-ops 1 (INT) / 2 (MND): slot, use INT, heal, power, base, element, race, status.
    std::function<void(int,bool,bool,int,int,unsigned,unsigned,int)> scriptNormalMagicAttack;
    std::function<void(bool,unsigned,int,unsigned)> scriptImpact;
    std::function<void(int,int)> scriptPower;
    std::function<void(int,unsigned,unsigned,unsigned)> paletteEffect;
    std::function<void()> scriptDamagePhase,scriptApplyPhase;
    std::function<void(unsigned)> joinParty; // JOIN_PARTY (0x3D): character id.
    int scriptMode=100;
    bool actionQueued=false;
    bool escapePhaseOwned=false;
    std::function<void()> disableBattleAuto;
};
enum class Outcome { running, yielded, finished, transition };
struct Step { std::size_t pc, next; unsigned opcode; Outcome outcome; std::string detail; };
// Isolated phase-6 test driver state, NOT the full action-priority scheduler.
struct EndFade {
    std::uint32_t flags=0;
    std::array<std::uint32_t,4> rawWords{}; // +0xac,+0xb0,+0xb4,+0xb8
    int remaining=0, total=0; // +0xbc/+0xc0
};
struct EndPhase {
    std::array<std::int32_t,4> words;
    EndFade fade;
    std::optional<int> sceneRequest; // +0x6dec; 4 calls EndBattle next scene update
};
bool pollEndWait(State&, const EndFade&);
void tickEndFade(EndFade&);
void stepEndPhase(State&, EndPhase&, bool scriptFrameActive);
// Explicit snapshot inputs: never infer an absent real party from enemy-only actors.
struct PersistentMember {
    std::int32_t hp, mp, maxHp, maxMp;
    std::uint32_t status;
    std::uint8_t rawB0;
    std::int32_t ownHpRecovery, ownMpRecovery; // +0x174/+0x178
    std::int32_t partyHpRecovery, partyMpRecovery; // +0x17c/+0x180
};
struct CleanupMember {
    bool active;
    Vitals battle;
    std::uint32_t battleStatus; // actor +0xb4
    PersistentMember persistent;
};
// EndBattle's party writeback only. No rewards, resource release or ModeChange.
std::vector<CleanupMember> writeBackParty(const std::vector<CleanupMember>&,
                                        std::uint32_t controlFlags);
class ScriptMachine {
public:
    ScriptMachine(const Bytes& bytes, std::size_t pc, std::size_t begin, std::size_t end);
    Step step(State& state);
    std::size_t pc() const { return pc_; }
private:
    const Bytes& bytes_;
    std::size_t pc_, begin_, end_;
    bool finished_ = false;
    void require(std::size_t at, std::size_t count) const;
    std::size_t branch(std::size_t operand) const;
    std::int32_t value(State&, unsigned type, std::uint32_t key, std::optional<int> selected={}) const;
    int findActor(const State&, unsigned kind, int id) const;
    bool flag(const State&, unsigned kind, int key) const;
    void setFlag(State&, unsigned kind, int key, bool) const;
};
}
