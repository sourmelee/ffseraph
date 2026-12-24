#pragma once
#include "field_runtime.h"
#include "field_motor.h"
#include "field_actor_commands.h"
#include "field_effect_player.h"
#include "field_modes.h"
#include "battle_members.h"
#include "battle_scene.h"
#include "battle_init.h"
#include "battle_models.h"
#include "battle_enemy.h"
#include "battle_appearance.h"
#include "battle_timing.h"
#include "battle_startup.h"
#include "battle_fade.h"
#include "battle_main.h"
#include "battle_main_tail.h"
#include "battle_message.h"
#include "battle_scheduler_start.h"
#include "battle_scheduler_main.h"
#include "battle_script_runtime.h"
#include "battle_action_exec.h"
#include "battle_effects.h"
#include "battle_controls.h"
#include "battle_fusion.h"
#include "battle_end.h"
#include "battle_return.h"
#include "field_scene_ownership.h"
#include "field_menu.h"
#include "field_world_map.h"
#include "portable_random.h"

namespace seraph {
inline bool battleScriptMusicLegacyBoundary(const std::string& reason) {
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    for(const int opcode:{3,4}) {
        const auto id=std::to_string(opcode);
        if(reason.find(" opcode="+id+" ")!=std::string::npos &&
            reason.find(": Opcode "+id+" has not been reconstructed: formation ")!=std::string::npos)return true;
    }
    return false;
}
inline bool battleScriptMessageLegacyBoundary(const std::string& reason) {
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    for(const int opcode:{5,6,12,13}) {
        const auto id=std::to_string(opcode);
        if(reason.find(" opcode="+id+" ")!=std::string::npos &&
            reason.find(": Opcode "+id+" has not been reconstructed: formation ")!=std::string::npos)return true;
    }
    return false;
}
inline bool battleScriptStealLegacyBoundary(const std::string& reason) {
    if(reason.rfind("BattleScene retained Native BattleScriptExec retained pc=",0)!=0)return false;
    for(const int key:{110,111,112,275})
        if(reason.find(": Actor parameter "+std::to_string(key)+": formation ")!=std::string::npos)return true;
    return false;
}
struct FieldAnimationBinding {
    std::shared_ptr<const BattleAnimation> data;
    std::vector<int> textures;
    FieldActorAnimationState clock;
    void release() {data.reset();textures.clear();clock={};}
};
// Scalar work not yet drawn by the inspection UI. Offsets identify original
// fields whose meaning is not established; no larger memory range is cleared.
struct FieldInitWork {
    float messageY=386,previousMessageY=386;
    std::array<int,2> messageMotion{}; // f8c4..f8c8
    std::array<std::uint32_t,22> selection{}; // f9d0..fa24
    std::array<int,30> miniMap{}; // fa28..fa9c; indices2..4 preserved
    std::array<int,16> dialogue{}; // 340..37f; pointer owners below
    std::vector<std::string> dialogueLines;
    std::vector<int> dialogueWidths;
    std::array<int,18> select{}; // 390..3d7
    std::array<int,16> shake{}; // da70..daaf
    std::array<int,12> farWork{}; // db18..db47
    std::array<int,8> background{}; // db68..db87
    bool messageSkipMode=false;
    bool mapNameEnabled=false,headerMapNameEnabled=false,noEventStart=false,autoSavePending=false;
    int mapNameId=0;
    bool mapNameScripted=false; // New event owner enters fingerprints only after ShowMapName.
    bool dialogueControlsScripted=false; // Preserve pre-adoption replay fingerprints.
    int miniMapMode=0,nextMiniMapMode=0,previousMap=-1;
};
struct FieldLifecycleEvidence {
    unsigned frame=0;
    std::string phase;
    std::size_t roots=0,events=0,layers=0,actorBindings=0,effectReferences=0;
};
// A read-only raster of the actual field owners. It can retain the stop screen
// after battle initialization releases the original shared texture range.
struct FieldStoryImage {
    ImagePixels pixels;
    std::vector<unsigned> layers,actors;
    unsigned farBindings=0;
};
inline constexpr char fieldStoryLoadLegacyBoundary[]="Story-change game-data loading is not implemented";
// Live field host. Owns the scene continuously across ModeInit, with a
// keyboard provider and an explicit PC RNG seed (not an Android RNG-parity claim).
class FieldStoryRuntime {
    friend class StoryReplay;
    friend struct NativeSaveAccess;
    std::string legacyBoundaryValidation_;
    bool fieldItemsRequested_=false,fieldMagicRequested_=false,fieldEquipmentRequested_=false,fieldEquipmentAutoRequested_=false;
    bool fieldSystemRequested_=false;
    bool fieldFormationRequested_=false;
    bool fieldAbilityRequested_=false;
    bool fieldJobRequested_=false;
    bool fieldRestRequested_=false;
    int fieldSystemSoundtrack_=0;
    bool legacyWalkingValidation_=false; // Exact 0.1.97 failed-input verification only.
    bool loadingSavedGame_=false; // ModeInit 0x10001 is entered only by enterLoadedGame.
    bool legacySystemMessageBoundaryEncountered_=false;
    bool legacyBattleVariableTextEncountered_=false;
public:
    explicit FieldStoryRuntime(const std::filesystem::path&,std::uint32_t randomSeed=0x53455241);
    FieldStoryRuntime(const FieldStoryRuntime&)=delete;
    FieldStoryRuntime& operator=(const FieldStoryRuntime&)=delete;
    FieldBanks banks;
    FieldSceneServices scene;
    FieldResources resources;
    std::unique_ptr<FieldActors> actors;
    std::unique_ptr<FieldEventLoop> loop;
    FieldEffectPlayer effectPlayer;
    FieldTileMap map;
    std::vector<FieldEvent> local;
    std::array<std::vector<FieldChip>,2> chipAttributes;
    std::array<FieldAnimationBinding,64> characterAnimations;
    std::array<FieldAnimationBinding,65> shadows;
    std::array<std::unique_ptr<FieldAnimationBinding>,3> farAnimations;
    std::unique_ptr<FieldAnimationBinding> background;
    std::vector<FieldScrollLayer> scroll;
    FieldInitWork work;
    FieldModeWork modeWork;
    FieldMusicClock musicClock;
    FieldMenu fieldMenu;
    std::optional<FieldShop> fieldShop;
    bool shopMagicPurchased=false;
    bool fieldShopOpen()const{return fieldShop&&fieldShop->active;}
    bool systemMenusAdopted=false;
    bool formationMenusAdopted=false;
    bool abilityMenuAdopted=false;
    bool jobMenuAdopted=false;
    FieldMenuHostAction menuHostAction=FieldMenuHostAction::none;
    FieldControlState playerControl; // Original fc20/fc21/fc24 keyboard state.
    FieldNames names;
    std::vector<std::string> mapNames;
    BattleEncounter battle;
    BattlePersistentState battlePersistent;
    BattleMemberTables memberTables;
    BattleFusionTable battleFusions;
    FieldBattleGame battleGame;
    std::vector<int> encounterMembers;
    std::optional<FieldLocation> encounterLocation;
    int encounterController=-1;
    bool encounterEffectOwned=false;
    bool battleSceneActorPrefixApplied=false;
    BattleSceneWork battleScene;
    BattleControls battleControls;
    BattleInitWork battleInit;
    std::array<BattlePlayerModel,13> battleModels;
    BattleEnemyWork battleEnemies;
    BattleAppearanceWork battleAppearance;
    bool battleEnemyRowsChecked=false;
    BattleStartATBWork battleStartATB;
    BattleAllocationTags battleAllocationTags;
    BattleInitTailWork battleInitTail;
    BattleEndWork battleEnd;
    BattleSceneEndWork battleSceneEnd;
    FieldSceneOwnership fieldScene;
    std::function<int(const std::string&)> fieldStringWidth;
    bool fieldSceneReleased=false;
    unsigned appearanceObservers=0;
    BattleFadeWork battleFade;
    BattleMainWork battleMain;
    BattleEffects battleEffects;
    BattleSchedulerStartWork battleSchedulerStart;
    BattleSchedulerMainWork battleSchedulerMain;
    BattleScriptRuntimeWork battleScriptRuntime;
    std::optional<FieldStoryImage> battleOpeningStage;
    std::array<std::uint32_t,14> encounterPresentationWork{}; // MtxEfcEventCtrl, drawing seam.
    std::vector<FieldLifecycleEvidence> lifecycle;
    std::optional<std::array<std::int32_t,6>> lastLoad;
    std::optional<FieldService> pendingService;
    std::optional<std::string> retainedBoundary;
    unsigned frame=0,mapGeneration=0,randomDraws=0;
    unsigned debugProfile=0; // Explicit desktop test profile, never a story unlock.
    // Opt-in player assists (docs/PORTABILITY_DECISIONS.md). Changed only by a
    // recorded StoryInput::Kind::assists, so journals replay them exactly.
    // encounters: 0 original, 1 half, 2 off. text: 0 original, 1 fast, 2 instant.
    // used is permanent once set: the session is no longer original-exact.
    struct Assists {int encounters=0,text=0;bool used=false;} assists;
    void setAssists(int encounters,int text);
    // One recorded StoryInput::Kind::boost: a setting of battlePersistent.boosts
    // or a one-time gift, which needs the field or its open menu.
    void setBoost(int id,int value);
    bool canGiveBoostGift()const;
    int mapId=-1,controlMember=-1,lookActorSlot=-1;
    FieldDispatch tick(std::uint32_t heldKeys=0,bool confirm=false);
    // Original init_load (ModeInit 0x10001) for a saved game: InitInit, clear the
    // scratch banks, LoadMap(map, layer, x, y, direction, 0). Native saves only.
    void enterLoadedGame(const std::array<std::int32_t,6>& request,bool resumeActors=false);
    void setFieldTextLayout(SentenceMeasure);
    // A battle script's message with its values filled in; throws for an unknown id.
    std::string battleMessageForPreview(int id){return battleScriptMessageText(id);}
    bool canOpenFieldMenu()const;
    FieldWorldMap makeWorldMap()const;
    void startDebugEncounter(int formationId,int backgroundId);
    bool canUseFieldTeleport()const;
    void useLegacyFieldTeleport(bool old){legacyFieldTeleport_=old;}
    bool legacyFieldTeleport()const{return legacyFieldTeleport_;}
    bool legacyFieldTeleportEncountered()const{return legacyFieldTeleportEncountered_;}
    void useLegacyChapterGate(bool old){legacyChapterGate_=old;}
    // Field HUD script buttons (op 0xa0): shown like SyncScriptButton; a press is read next frame.
    bool scriptButtonsShown()const;
    std::optional<int> confirmScriptButton()const;
    bool fieldInteractionAvailable()const;
    void pressScriptButton(int id);
    std::string scriptButtonLabel(const FieldScriptButton&);
    struct PendingScriptButton {int id=-1;bool select=false;};
    const std::optional<PendingScriptButton>& pendingScriptButton()const{return pendingScriptButton_;}
    // A mouse row for the open battle menu, consumed by the next battle frame.
    struct BattlePointer {int list=-1,row=-1;bool pick=false;};
    void pointBattleMenu(int list,int row,bool pick);
    bool battleMenuPointable()const;
    const std::optional<BattlePointer>& pendingBattlePointer()const{return battlePointer_;}
    bool legacyChapterGate()const{return legacyChapterGate_;}
    bool legacyChapterGateEncountered()const{return legacyChapterGateEncountered_;}
    void useLegacyEffectAnchors(bool old){legacyEffectAnchors_=old;}
    bool legacyEffectAnchors()const{return legacyEffectAnchors_;}
    bool legacyEffectAnchorsEncountered()const{return legacyEffectAnchorsEncountered_;}
    const std::filesystem::path& assetsRoot()const{return root_;}
    void requestFieldMenu(bool items=true,bool magic=true,bool equipment=true,bool automatic=true);
    void requestFieldSystemMenu(int soundtrack);
    void requestFieldFormationMenu(int soundtrack);
    void requestFieldAbilityMenu(int soundtrack);
    void requestFieldJobMenu(int soundtrack);
    // The Job profile plus save-point items (Tent, Cottage) in the Item screen.
    void requestFieldRestMenu(int soundtrack);
    bool fieldMenuRequested()const{return fieldRestRequested_;} // asked for and not open yet
    bool fieldRestMenuPending()const{return fieldRestRequested_;}
    bool fieldJobMenuPending()const{return fieldJobRequested_;}
    bool fieldAbilityMenuPending()const{return fieldAbilityRequested_;}
    bool fieldFormationMenuPending()const{return fieldFormationRequested_;}
    bool fieldSystemMenuPending()const{return fieldSystemRequested_;}
    int fieldSystemSoundtrack()const{return fieldSystemSoundtrack_;}
    bool menuHostReady()const;
    bool chapterGateVisible()const;
    bool chapterGateSaving()const;
    std::string chapterGateSaveNotice();
    const std::string& fieldSystemMessage(int);
    void acknowledgeMenuHostAction(FieldMenuHostAction);
    bool saveSceneOpen() const {return saveSceneOpen_;}
    // GameClass::SaveSceneExec kind 5 (op 0x55's "Clear save", StartSaveScene(5)): state 0 asks
    // system message 0x1a3 (save?), 1 is the host save page, 0x34 asks 0x1a4 (title without
    // saving?). Yes on 0x34 ends in TitleScene; a save ends the scene and the field resumes.
    struct ClearSave {int state=0,selection=0;bool awaitingResult=false;};
    std::optional<ClearSave> clearSave;
    // Op 0xaa: MenuInit(0x10), the World Map screen (MenuClass mode 0x10).
    std::optional<FieldWorldMap> worldMap;
    std::string worldMapText(int message);   // GetMessageData(0, id) for a place name
    std::string worldMapLabel(int id);       // GetSystemMessage(id): 0x1ea, 0x1eb, 0x1b8
    bool clearSaveSaving()const{return clearSave&&clearSave->state==1&&!clearSave->awaitingResult;}
    bool clearSaveAwaitingResult()const{return clearSave&&clearSave->state==1&&clearSave->awaitingResult;}
    std::string clearSavePrompt(); // The current yes/no prompt text, or empty.
    void clearSaveResult(bool saved); // Host: the clear-save page closed, with or without a save.
    bool fieldItemsPending()const{return fieldItemsRequested_;}
    bool fieldMagicPending()const{return fieldMagicRequested_;}
    bool fieldEquipmentPending()const{return fieldEquipmentRequested_;}
    bool fieldEquipmentAutoPending()const{return fieldEquipmentAutoRequested_;}
    std::string fieldCurrencyText() const;
    void useLegacyActorFrequencyWaits(bool);
    bool legacyActorFrequencyWaits() const;
    bool legacyActorFrequencyWaitsEncountered() const;
    void useLegacyActorRelativeWaits(bool);
    bool legacyActorRelativeWaits() const;
    bool legacyActorRelativeWaitsEncountered() const;
    void useLegacyActorLongWaits(bool);
    bool legacyActorLongWaitsEncountered() const;
    bool legacyActorFrequencyBoundaryEncountered() const;
    // The localized system messages that menus, shops and battles draw from. The original fills its table when the
    // first battle starts; here the first use reads it, because a game can open the party menu before any battle.
    const std::string& battleSystemMessage(int id) const {return battleMessages().at(std::size_t(id));}
    std::array<std::string,3> battleResultMemberText(unsigned slot) const;
    int loadedStoryBank() const {return loadedStoryBank_;}
    const InitialParty& partyGroups() const {return party_;} // Active side and member ids (status displays).
private:
    std::filesystem::path root_;
    Bytes constants_,types_,characterData_,resourceData_,mapBytes_;
    Bytes formationBytes_;
    StartingData starting_;
    bool fieldSavePoint();
    void allowFieldSave();
    void restoreParty();
    void shareBoostRewards();
    InitialParty party_;
    int loadedStoryBank_=0,commonStoryBank_=-1;
    std::vector<MapPackEntry> index_;
    std::vector<FieldEvent> common_;
    StoryMessages storyMessages_;
    int systemTextLanguage_=-1;
    std::vector<std::string> fieldSystemMessages_;
    std::vector<std::vector<std::string>> fieldItemText_;
    const std::vector<std::string>& battleMessages() const;
    mutable int battleMessagesLanguage_=-1;
    mutable std::vector<std::string> battleMessages_;
    std::vector<std::string> battleScriptMessages_;
    std::vector<std::shared_ptr<const BattleAnimation>> resourceParents_;
    PortableMt19937 random_; // Same sequence as std::mt19937, with a persistable state.
    int drawGameRandom(int bound);
    std::uint32_t previousMessageKeys_=0;
    FieldScriptKeys scriptKeys_;
    std::uint32_t previousBattleKeys_=0;
    MenuKeyRepeat menuRepeat_; // held directions in the party menu, shops and battle lists
    std::optional<BattlePointer> battlePointer_;
    std::optional<PendingScriptButton> pendingScriptButton_;
    bool legacyFieldTeleport_=false,legacyFieldTeleportEncountered_=false;
    bool legacyChapterGate_=false,legacyChapterGateEncountered_=false;
    bool saveSceneOpen_=false; // GameClass::StartSaveScene(0) until the host acknowledges.
    void enterTitleScene(); // ChangeMainFunc to TitleScene: the field scene ends, the host shows its title.
    void advanceClearSave(std::uint32_t pressed);
    void refreshWorldMapIcons(FieldWorldMap&)const;
    // Drawn-position battle effect anchors: only while a journal recorded before 0.1.220 (other
    // than 0.1.217's) replays its history; the original's destination anchors otherwise.
    bool legacyEffectAnchors_=false,legacyEffectAnchorsEncountered_=false;
    std::unique_ptr<FieldActorCommands> actorCommands_;
    Bytes readMap(int id) const;
    void loadStoryData(int scenario,int destination);
    void loadCommonEvents();
    FieldMessageContent layoutFieldMessage(int bank,int id,int width);
    std::string parseStoryText(const std::string&,const FieldNames&);
    void loadFieldTextTables();
    std::string fieldItemName(int);
    std::string battleMessageText(int id);
    std::string battleScriptMessageText(int id);
    std::string parseBattleMessage(const std::string&,const BattleResultTextReferences& result={});
    void record(const char* phase);
    void releaseProcess();
    void endFieldScene();
    void leaveBattleScene();
    void enterBattleScene();
    void initInit();
    void loadMap(const std::array<std::int32_t,6>&);
    void initScroll();
    void bindCharacter(unsigned);
    void setControlMember(int position);
    void loadShadow();
    std::shared_ptr<const BattleAnimation> resourceParent(unsigned entry);
    void loadFar(int entry,int palette);
    void loadBackground(int entry,int palette,int speedX,int speedY);
    std::vector<int> bindFieldResourceImages(const BattleAnimation&,int palette);
    void transition();
    void moveActors(bool dash,bool safeShortWalk);
    void moveAutomatic(unsigned slot);
    void movePlayer(unsigned slot,bool dash,bool safeShortWalk);
    FieldEventSelection playerSelection()const;
    void finishPlayerInput(bool selectPressed);
    void moveView();
    bool applyBattleTimedStatus(unsigned,unsigned,int);
    void setBattleTimedStatus(unsigned,unsigned,int);
    bool checkAutomaticPlayerCommand(unsigned);
    bool advanceGradualStone(unsigned,int);
    void checkBattleActivateParameters(bool);
    void setBattleActorWaitAnimation(unsigned);
    bool executeBattleScript();
    void refreshBattlePlayerModel(unsigned);
    bool retainAsciiSentences() const;
    void setBattleJoinPartyMember(int slot,int character);
    void setBattleJoinPlayer(unsigned slot,int character);
    void enterBattleJoinActor(unsigned slot);
    void releaseBattleActorWaitEffect(unsigned);
    void clearBattleActorWaitEffect(unsigned);
    void setBattleBackgroundEffect(unsigned slot,unsigned bank,int entry,unsigned variant);
    void freeBattleBackgroundEffect(unsigned slot);
    void hideBattleActorStatus(unsigned);
    void setBattleFieldElementPalette(unsigned mask,bool expiring);
    void transformEnemy(unsigned,bool);
    void loadEnemyTransformModel(unsigned,int,int);
    void stepEnemyTransformation(unsigned);
    void killBattleActor(unsigned,bool);
    void reviveBattleActor(unsigned);
    bool legacyStaticCursePaletteEncountered_=false;
    bool* retainStaticCursePalette();
};
}
