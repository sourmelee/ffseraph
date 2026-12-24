#pragma once
#include "seraph.h"
#include "field_palette.h"
#include "field_sentence.h"
#include "field_effect.h"
#include "effect_runtime.h"
#include "field_view.h"
#include "field_message.h"
#include "field_screen.h"
#include "field_name.h"
#include "field_help.h"
#include "field_party_reference.h"
#include "field_member_reference.h"
#include "field_party_ops.h"
#include "field_battle.h"
#include "field_shop.h"
#include <memory>

namespace seraph {
inline constexpr char fieldFillRectLegacyPrefix[]="Unimplemented field opcode 47 at event ";
inline constexpr char fieldHeldKeyReferenceBoundary[]="Field reference target 11 requires an unimplemented service";
// Any archived target-11 stop; the held-key one is the exact string below.
inline constexpr char fieldEtcReferenceLegacyPrefix[]="Field reference target 11 requires an unimplemented service at event ";
inline constexpr char fieldHeldKeyReferenceLegacyBoundary[]="Field reference target 11 requires an unimplemented service at event 267 block 226 offset 10219";
struct FieldMoney;
inline constexpr char fieldItemAppearanceLegacyBoundary[]="Field item appearance service is not implemented";
// InitGameData clears three640-word count arrays followed by three slot arrays.
// These are persistent game owners; map selection/release must preserve them.
struct FieldItemInventory {
    std::vector<EquipmentRecord> catalog;
    std::array<std::array<std::int32_t,640>,3> counts{},slots{};
    unsigned activeBag=0;
    // GameClass+0x21420: SortItem's group order, cycled 0..2 by each Item-screen sort.
    // Runtime only: native saves do not carry it (a loaded game sorts from 0).
    int sortMode=0;
    std::int32_t stock(int item) const;
};
FieldItemInventory newGameFieldItems(const ScenarioStart&,const Bytes& boot);
class FieldActors;
class FieldResources;
struct FieldActorCommands;
struct FieldTileMap;
struct FieldControlMotion {int eventId;std::int32_t elapsed=0,duration=0;bool endedThisPass=false;};
// InitChara clears +44/+68; InitPlayer assigns the constant-defined event ID.
FieldControlMotion startingFieldControl(const Bytes& fieldConstants);
// InitFlagAndVariableOfStart clears six pages, not FFSmith's eight-page headroom.
// Special fields without established initialization remain unknown until supplied.
// FieldClass byte 0 / +4 / +8: the script timer of op 0x06. FieldClass::Initialize
// (InitTimerInfo) clears it; map loads keep it; saves do not carry it.
struct FieldScriptTimer {
    std::uint8_t flags=0; // bit 0 running, 1 shown, 2 counts up, 3 start pending
    std::int32_t ticks=0,sub=0; // 15 ticks per second; sub counts the pending start
};
// MoveTimer: one pass per field main frame; maximum = field_constant.dat long 0x5f.
void fieldMoveTimer(FieldScriptTimer&,std::int32_t maximum);
// CheckEventAppearTimer(value, mode): a 15-tick window around value.
bool fieldTimerAppears(std::int32_t ticks,std::int32_t value,unsigned mode);
class FieldBanks {
    friend struct NativeSaveAccess;
public:
    explicit FieldBanks(int basePage);
    int page() const { return page_; }
    bool flag(int bank,int index) const;
    void setFlag(int bank,int index,bool value);
    std::int32_t variable(int bank,int index) const;
    bool retainSpecialReadBoundary=false; // Archived failed-state validation only.
    bool retainItemAppearanceBoundary=false;
    void setVariable(int bank,int index,std::int32_t value);
    // ModeInit(0x10000), after InitInit/ReleaseProcess and before LoadMap.
    // Clears map-local state only; preserves the current/base pages and globals.
    void resetForMapSelect();
    void resetForReload(); // Only work0..31; flags and page aliases survive.
    // init_load (ModeInit 0x10001): flag bank 0 and variable banks 0 and 2.
    void resetForLoad();
    // LoadStoryGameData clears map scratch and each page's first flag.
    void resetForStoryLoad(int basePage);
    std::optional<std::int32_t> messageBank,story,language,system5,system6,system7;
    FieldScriptTimer timer;
    std::function<std::int32_t(std::int32_t)> randomReference;
    std::function<std::int32_t(int,int)> encounterReference;
    // Optional player assist on GetReferenceMap(0) (encount ratio, read only by
    // common event 262). Absent or identity in original play.
    std::function<std::int32_t(std::int32_t)> encounterRatioReference;
    std::function<std::int32_t(int,std::uint32_t)> mapPositionReference;
    std::optional<FieldMapReferences> map;
    std::optional<FieldControlMotion> controlMotion;
    std::shared_ptr<FieldItemInventory> inventory;
    std::shared_ptr<FieldPartyReferences> partyReferences;
    std::shared_ptr<FieldMemberReferences> memberReferences;
    std::shared_ptr<FieldItemReferences> itemReferences;
    const BattleEncounter* battleReferences=nullptr;
    const Bytes* battleConstants=nullptr;
    // GetReferenceEtc(?,4,4), borrowed from the live scene. Bank transactions
    // retain the provider; they must not capture a stale scene-effect mask.
    std::function<std::int32_t()> sceneEffectReference;
    // GetReferenceEtc type 4 index 5, GetPushScriptButtonID: the pushed script button's id or -1.
    std::function<std::int32_t()> scriptButtonReference;
    // GetPassFlags(chara, layer, x, y, 0xf) for the actor in this slot (event reference type 4).
    std::function<std::uint32_t(std::size_t,int,int,int)> passFlagsReference;
    std::function<std::int32_t()> saveSceneResultReference; // GetReferenceEtc(4,3): GameClass+0x4e100.
    std::function<std::uint32_t()> heldKeyReference;
    std::function<std::uint32_t(int)> scriptKeyReference;
    std::function<std::int32_t(const FieldBanks&,int)> eventActiveReference; // Borrow live event/actor/trigger owners; read this transaction's banks.
    std::function<std::int32_t(const FieldBanks&,int,int,int)> eventReference;
private:
    int basePage_,page_;
    std::array<std::uint32_t,4> flags0_{};
    std::array<std::array<std::uint32_t,16>,6> flags1_{},flags3_{};
    std::array<std::uint32_t,3> flags2_{};
    std::array<std::uint32_t,6> flags4_{};
    std::uint32_t flags5_=0; // InitGameData explicitly clears GameClass+0x1a174.
    std::array<std::int32_t,128> vars0_{};
    // +e9ac: 32 work words followed by six 80-word pages (+ea2c).
    std::array<std::int32_t,512> workAndPages_{};
    std::array<std::int32_t,24> vars3_{};
    std::array<std::array<std::int32_t,8>,6> vars4_{};
    std::uint32_t& flagWord(int bank,int index);
    std::int32_t& variableCell(int bank,int index);
};
FieldBanks scenarioFieldBanks(const ScenarioStart&,int scenarioId);
int fieldCalculate(std::int32_t left,int operation,std::int32_t right);
bool fieldCompare(std::int32_t left,int operation,std::int32_t right);
std::int32_t fieldReference(const FieldBanks&,int target,int parameter,int type,std::int32_t index);
std::int32_t fieldEncounterReference(const FieldMapReferences&,int area,int element);
bool fieldEventAppears(const FieldEvent&,const FieldBanks&);
struct FieldTrigger { int type,parameter; };
std::int32_t fieldEventActiveState(const FieldBanks&,int eventId,int controlEventId,
    const std::vector<FieldEvent>&,const FieldActors*,const std::vector<FieldTrigger>&,
    const std::function<bool(int)>& active);
// Keyboard-only SetTriggerKeyPush. Input/output is GameClass's held-state word;
// original script aliases are ORed back into that same word while polling.
std::uint32_t fieldKeyPush(std::uint32_t& held);
// Menus: a held direction moves again after a short wait, then steadily
// (9 ticks, then every 3 at 30 ticks a second). Returns `pressed` plus the
// direction bits that repeat this tick. A desktop convenience over the
// original's touch lists; it never changes which key means what.
inline constexpr std::uint32_t menuDirectionKeys=0xf0000U;
struct MenuKeyRepeat {
    std::uint32_t source=0;int wait=0;
    std::uint32_t step(std::uint32_t held,std::uint32_t pressed){
        const auto directions=held&menuDirectionKeys;
        if(pressed&menuDirectionKeys||!directions||directions!=source){source=directions;wait=9;return pressed;}
        if(--wait>0)return pressed;
        wait=3;return pressed|directions;
    }
};
struct FieldScriptKeys {
    std::uint32_t held=0,trigger=0,repeat=0;
    void advance(std::uint32_t next,std::uint32_t pressed);
private:
    std::uint32_t repeatSource_=0;
    int framesToRepeat_=0;
};
struct FieldEventMode {int current,next,currentParameter=0,nextParameter=0;};
// FieldClass +0xfbb0 / +0xfbb4 / +0xfbb8 / +0xfbbc: connect mode, next connect mode, scenario, type.
// Opcode 0x61 SetConnect starts the chapter-end pause (mode family 0x5xxxx); result 0xb is success.
struct FieldConnect {
    int current=0,next=0,scenario=0,type=0;
    int selection=0;
};
// MoveConnect: UpdateConnectMode, then MoveConnectCertify. No input selects
// the legacy automatic next-chapter path for archived replays.
bool fieldMoveConnect(FieldConnect&,std::optional<std::uint32_t> pressed={});
struct FieldMapChange {
    bool inFieldGameMode=false; // Explicit GameClass::ModeCheck(3); other hosts need mode/wipe ownership.
    bool continueSource=false,continuePending=false; // Original +fc21/+fc22 bytes.
    std::optional<std::array<std::int32_t,6>> load; // map, layer, x, y, direction, reload.
};
// SoundCtrlClass::Init / BGMFadeSet. Updated by the independent sound service,
// not the field frame clock. Scheduling this state does not imply audio playback.
struct FieldBgmFade {
    int mode=-1,elapsed=0,duration=0;
    void set(int newMode,int ticks) {mode=newMode;elapsed=0;if(ticks!=-1) duration=ticks;}
};
struct FieldFade {
    int state=0,nextState=0,mode=0,type=0;
    std::uint32_t color=0;
    std::int32_t progress=0,duration=0;
    void set(int newMode,int newType,std::uint32_t rgba,std::int32_t ticks);
    std::uint32_t flashColor=0;std::int32_t flashCount=0;
    void advance(std::vector<FieldTrigger>&,unsigned* overflowDiagnostics=nullptr);
};
// Caller supplies observed player tile/layer and movement/key edges. Only local events.
inline constexpr std::uint32_t fieldScriptButtonOnlyInput=0x1000U;
std::vector<FieldTrigger> fieldRangeTriggers(const std::vector<FieldEvent>&,const FieldBanks&,
    int layer,int x,int y,bool moveEnded,bool selectPressed);
bool fieldEventStarts(const std::vector<FieldEvent>& localAndCommon,std::size_t event,
    const FieldBanks&,const std::vector<FieldTrigger>&,bool rootActive);

enum class FieldOutcome { running,waiting,finished,service,transition };
struct FieldLocation { int event; std::size_t block,sourceOffset; };
struct FieldService {
    // Original packets retained for an explicit native service; never auto-acknowledged.
    FieldLocation location;
    std::uint8_t opcode;
    std::vector<std::int32_t> arguments;
    std::optional<SentenceCommand> sentence;
    std::optional<FieldEffectCommand> effect;
    std::optional<FieldShopDefinition> shop;
};
inline constexpr const char* fieldActorParametersLegacyPrefix="Unimplemented field opcode 122 at event ";
struct FieldScriptButton {int id=-1,bank=0,message=0,x=0,y=0,width=0,height=0;bool select=false,follow=false;};
inline unsigned fieldLegacyUnsupportedOpcode(std::string_view boundary) {
    if(boundary.rfind("Unimplemented field opcode 160 at event ",0)==0)return 0xa0;
    if(boundary.rfind("Unimplemented field opcode 18 at event ",0)==0)return 0x12;
    if(boundary.rfind("Unimplemented field opcode 60 at event ",0)==0)return 0x3c;
    if(boundary.rfind("Unimplemented field opcode 119 at event ",0)==0)return 0x77;
    if(boundary.rfind("Unimplemented field opcode 121 at event ",0)==0)return 0x79;
    if(boundary.rfind("Unimplemented field opcode 97 at event ",0)==0)return 0x61;
    if(boundary.rfind("Unimplemented field opcode 46 at event ",0)==0)return 0x2e;
    if(boundary.rfind("Unimplemented field opcode 113 at event ",0)==0)return 0x71;
    if(boundary.rfind("Unimplemented field opcode 9 at event ",0)==0)return 0x09;
    if(boundary.rfind("Unimplemented field opcode 23 at event ",0)==0)return 0x17;
    if(boundary.rfind("Unimplemented field opcode 109 at event ",0)==0)return 0x6d;
    if(boundary.rfind("Unimplemented field opcode 14 at event ",0)==0)return 0x0e;
    if(boundary.rfind("Unimplemented field opcode 115 at event ",0)==0)return 0x73;
    if(boundary.rfind("Unimplemented field opcode 57 at event ",0)==0)return 0x39;
    if(boundary.rfind("Unimplemented field opcode 58 at event ",0)==0)return 0x3a;
    if(boundary.rfind("Unimplemented field opcode 110 at event ",0)==0)return 0x6e;
    if(boundary.rfind("Unimplemented field opcode 112 at event ",0)==0)return 0x70;
    if(boundary.rfind("Unimplemented field opcode 81 at event ",0)==0)return 0x51;
    return 0;
}
// A single original root/call stack. Cross-root arbitration is a separate boundary.
class FieldMachine {
public:
    FieldMachine(std::vector<FieldEvent> localAndCommon,int eventId,int block=0);
    // Shares an unchanging event list, as FieldEventLoop does for every root
    // it starts, instead of copying every script.
    FieldMachine(std::shared_ptr<const std::vector<FieldEvent>> localAndCommon,int eventId,int block=0);
    FieldLocation location() const;
    FieldOutcome step(FieldBanks&,bool retainMapNameBoundary=false,bool retainDialogueControlBoundary=false,bool retainFlashBoundary=false,bool retainYesNoBoundary=false,bool retainFillRectBoundary=false,bool retainShopBoundary=false,bool retainScreenFilterBoundary=false,bool retainActorParametersBoundary=false,unsigned retainOpcodeBoundary=0);
    // Original timer UpdateWait semantics: decrement first, release at <=0.
    bool tickWait(const PaletteControllers* palettes=nullptr,std::vector<FieldTrigger>* triggers=nullptr,
        FieldBanks* banks=nullptr,std::uint32_t* heldKeys=nullptr,const FieldActors* actors=nullptr,
        const std::function<bool()>& musicPlaying={});
    const std::optional<FieldService>& service() const { return service_; }
    // Only the service implementation may call this after completing its contract.
    void completeService();
    void applyPositionService(FieldActors&,const FieldTileMap&);
    void applyOffsetService(FieldActors&);
    void applyCollisionService(FieldActors&);
    std::optional<std::size_t> applyActorParametersService(FieldActors&);
    void applyActorCommandsService(FieldActorCommands&);
    void applyActorWaitService(const FieldActors&);
    void applySpeedService(FieldActors&,const Bytes&,std::optional<int>& playerAnimationDuration);
    void applyDungeonService(std::optional<std::array<std::int32_t,4>>&);
    void applyMoneyService(FieldMoney&);
    void applyItemService(const std::function<void(int,int)>&);
    void applyFullHealService(const FieldPartyMembers&);
    void applyMemberConditionService(const FieldPartyMembers&);
    void applyMemberVitalService(const FieldPartyMembers&);
    void applyPartyMemberService(FieldPartyTable&,const std::function<void()>& afterMutation={});
    void applyPartyLineupService(FieldPartyTable&,const std::function<void()>& afterMutation={});
    void applyNameService(FieldNameInput&,FieldNames&,const std::function<std::string(int,const FieldNames&)>&,FieldEventMode&);
    void applyHelpService(FieldHelpInput&,const FieldHelpCatalog&,FieldEventMode&);
    void applySaveSceneService(FieldEventMode&);
    void applyConnectService(FieldConnect&,FieldEventMode&);
    void applyEquipService(const std::function<void(bool,int,int,int)>&);
    void applyLayerScrollService(const std::function<void(unsigned,int,int)>&);
    void applyPartyConfigService(const std::function<void(unsigned,int,int)>&,const std::function<void()>& afterMutation);
    void applyPartyMemoryService(const std::function<void(unsigned,int,int)>&);
    void applyShopService(const std::function<void(FieldShopDefinition)>&,FieldEventMode&);
    void applyBattleService(BattleEncounter&,const FieldBanks&,const Bytes&,int bank,int partyCount,const FormationSource&,FieldEventMode&,int root);
    const std::array<std::int32_t,10>& scriptWork() const {return scriptWork_;}
    std::optional<int> actorWaitOwner() const {return actorWait_;}
    bool activeEvent(int id,bool includeTop=true) const;
    void dropTopRecord(); // Pinned MoveEvent(i,false) pops/discards a synchronous record.
    void applyPaletteService(FieldPaletteScene&);
    void applyPaletteUpdateService(FieldPaletteScene&); // Op 0x28.
    void completePaletteKeepService(); // Op 0x29, after the caller selected the targets.
    void completeMemberAppearanceService(); // Op 0x1a, after the caller's owner ran.
    void applyMenuService(FieldEventMode&); // Ops 0x16 / 0xaa: menu pause 0x30001 / 0x30007.
    void applyMovePlayerService(const std::function<void(int,int,int,int,int)>&,FieldEventMode&); // Op 0x55.
    void applyFieldEndService(FieldEventMode&); // Op 0x54: next mode 0x100000; caller drops the record.
    void applyMergePartyService(const std::function<void()>&,const std::function<void()>& afterMutation); // Op 0x6f.
    void applyFadeService(FieldFade&);
    void applyFlashService(FieldFade&);
    void applyShakeService(std::array<int,16>&,const FieldActors*);
    void applyMapZoomService(std::array<std::uint32_t,22>&,const Bytes&);
    void applyObliqueService(std::array<std::uint32_t,22>&,const Bytes&);
    void applySentenceService(FieldSentences&,const std::function<std::vector<std::string>(int,int)>& layout);
    void applyMessageService(FieldMessage&,const Bytes&,const std::function<FieldMessageContent(int,int,int)>&);
    void applyMessageWaitService(const FieldMessage&,FieldEventMode*,int root,bool parallel);
    void applyTextboxService(FieldEventMode&,int root);
    void applyYesNoService(FieldMessage&,FieldYesNo&,const Bytes&,const SentenceMeasure&,
        const std::function<FieldMessageContent(int,int,int)>&);
    void applyMultiChoiceService(FieldMessage&,FieldYesNo&,const SentenceMeasure&,const std::function<std::string(int)>&);
    void applyEffectService(FieldEffects&);
    void applyKeyService(FieldEventMode&,int rootIndex,bool parallel);
    void applyBgmFadeService(FieldBgmFade&);
    void applyMapChangeService(FieldMapChange&,FieldEventMode&);
    std::optional<std::int32_t> bgmWait() const {return bgmWait_;}
    std::optional<std::uint32_t> keyWait() const {return keyWait_;}
    bool finished() const { return stack_.empty(); }
    std::size_t depth() const { return stack_.size(); }
    std::array<std::size_t,2> record(std::size_t index) const;
    bool waiting() const { return battleWait_ || wait_.has_value() || paletteWait_.has_value() || fadeWait_ || shakeWait_ || flashWait_ || mapZoomWait_ || sentenceWait_ || messageWaitTrigger_ || choiceNoBlock_.has_value() || !multiChoiceBlocks_.empty() || menuWait_ || connectWait_ || obliqueWait_ || effectWait_.has_value() || keyWait_.has_value() || bgmWait_.has_value() || actorWait_.has_value(); }
    const char* waitDescription() const;
    std::optional<int> choiceNoBlock() const {return choiceNoBlock_;}
    const std::vector<int>& multiChoiceBlocks() const {return multiChoiceBlocks_;}
    int messageWaitTrigger() const {return messageWaitTrigger_;}
    bool battleWaiting() const {return battleWait_;}
    bool flashWaiting() const {return flashWait_;}
    std::array<int,2> effectScriptWait() const {return effectWait_ ? std::array<int,2>{15,*effectWait_} : wait_ ? std::array<int,2>{1,*wait_} : std::array<int,2>{0,0};}
    std::optional<int> paletteWaitController() const { return paletteWait_; }
private:
    struct Frame { std::size_t event,block; };
    std::shared_ptr<const std::vector<FieldEvent>> list_;
    const std::vector<FieldEvent>& events() const {return *list_;}
    std::vector<Frame> stack_;
    Frame completedRecord_{0,0}; // Slot0 survives a completed/popped root.
    std::optional<std::int32_t> wait_;
    std::optional<int> paletteWait_;
    std::optional<int> effectWait_;
    std::optional<std::uint32_t> keyWait_;
    std::optional<std::int32_t> bgmWait_;
    std::optional<int> actorWait_;
    std::optional<int> choiceNoBlock_;
    std::vector<int> multiChoiceBlocks_;
    bool fadeWait_=false,shakeWait_=false,flashWait_=false;
    bool mapZoomWait_=false;
    bool obliqueWait_=false; // Wait kind 0x13, ended by `oblique` (0x18).
    bool sentenceWait_=false;
    std::uint8_t messageWaitTrigger_=0;
    bool menuWait_=false;
    bool connectWait_=false; // Wait kind 0xa, ended by connect_end (0xb).
    bool battleWait_=false;
    std::optional<FieldService> service_;
    std::array<std::int32_t,10> scriptWork_{}; // Original parameter scratch f46c..f493.
    std::size_t findEvent(int id) const;
    void validateBlock(std::size_t event,int block) const;
    std::int32_t readReference(const FieldBanks&,int target,int parameter,int type,std::int32_t index) const;
};
// Event opcodes FieldMachine::step dispatches, probed from the switch itself:
// each opcode steps once as the only command of an event whose operands are
// zero (256-byte packet). Only "Unimplemented field opcode" counts as missing;
// any other exception is recorded as a note (the opcode is dispatched but its
// zero-operand form hits a guard). A dispatched opcode can still stop later in
// its service owner. Consumers: --field-capabilities, FFArchitect.
struct FieldOpcodeCapability { unsigned opcode=0; bool handled=false; std::string note; };
std::vector<FieldOpcodeCapability> fieldOpcodeCapabilities();
// Opcodes FieldMachine dispatches whose later owner is still absent: the command
// runs (its wait and mode request included) and the story stops when the field
// mode machine calls that owner. Listed as "pending_owners" in the manifest.
struct FieldPendingOwner { unsigned opcode; const char* owner; };
const std::vector<FieldPendingOwner>& fieldPendingOwners();
std::string fieldCapabilitiesJson(std::string_view version);
// Logical asynchronous reservation, separate from playback. The previous track
// can remain unknown until the platform sound lifecycle has been initialized.
struct FieldSoundReservation {
    int id,mode;
    bool sourceFlag1c=false; // Original reservation byte is cleared; meaning not inferred here.
    std::optional<bool> restart;
    bool pending=true; // Consumed only by an attached sound service; equal requests remain observable.
};
struct FieldSoundEffectReservation {int id=0,kind=2;bool pending=true,reused=false;};
struct FieldEncounterEffect {int kind=0,elapsed=0,duration=0,fadeStart=0,flags=0,fieldFba0=0;};
struct FieldScreenFilter {
    int kind=0;
    std::uint32_t color=0,strengthBits=0;
    std::array<bool,3> flags{};
    std::uint32_t word=0,floatBits=0;
};
inline constexpr const char* fieldScreenFilterLegacyPrefix="Unimplemented field opcode 150 at event ";
inline constexpr char fieldItemBagLegacyBoundary[]="Item bag outside the owned wallets and shared tables";
struct FieldMoney {
    std::array<std::int32_t,3> wallets{}; // GameClass+21488 + 4*bag, initialized by InitGameData.
    unsigned side=0; // GameClass+21730, the active item bag.
    void add(std::int32_t);
};
struct FieldSceneServices {
    static constexpr std::uint32_t initialAppFlags=UINT32_MAX;
    int controlEventId;
    // GameClass +0x3447c. Original initialization sets all bits; the field
    // survives scene changes with this owner until the game is recreated.
    std::uint32_t appFlags=initialAppFlags;
    bool controlVisible=true; // InitChara 0x443, then InitPlayer OR 0xc00.
    std::optional<int> playingBgm,currentMapBgm;
    std::optional<FieldSoundReservation> soundReservation;
    std::function<void(int,int,bool)> observeMusic;
    std::function<void(const FieldBgmFade&)> observeMusicFade;
    std::function<bool()> musicPlaying;
    std::function<void()> resetTextboxClock;
    bool textboxWaitUsed=false;
    std::optional<FieldSoundEffectReservation> soundEffectReservation; // SoundCtrl+14,+8,+1,+1d.
    std::optional<FieldSoundEffectReservation> secondarySoundEffectReservation; // ReserveSE2: +18,+c,+2,+1e.
    void stopSecondarySound(); // Original SoundCtrlClass::Stop(2,false), preserving reuse work.
    std::optional<FieldBgmFade> bgmFade; // Explicit initialized logical sound service; no mixer attached.
    std::optional<int> playerAnimationDuration; // GameClass+169cc, set by player speed command.
    std::optional<std::array<std::int32_t,4>> dungeon; // GameClass+25348; persists across field loads.
    std::optional<FieldMoney> money;
    std::function<void(int,int)> addItem;
    BattlePersistentState* progression=nullptr;
    std::function<void(MemberStatusImage&,int,bool)> setMemberLevel;
    std::function<void(MemberStatusImage&,int)> changeMemberJob;
    bool scriptKnowledgeOwned=false;
    // Op 0x0d: the owner's InitMemberAbilitySlot(member, false) when the flag is set, then
    // SetJobStatus(member, false) (GameClass::LearnAbility / ForgetAbility / LearnAbilityGlobal).
    std::function<void(MemberStatusImage&,bool)> refreshLearnedAbility;
    bool scriptAbilityOwned=false; // Adoption marker: op 0x0d ran (checkpoint fingerprints).
    std::optional<FieldPartyMembers> partyMembers;
    std::optional<FieldPartyTable> partyTable;
    // Empty until native field resource ownership supplies a proven snapshot.
    std::optional<FieldPaletteScene> palette;
    // A persistent actor registry keeps palette/image ownership in FieldResources.
    // Borrowed for the same lifetime as the registry; do not copy its targets.
    FieldPaletteScene* actorPalette=nullptr;
    FieldPaletteScene* paletteState() {return actorPalette ? actorPalette : palette ? &*palette : nullptr;}
    FieldFade fade;
    std::optional<FieldScreenFilter> screenFilter;
    bool retainScreenFilterBoundary=false;
    bool scriptFlashOwned=false; // Adoption marker; historical fingerprints remain exact before0x2b.
    bool retainFlashBoundary=false; // Archived complete-failure verification only.
    std::array<int,16>* shake=nullptr; // Borrow original InitShakeInfo work for the scene lifetime.
    FieldShakeHelpers shakeHelpers;
    FieldSentences sentences;
    FieldMessage message;
    FieldYesNo yesNo;
    SentenceMeasure choiceMeasure;
    bool retainYesNoBoundary=false;
    bool scriptMessageOwned=false;
    const Bytes* messageConstants=nullptr;
    std::function<FieldMessageContent(int,int,int)> messageLayout; // bank, id, original wrap width.
    FieldMessageInput messageInput;
    std::function<void(bool,int)> showMapName;
    std::function<void()> moveMapName;
    bool retainMapNameBoundary=false; // Archived failed-state validation only.
    bool retainFillRectBoundary=false;
    bool retainShopBoundary=false;
    bool retainActorParametersBoundary=false;
    unsigned retainOpcodeBoundary=0;
    bool saveSceneOwned=false; // Op 0x51: the host save scene answers GameClass::StartSaveScene(0).
    std::function<void(FieldShopDefinition)> prepareShop;
    std::function<void(unsigned,int)> dialogueControl;
    bool retainDialogueControlBoundary=false; // Archived failed-state validation only.
    FieldNames* names=nullptr;
    FieldNameInput nameInput;
    FieldHelpCatalog helpCatalog;
    FieldHelpInput helpInput;
    FieldNameAction nameAction=FieldNameAction::none;
    std::function<std::string(int,const FieldNames&)> nameText;
    std::shared_ptr<FieldEffects> effects;
    std::optional<std::uint32_t> heldKeys; // No touch path supplied by this keyboard provider.
    std::optional<FieldEventMode> eventMode; // Explicit initialized 0x2xxxx event context.
    std::optional<FieldConnect> connect; // Present once the chapter-end pause is owned.
    std::function<void(unsigned,int,int)> layerScrollSpeed; // Opcode 0x2e: layer, x and y speed in 1/4096 pixel per frame.
    std::function<void(unsigned,int,int)> partyConfig; // Opcode 0x71: flags, party side, item bag.
    std::function<void()> mergePartyData; // Opcode 0x6f: GameClass::MargePartyData.
    std::function<void(int,int,int)> memberAppearance; // Opcode 0x1a: member, animation, image.
    std::function<void()> moveTimer; // FieldClass::MoveTimer for op 0x06's script timer.
    std::function<void(int,int,int,int,int)> movePlayer; // Opcode 0x55: FC+0xdc10 = map, SetCharaPosition(player, layer, x, y, dir).
    std::function<void(unsigned,int,int)> partyMemory; // Opcode 0x7b: flags, stat, value.
    std::function<void(bool,int,int,int)> equipItem; // Opcode 0x09: force, slot, member, item.
    std::optional<FieldMapChange> mapChange;
    std::function<std::vector<std::string>(int,int)> sentenceLayout;
    std::optional<FieldEncounterEffect> encounterEffect;
    BattleEncounter* battle=nullptr;
    FormationSource formationSource;
    FieldViewServices view; // Borrows the live map, look slot and existing selection work.
    FieldActorCommands* actorCommands=nullptr;
    std::function<void(const FieldService&)> actorAppearance;
    // InitScriptButton's eight slots (FFOracle maps.md "The field HUD", ARM): a button per
    // AddScriptButton (op 0xa0), emptied by RemoveScriptButton (0xa1) and ReleaseScriptButton.
    std::optional<std::array<std::optional<FieldScriptButton>,8>> scriptButtons;
    // GetPushScriptButtonID: the id of the script button released on this frame.
    std::optional<int> pushedScriptButton;
    std::vector<FieldTrigger> nextFrameTriggers;
    void finishFrame(bool sentenceConfirm=false,const std::function<void()>& viewTail={}); // Sentence, view, fade, effect, palette.
    explicit FieldSceneServices(const Bytes& fieldConstants);
    // Logical BGM/visibility/effect configuration and removal of absent buttons.
    // Other services remain pending. The event loop owns palette/fade waits.
    bool apply(const FieldService&);
    void reserveBgm(int id,bool forceRestart); // SoundCtrl leaf; does not update the field map track.
    std::int32_t sceneEffectActive() const;
};
struct FieldDispatch {
    FieldOutcome outcome;
    std::optional<FieldService> service;
};
class FieldEventLoop {
public:
    explicit FieldEventLoop(std::vector<FieldEvent> localAndCommon,FieldActors* actors=nullptr,
        const FieldTileMap* map=nullptr,unsigned appearanceObservers=0);
    // One MoveEvent pass. Character events require an initialized actor registry.
    // Scene changes and
    // wait producers beyond timer/palette/fade remain integration boundaries.
    FieldDispatch tick(FieldBanks&,const std::vector<FieldTrigger>&,FieldSceneServices&);
    // Engine GetResultCommonEvent: run this common on its own root immediately,
    // retaining any wait for the normal pass. Active/automatic root stacking is
    // still an explicit boundary; the retail movement common is manual boot0.
    std::int32_t commonResult(int eventId,FieldBanks&,FieldSceneServices&);
    void callItemEvent(int itemEvent,const Bytes& constants,FieldBanks&,FieldSceneServices&);
    const std::vector<FieldLocation>& trace() const { return trace_; }
    bool awaitingKey() const;
    const char* synchronousWaitDescription() const;
    bool synchronousActive() const;
    bool eventActive(int id) const;
    std::int32_t eventActiveState(const FieldBanks&,int eventId,int controlEventId) const;
    std::int32_t eventReference(const FieldBanks&,int id,int type,int index,int controlId,const FieldResources*) const;
    std::int32_t recordReference(std::size_t event,int index) const;
    bool rootWaiting(int index) const;
    std::vector<int> flashWaitingRoots() const;
    std::vector<std::array<int,2>> messageWaitingRoots() const;
    std::vector<std::array<int,2>> choiceWaitingRoots() const;
    std::vector<std::vector<int>> multiChoiceWaitingRoots() const;
    void release(); // ReleaseEvent: roots/call stacks, then local dispatch data.
    std::size_t rootCount() const;
    std::size_t eventCount() const {return events_.size();}
    unsigned appearanceObservers() const {return appearanceObservers_;}
private:
    FieldDispatch dispatch(FieldBanks&,const std::vector<FieldTrigger>&,FieldSceneServices&,std::optional<std::size_t> singleRoot);
    std::vector<FieldEvent> events_;
    std::shared_ptr<const std::vector<FieldEvent>> shared_; // The same list, for the roots.
    std::vector<std::optional<FieldMachine>> roots_;
    std::vector<std::array<std::size_t,2>> dormantRecords_;
    std::vector<FieldLocation> trace_;
    std::vector<FieldTrigger> frameTriggers_; // Current MoveEvent pass, including queued tail triggers.
    std::optional<std::size_t> executingRoot_; // Original current record is popped during MoveEventScript.
    FieldActors* actors_; // Borrowed; caller owns actors, resource and RNG services.
    const FieldTileMap* map_; // Borrowed live geometry for scripted position clamping.
    unsigned appearanceObservers_=0;
};
}
