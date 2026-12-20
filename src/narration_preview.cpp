#include "text_utf8.h"
#include "battle_spells.h"
#include "artwork_overlay.h"
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "field_resources.h"
#include "field_runtime.h"
#include "field_effect_player.h"
#include "field_story.h"
#include "field_story_render.h"
#include "field_map_name.h"
#include "field_minimap.h"
#include "field_dialog_control.h"
#include "battle_render.h"
#include "battle_hud.h"
#include "battle_ailment_draw.h"
#include "battle_equipment.h"
#include "battle_fade.h"
#include "battle_victory.h"
#include "battle_item_result.h"
#include "preview_buffer.h"
#include "preview_scale.h"
#include "preview_display.h"
#include "app_display_menu.h"
#include "app_gameplay_menu.h"
#include "app_title_menu.h"
#include "pixel_text.h"
#include "scene_fast_forward.h"
#include "game_data_package.h"
#include "preview_controls.h"
#include "desktop_save_files.h"
#include "desktop_battle_layout.h"
#include "desktop_layout_probe.h"
#include "preview_clock.h"
#include "presentation.h"
#include "presentation_layers.h"
#include "menu_canvas.h"
#include "preview_ui.h"
#include "audio_runtime.h"
#include "audio_settings.h"
#include "story_save.h"
#include "native_save.h"
#include "debug_profile.h"
#include "debug_story_inspector.h"
#include "debug_stop_history.h"
#include "debug_battle_inspector.h"
#include "debug_retry_bookmarks.h"
#include "manual_issue_capture.h"
#include "checkpoint_compare.h"
#include "story_capture.h"
#include <sstream>
#include <cstdio>
#include <cwchar>
#include "title_menu.h"
#include <chrono>
#include <future>
#include <ctime>
#include <algorithm>
#include <tuple>
#include <iostream>
#include <memory>
#include <fstream>
#include <cstring>
#include <iomanip>

namespace {
using namespace seraph;
constexpr int canvasWidth=960,canvasHeight=736;
std::filesystem::path root;
std::unique_ptr<FieldStoryRuntime> story;
std::unique_ptr<AudioRuntime> audio;
bool audioEnabled=true,audioMuted=false;int audioVolume=50;
std::string audioError;
Soundtrack audioSoundtrack=Soundtrack::original;
std::filesystem::path audioSettingsFile,gameplaySettingsFile;
GameplayPreferences gameplayOptions;
bool developerFlag=false; // --developer
bool developerMode(){return gameplayOptions.developer||developerFlag;}
SceneFastForward fastForward;
void flushSeen() {
    try{fastForward.flush();}catch(const std::exception& e){std::cerr<<"Seen scenes: "<<e.what()<<'\n';}
}
std::string settingsError;
bool audioOptionsOpen=false;
FieldSceneServices* scene=nullptr;
std::unique_ptr<Gdiplus::Font> font;
// Keep historical replay measurements stable: changing them invalidates saves.
std::unique_ptr<Gdiplus::Font> layoutFont;
std::unique_ptr<Gdiplus::PrivateFontCollection> pixelFonts;
std::unique_ptr<Gdiplus::FontFamily> pixelFamily;
// Pixel-font em size for g's current transform: whole device pixels per
// font pixel, the same rule as the SDL frontend (pixel_text.h).
Gdiplus::REAL pixelEm(const Gdiplus::Graphics& g,Gdiplus::REAL size){
    Gdiplus::Matrix m;g.GetTransform(&m);Gdiplus::REAL e[6]{};m.GetElements(e);
    return Gdiplus::REAL(pixelFontEm(size,std::hypot(e[0],e[1])));
}
std::unique_ptr<Gdiplus::Bitmap> measuringImage;
std::unique_ptr<Gdiplus::Graphics> measuring;
std::unique_ptr<Gdiplus::StringFormat> format;
std::filesystem::path loadedLogo;
std::unique_ptr<Gdiplus::Image> titleLogo;
unsigned frame=0;
bool paused=false,gameplayPaused=false,minimapShown=true;
int battleQuickRow=-1;
struct BattleBackRequest {std::uint64_t actor;int mode;bool targeting;};
std::optional<BattleBackRequest> battleBack;
bool battleRunRequested=false,battleAutoRequested=false;
std::optional<FieldWorldMap> desktopWorldMap;
struct FieldConfirmChoice {int button;int row=0;};
std::optional<FieldConfirmChoice> fieldConfirmChoice;
constexpr int fieldChoiceX=206,fieldChoiceY=130,fieldChoiceWidth=228,fieldChoiceRowHeight=25;
constexpr int configTabX=352,configTabWidth=140,configTabY=4,configTabHeight=24;
bool startBattleArt=true,battleArt=true;
std::optional<BattleRenderAssets> battleArtAssets;
std::optional<ArtworkOverlay> mobileArtwork;
std::optional<std::filesystem::path> artworkDirectory;
std::set<std::filesystem::path> disabledArtwork;
std::future<ArtworkOverlay> pendingArtwork;
bool useMobileArtwork=false;
std::string artworkError;
std::wstring artworkNotice;
std::chrono::steady_clock::time_point artworkNoticeUntil;
std::string battleArtError;
std::array<bool,256> heldKeys{};
std::array<bool,256> padKeys{};
DesktopControls controls;
int bindingRow=0;
bool bindController=false,capturingBinding=false;
unsigned priorPad=0;
bool suppressPadConfirm=false;
ControllerChords controllerChords;
bool waitForPadRelease=false;
unsigned capturedChord=0;
unsigned capturedPadHeld=0;
constexpr LPARAM logicalControllerInput=1L<<27;
FrontPage controlsBack=FrontPage::options,windowColorsBack=FrontPage::options,displayBack=FrontPage::options;
int controlsBackRow=4,windowColorsBackRow=5,displayBackRow=3,gameplayBackRow=6,partyConfigRow=0;
bool controllerPrompts=false;
std::wstring actionPrompt(int action);
std::wstring menuPrompts();
std::wstring gameplayPromptText(const std::string& text);
unsigned windowColorCorner=0;
FrontPage debugBack=FrontPage::game;
int debugBackRow=0;
DebugScenario debugScenario;
DebugStoryInspection storyInspection;
std::size_t storyInspectionPage=0;
constexpr std::size_t inspectorRowsPerPage=8;
constexpr int storyInspectorFromEnd=9,stopHistoryFromEnd=8,battleInspectorFromEnd=7,retryBookmarksFromEnd=6,manualIssueFromEnd=5,checkpointCompareFromEnd=4;
std::vector<DebugStopBundle> stopHistory;
std::size_t selectedStop=0;
bool confirmStopLoad=false;
DebugBattleInspection battleInspection;
std::deque<std::string> battleRecent;
bool revealBattleEnemies=false,showBattleRecent=false;
std::size_t battleInspectionPage=0;
std::vector<DebugRetryBookmark> retryBookmarks;
std::size_t retrySelection=0;
constexpr std::size_t retryRowsPerPage=6;
std::optional<std::string> retryName,pendingRetryCapture;
bool retryExact=false,retryNameSelected=false,confirmRetryLoad=false;
struct CompareSource {std::string label;std::variant<std::filesystem::path,DebugStopBundle> source;};
struct CompareReading {
    unsigned side=0;
    std::array<std::unique_ptr<CheckpointComparisonState>,2> values;
    std::unique_ptr<StorySuspendReplay> replay;
};
std::vector<CompareSource> compareSources;
std::array<std::size_t,2> compareSelection{};
std::optional<CompareReading> compareReading;
std::optional<std::vector<CheckpointChange>> compareResult;
std::size_t comparePage=0;
constexpr std::size_t compareRowsPerPage=6;
std::optional<std::string> debugNumber;
struct DebugField {
    const wchar_t* label;
    int DebugScenario::*value;
    int minimum,maximum;
    const wchar_t* defaultLabel=nullptr;
};
constexpr std::array<DebugField,17> debugFields{{
    {L"Gil", &DebugScenario::gil,-1,99999999,L"Keep"},
    {L"Item ID", &DebugScenario::item,0,639,L"Keep"},
    {L"Item count", &DebugScenario::quantity,0,99},
    {L"Party slot", &DebugScenario::partySlot,1,5},
    {L"Member ID", &DebugScenario::member,-2,23,L"Keep"},
    {L"Unlock jobs and abilities", &DebugScenario::unlock,0,1,L"No"},
    {L"Restore HP, MP, and status", &DebugScenario::heal,0,1,L"No"},
    {L"Flag bank", &DebugScenario::flagBank,1,5},
    {L"Flag index", &DebugScenario::flagIndex,-1,511,L"Keep"},
    {L"Flag value", &DebugScenario::flagValue,0,1},
    {L"Map ID", &DebugScenario::map,-1,9999,L"Stay"},
    {L"Tile X", &DebugScenario::x,0,1023},
    {L"Tile Y", &DebugScenario::y,0,1023},
    {L"Facing", &DebugScenario::direction,0,3},
    {L"RNG seed", &DebugScenario::seed,-1,INT32_MAX,L"Keep"},
    {L"Formation ID", &DebugScenario::formation,-1,32767,L"Field only"},
    {L"Battle background", &DebugScenario::background,0,255}
}};
std::optional<SuspendRecording> suspendRecording;
std::unique_ptr<StorySuspendReplay> suspendReplay;
struct ParkedGame {
    std::unique_ptr<FieldStoryRuntime> story;
    std::unique_ptr<AudioRuntime> audio;
    StoryJournal journal;
    std::optional<SuspendRecording> suspendRecording;
    std::optional<BattleRenderAssets> battleArtAssets;
    std::string stopped,battleArtError;
    bool battleArt=false;
    bool paused=false,nativeSession=false;
    std::deque<std::string> battleRecent;
    ManualIssueInputs issueInputs;
};
std::optional<ParkedGame> debugReturn,parkedScenario;
std::string stopped;
Bytes fieldConstants;
PreviewBuffer windowBuffer,gameFrameBuffer;
struct PresentedGameFrame {unsigned frame,generation;int map;};
std::optional<PresentedGameFrame> presentedGameFrame;
ManualIssueInputs issueInputs;
PreviewDisplay display;
TitleMenu front;
StoryJournal journal;
const StoryJournal& captureJournal(){return suspendRecording?suspendRecording->save.journal:journal;}
std::unique_ptr<StoryCapture> automaticCapture;
std::optional<BattleHudAssets> battleHudAssets;
std::uint32_t storySeed=0x53455241;
std::filesystem::path saveDirectory;
std::filesystem::path testDiagnosticDirectory;
std::filesystem::path recoveryDirectory;
std::filesystem::path legacyTestCheckpoint,testCheckpoint,debugTestCheckpoint;
std::optional<std::uint64_t> assetFingerprint,replayDataFingerprint;
std::optional<GameDataIdentity> gameDataIdentity;
std::unique_ptr<StoryReplay> replay;
std::string frontNotice;
bool quickSaveValid=false;
// The title rows shared with Linux, plus the Windows-only Replay States row.
// Developer mode (owner decision): debug tools, panels, Replay States and
// technical stop text only when turned on in Gameplay, by --developer, or in
// the built-in tests.
bool developerMode();
bool debugPanels(){return display.debug&&developerMode();}
TitleState titleState(){front.replayStates=developerMode();return {front.hasGame,front.hasQuickSave,quickSaveValid,front.hasRecovery,front.replayStates};}
FrontPage loadingReturn=FrontPage::load;
int loadingRow=0;
// The in-game party menu (Save, Quick Save) is the only writer of native
// *.ffsave files; title Load Game / Continue Quick Save read them. Save and
// Load States (*.ffs replay checkpoints) are F5 / F6, the pause menu and the
// title's Load State.
bool replayStates=false;
bool confirmingGameLoad=false;
// A session started from a native save can capture map-entry recovery and
// diagnostics, but has no complete journal for .ffs replay states.
bool nativeSession=false;
std::optional<std::filesystem::path> pendingNativeLoad;
void handleSystemMenuRequest();
void refreshQuickSave();
void refreshRecovery();
void setHostSoundtrack(Soundtrack);
void openControls(FrontPage);
void openWindowColors(FrontPage);
void openDebugTools();
void captureManualIssue();
std::uint64_t checkedAssets();
std::uint64_t checkedReplayData();
const GameDataIdentity& checkedIdentity();
Soundtrack effectiveSoundtrack(){return story&&story->battlePersistent.configSoundtrack>=0?Soundtrack(story->battlePersistent.configSoundtrack):audioSoundtrack;}
bool debugScenarioActive(){return story&&story->debugProfile==scenarioDebugProfile;}
void synchronizeConfigAudio(){if(audio&&story){audio->setCategoryVolumes(story->battlePersistent.configBgmVolume,story->battlePersistent.configSeVolume);audio->setSoundtrack(effectiveSoundtrack());}}
struct SaveSlot {
    bool exists=false,valid=false,debug=false;
    std::string label="Empty slot";
    std::string location,leader,playTime;
    std::array<std::optional<NativeSaveMember>,5> party;
    int gil=0,story=0;
};
std::array<SaveSlot,totalSaveSlots> saveSlots;
std::filesystem::path slotPath(int slot){
    if(slot<0||slot>=totalSaveSlots)throw std::runtime_error("Save slot is unavailable.");
    // Keep the original debug file on disk when adding a normal Save 4.
    if(slot==debugSaveSlot)return saveDirectory/"slot-4.ffs";
    if(slot==3)return saveDirectory/"slot-4-normal.ffs";
    return saveDirectory/("slot-"+std::to_string(slot+1)+".ffs");
}
std::filesystem::path nativeSlotPath(int slot){
    if(slot<0||slot>=totalSaveSlots)throw std::runtime_error("Save slot is unavailable.");
    return saveDirectory/(slot==debugSaveSlot?std::string("debug.ffsave"):"save-"+std::to_string(slot+1)+".ffsave");
}
std::string saveSlotName(int slot){return slot==debugSaveSlot?"Debug save":"Save "+std::to_string(slot+1);}
constexpr const char* wrongSaveSlot(bool debug){
    return debug?"Debug games can only be written to the Debug save.":"The Debug save is reserved for debug games.";
}
std::uint64_t layoutFingerprint();
void configureStory(FieldStoryRuntime&);
void refreshSlots();
void activateMenu(HWND);
void returnFromMenu();
void displayAdjust(HWND,int,int);
std::wstring wide(const std::string& text) {return utf8ToWide(text);} // msd text is UTF-8; ASCII is unchanged.
std::wstring wideSaveLabel(const std::string& text) {
    const int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),int(text.size()),nullptr,0);
    if(!size)return wide(text);
    std::wstring result(std::size_t(size),L'\0');
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),int(text.size()),result.data(),size);
    return result;
}
const std::string previewTitle=std::string("FFSeraph ")+checkpointRuntime;
const std::wstring previewWindowTitle=wide(previewTitle);
void saveGameplayOptions() {
    if(gameplaySettingsFile.empty())return;
    try{saveGameplayPreferences(gameplaySettingsFile,gameplayOptions);settingsError.clear();}
    catch(const std::exception& e){settingsError=e.what();std::cerr<<"Gameplay options: "<<settingsError<<'\n';}
}
void saveAudioOptions() {
    if(audioSettingsFile.empty())return;
    try{saveAudioPreferences(audioSettingsFile,{audioVolume,audioMuted,audioSoundtrack});settingsError.clear();}
    catch(const std::exception& e){settingsError=e.what();std::cerr<<"Audio settings: "<<settingsError<<'\n';}
}
bool inGameFiles();
bool inBattle(){return story&&story->battleGame.current==4;}
bool battleQuickAvailable(){
    if(!inBattle()||!stopped.empty())return false;
    const auto v=story->battle.view();
    return v.i32(0x6de8)==2&&v.i32(0x6dfc)==2&&!v.u8(0x7d78);
}
void resetBattleQuickMenu(){battleQuickRow=-1;battleRunRequested=battleAutoRequested=false;battleBack.reset();}
void updateAudioPause(){if(audio)audio->pause(paused || (gameplayPaused&&!inBattle()) || !stopped.empty() || (!front.playing() && !inGameFiles() && ((front.page!=FrontPage::options&&front.page!=FrontPage::display&&front.page!=FrontPage::gameplay) || front.back==FrontPage::title)));}
void setGameplayPaused(bool value) {
    gameplayPaused=value;battleBack.reset();heldKeys.fill(false);padKeys.fill(false);
    updateAudioPause();
    if(audio&&inBattle()&&story->battle.view().i32(0x6de8)==2) {
        try{audio->battlePauseCue();}
        catch(const std::exception& e){std::cerr<<"Battle pause audio: "<<e.what()<<'\n';}
    }
}
void pollMusic() {
    if(!audio)return;
    try {
        audio->pump(scene);
        if(audioError!=audio->warning()){audioError=audio->warning();if(!audioError.empty())std::cerr<<"Music: "<<audioError<<'\n';}
    }catch(const std::exception& e){audioError=e.what();std::cerr<<"Audio: "<<audioError<<'\n';audio.reset();if(scene)scene->playingBgm.reset();}
}
int measure(const std::string& text) {
    // Original glyph drawing advances one glyph at a time. Do not introduce kerning.
    int width=0;
    for(const wchar_t wc:utf8ToWide(text)) if(wc!=L'\n') {
        Gdiplus::RectF bounds;
        if(measuring->MeasureString(&wc,1,layoutFont.get(),Gdiplus::PointF(0,0),format.get(),&bounds)!=Gdiplus::Ok)
            throw std::runtime_error("Windows glyph measurement failed");
        width+=int(bounds.Width);
    }
    return width;
}
std::uint64_t layoutFingerprint() {
    std::uint64_t value=14695981039346656037ULL;
    for(int c=33;c<127;++c){value^=std::uint64_t(measure(std::string(1,char(c))));value*=1099511628211ULL;}
    return value;
}
void configureStory(FieldStoryRuntime& runtime) {
    runtime.setFieldTextLayout(measure);
}
std::unique_ptr<StorySuspendReplay> desktopSuspendReplay(StorySuspend save) {
    // Keep the recorded measurements for the lifetime of the restored session,
    // including any later inputs added to its bounded journal.
    if(save.layout==storyFixedWidth10Layout)
        return std::make_unique<StorySuspendReplay>(std::move(save),root,configureStoryFixedWidth10,
            checkedIdentity(),storyFixedWidth10Layout);
    return std::make_unique<StorySuspendReplay>(std::move(save),root,configureStory,
        checkedIdentity(),layoutFingerprint());
}
void startAudio(bool restore=false) {
    audio.reset();audioError.clear();
    if(restore && scene){
        // Resume the current track from its beginning; never replay old effects.
        if(scene->soundReservation)scene->soundReservation->pending=true;
        if(scene->soundEffectReservation)scene->soundEffectReservation->pending=false;
        if(scene->secondarySoundEffectReservation)scene->secondarySoundEffectReservation->pending=false;
        if(scene->bgmFade)scene->bgmFade->mode=-1;
    }
    if(audioEnabled)try {
        // Music streams from its Ogg (G3); memory no longer grows with track length.
        audio=std::make_unique<AudioRuntime>(root,createWindowsAudioOutput(),createBackgroundMusicLoader(96U*1024*1024,openVorbisStreamFile));
        audio->setVolume(audioVolume);audio->setMuted(audioMuted);synchronizeConfigAudio();
        if(restore)audio->synchronize(*scene);
    }catch(const std::exception& e){audioError=e.what();std::cerr<<"Audio: "<<audioError<<'\n';}
}
FieldDispatch recordedInput(const StoryInput& input) {
    std::optional<DebugBattleSample> battleBefore;
    if(story->battleGame.current==4)battleBefore=debugBattleSample(*story);
    issueInputs.attempting(story->frame,input);
    if(automaticCapture&&!debugScenarioActive())automaticCapture->attempting(input);
    if(!nativeSession)journal.append(input);
    const auto result=applyStoryInput(*story,input);
    issueInputs.finished(result.service.has_value());
    if(battleBefore)try{observeDebugBattle(*story,*battleBefore,battleRecent);}catch(const std::exception&){battleRecent.clear();}
    if(suspendRecording&&!result.service){
        const bool atLimit=suspendRecording->actions==StorySuspend::maxInputs;
        suspendRecording->append(input);
        if(atLimit&&automaticCapture&&!debugScenarioActive())automaticCapture->startNativeSession();
    }
    if(automaticCapture&&!debugScenarioActive()&&!result.service)automaticCapture->succeeded(*story,captureJournal());
    return result;
}
void setHostSoundtrack(Soundtrack value){
    audioSoundtrack=value;
    if(story&&story->systemMenusAdopted&&stopped.empty()&&!story->retainedBoundary){StoryInput a;a.kind=StoryInput::Kind::menuSoundtrack;a.amount=int(value);recordedInput(a);}
    if(audio)audio->setSoundtrack(value);saveAudioOptions();
}
void reset() {
    fieldConfirmChoice.reset();partyConfigRow=0;
    battleRecent.clear();
    issueInputs.clear();presentedGameFrame.reset();
    auto candidate=std::make_unique<FieldStoryRuntime>(root);configureStory(*candidate);
    audio.reset();story=std::move(candidate);scene=&story->scene;heldKeys.fill(false);journal.clear();nativeSession=false;
    debugReturn.reset();parkedScenario.reset();suspendRecording.reset();
    storySeed=0x53455241;if(automaticCapture)automaticCapture->startSession(*story,journal,storySeed);
    frame=0;paused=false;resetBattleQuickMenu();gameplayPaused=false;desktopWorldMap.reset();fastForward.stop();audioOptionsOpen=false;stopped.clear();battleArt=startBattleArt;battleArtAssets.reset();battleArtError.clear();
    front.hasGame=true;front.open(FrontPage::game);frontNotice.clear();startAudio();
}
bool showTitleAfterDefeat() {
    if(!story || story->battleGame.current!=1)return false;
    audio.reset();scene=nullptr;story.reset();journal.clear();suspendRecording.reset();
    issueInputs.clear();presentedGameFrame.reset();
    heldKeys.fill(false);paused=false;resetBattleQuickMenu();gameplayPaused=false;desktopWorldMap.reset();fastForward.stop();audioOptionsOpen=false;stopped.clear();
    battleArtAssets.reset();battleArtError.clear();
    front.hasGame=false;front.open(FrontPage::title);frontNotice.clear();
    if(debugReturn){
        openDebugTools();front.row=5;frontNotice="Scenario ended. Resume your previous game.";
        return true;
    }
    refreshSlots();refreshQuickSave();refreshRecovery();
    return true;
}
bool battleStop() {return story->battleGame.current==4 && !stopped.empty();}
void prepareBattleArt() {
    if(story->battleGame.current!=4){battleArtAssets.reset();battleArtError.clear();return;}
    if(!story->battleInitTail.completed || battleArtAssets || !battleArtError.empty()) return;
    try {
        auto assets=prepareBattleRenderAssets(*story);
        const auto image=renderBattleStory(*story,assets,BattleRenderMode::setupInspection);
        std::cout<<"BATTLE_ART background="<<assets.background<<" palette="<<assets.palette<<" actors=";
        for(auto slot:image.actors) std::cout<<slot<<',';
        std::cout<<" commands="<<image.commands.size()<<"; read-only battle art; desktop command controls are separate\n";
        battleArtAssets=std::move(assets);
    } catch(const std::exception& e) {battleArtError=e.what();std::cerr<<"Battle art preparation: "<<battleArtError<<'\n';}
}
void writeStopReport(std::ostream& out) {
    if(!story)return;
    out<<previewTitle<<"\nframe="<<story->frame<<" map="<<story->mapId<<" generation="<<story->mapGeneration
       <<" game_mode="<<story->battleGame.current<<"\n"<<stopped<<'\n';
    if(story->scene.mapChange&&story->scene.mapChange->load) {
        const auto& target=*story->scene.mapChange->load;
        out<<"Pending map="<<target[0]<<" layer="<<target[1]<<" x="<<target[2]<<" y="<<target[3]<<" reload="<<target[5]<<'\n';
    }
    out<<"Audio enabled="<<audioEnabled<<" available="<<bool(audio)<<" muted="<<audioMuted<<" volume="<<audioVolume<<" error="<<audioError<<'\n';
    out<<"Soundtrack="<<(effectiveSoundtrack()==Soundtrack::chiptune?"chiptune":"original")<<" loading="<<(audio && audio->loading())<<" settings_error="<<settingsError<<'\n';
    if(audio) {
        for(unsigned i=0;i<3;++i){const auto& c=audio->channels()[i];out<<"Audio channel="<<i<<" bank="<<c.kind<<" id="<<c.id<<" loop="<<c.loop<<" starts="<<c.starts<<" stops="<<c.stops<<" gain="<<c.gain<<" file="<<c.file.filename().string()<<'\n';}
        const auto cache=audio->cacheStats();out<<"Music cache_bytes="<<cache.bytes<<" entries="<<cache.entries<<" decoded="<<cache.decoded<<" hits="<<cache.hits<<" cancelled="<<cache.cancelled<<'\n';
    }
    if(story->loop && !story->loop->trace().empty()) {
        const auto& at=story->loop->trace().back();out<<"Last field source event="<<at.event<<" block="<<at.block<<" payload="<<at.sourceOffset<<'\n';
    }
    if(battleArtAssets) out<<"Battle art prepared: background="<<battleArtAssets->background<<" palette="<<battleArtAssets->palette
        <<" displayed="<<battleArt<<"; read-only battle art, desktop command controls are separate\n";
    if(!battleArtError.empty()) out<<"Battle art preparation error: "<<battleArtError<<'\n';
    if(story->battleStartATB.completed) {
        const auto player=story->battle.actor(0),enemy=story->battle.actor(5);
        out<<"ATB startup: base="<<story->battle.view().i32(0x7e8c)<<" Sol="<<player.i32(0x408)<<'/'<<player.i32(0x40c)
           <<" enemy="<<enemy.i32(0x408)<<'/'<<enemy.i32(0x40c)<<" enemy_row="<<enemy.i32(0xa0)
           <<" RNG="<<story->battlePersistent.random.used()<<'\n';
    }
    if(story->battleInitTail.completed) {
        out<<"InitBtl completed: return="<<story->battleInitTail.result<<" current/requested="
           <<story->battle.view().i32(0x6de8)<<'/'<<story->battle.view().i32(0x6dec)
           <<" BGM="<<(scene->soundReservation?scene->soundReservation->id:-1)<<" playback unknown="<<!scene->playingBgm.has_value()
           <<" allocation_tag="<<story->battleAllocationTags.current<<" stack="<<story->battleAllocationTags.count<<" object_order=";
        for(unsigned i=0;i<story->battleInitTail.objectOrder.size();++i)out<<(i?",":"")<<story->battleInitTail.objectOrder[i];
        out<<" embedded_phases="<<story->battleModels[0].clock.phase<<','<<story->battleModels[5].clock.phase
           <<" executions="<<(story->battleInit.playerBeforeModel?story->battleInit.playerBeforeModel->executions:0)<<','<<(story->battleEnemies.objects[0]?story->battleEnemies.objects[0]->executions:0)<<'\n';
        out<<"Battle fade-in: frames="<<story->battleFade.frames<<" group_preparations="<<story->battleFade.groupPreparations
           <<" scene_counter="<<story->battle.view().u32(0x7dbc)<<" timer="<<story->battle.view().u32(0x6df0)
           <<" group="<<story->battle.view().i32(0x816c)<<'/'<<story->battle.view().u32(0x8170)
           <<" wait="<<story->battle.view().i32(0x7df8)<<'/'<<story->battle.view().u32(0x7df4)
           <<" before_BattleMain="<<story->battleFade.mainPending<<'\n';
        out<<"BattleMain startup: frames="<<story->battleMain.completedFrames<<" gates="<<story->battleMain.gateCalls
           <<" group_preparations="<<story->battleMain.groupPreparations<<" BCframe="<<story->battle.view().u32(0)
           <<" phase="<<story->battle.view().i32(0x6dfc)<<" tail_stage="<<story->battleMain.tailStage
           <<" before_BattleScadule="<<story->battleMain.schedulerPending<<'\n';
        out<<"Battle scheduler startup: passes="<<story->battleSchedulerStart.passes
           <<" stage="<<story->battleSchedulerStart.stage<<" next_actor="<<story->battleSchedulerStart.nextActor
           <<" before_BattleScaduleMain="<<story->battleSchedulerStart.mainPending
           <<" top_message="<<unsigned(story->battle.view().u8(0x7c6c))<<'/'<<story->battle.view().i32(0x7d70)
           <<" wait_poses="<<unsigned(story->battle.actor(0).u8(0x505))<<','<<unsigned(story->battle.actor(5).u8(0x505))<<'\n';
        out<<"Live battle script: instructions="<<story->battleScriptRuntime.instructions
           <<" completed_frames="<<story->battleScriptRuntime.completedFrames
           <<" top="<<story->battle.view().i32(0x81c0)<<" sequence="<<story->battle.view().i32(0x8130)
           <<" cursor="<<story->battleScriptRuntime.cursor<<" saved_pc="<<story->battle.view().u32(0x81e0)
           <<" saved_opcode="<<story->battle.view().u32(0x81e4)
           <<" no_death="<<unsigned(story->battle.actor(0).u8(0x62f))<<','<<unsigned(story->battle.actor(5).u8(0x62f))
           <<" main_stage="<<story->battleSchedulerMain.stage<<'\n';
        out<<"Live battle turn: scheduler_ticks="<<story->battle.view().i32(0x7dc0)
           <<" command_queue="<<story->battle.view().i32(0x8058)<<'/'<<story->battle.view().i32(0x805c)
           <<" enemy_debt="<<story->battle.view().i32(0x7e80)
           <<" turns="<<story->battle.actor(0).i32(0x19c)<<','<<story->battle.actor(5).i32(0x19c)
           <<" charge="<<story->battle.actor(5).i32(0x410)<<'/'<<story->battle.actor(5).i32(0x414)
           <<" result="<<story->battle.actor(5).u32(0xbc)
           <<" regen="<<story->battle.view().i32(0x14c)<<','<<story->battle.view().i32(0x150)<<'\n';
        for(unsigned slot=0;slot<5;++slot)if(story->battle.actor(slot).u8(0)){
            const auto a=story->battle.actor(slot);const auto& m=story->battleModels[slot];
            out<<"Party actor="<<slot<<" HP="<<a.i32(0x30)<<" row="<<a.i32(0xa0)<<" base="<<a.i32(0x63c)
               <<" moving="<<m.placement.moving<<" action="<<a.i32(0x508)<<" depth="<<a.i32(0x608)<<" acting="<<unsigned(a.u8(0x504))
               <<" ATB="<<a.i32(0x408)<<" focus="<<a.i32(0x1fc)<<" power="<<a.i32(0x200)<<" flag="<<bool(a.u32(0xb8)&0x80000U)<<'\n';
        }
        out<<"Live attack request: target_count="<<story->battle.view().u32(0x7e9c)
           <<" target_handle="<<story->battle.view().u64(0x7ea0)<<" attack_count="<<story->battle.view().u32(0x7f08)
           <<" target_mode="<<story->battle.view().i32(0x81f0)<<" target_slot="<<story->battle.view().i32(0x81f4)
           <<" chosen_handle="<<story->battle.actor(5).u64(0x618)<<" command="<<story->battle.actor(5).i32(0x418)
           <<" commands="<<story->battlePersistent.commands.size()<<" play_action="<<story->battle.view().i32(0x81c4)
           <<" pending="<<story->battle.view().i32(0x8134)<<'/'<<story->battle.view().i32(0x8138)
           <<" action="<<story->battle.actor(5).i32(0x508)<<" action_sequence="<<story->battle.actor(5).i32(0x50c)
           <<" action_depth="<<story->battle.actor(5).i32(0x608)<<" acting="<<unsigned(story->battle.actor(5).u8(0x504))
           <<" RNG="<<story->battlePersistent.random.used()<<'\n';
        const auto& trace=story->battleScriptRuntime.trace;const auto first=trace.size()>256?trace.size()-256:0;
        out<<"BSC trace_total="<<trace.size()<<" omitted="<<first<<'\n';
        for(std::size_t i=first;i<trace.size();++i){const auto& step=trace[i];out<<"BSC pc="<<step.pc<<" op="<<step.opcode<<" owner="<<step.owner
               <<" selected="<<step.selected<<" after="<<step.selectedAfter<<" next="<<step.next
               <<" completed="<<step.completed<<'\n';}
    }
}
void retainStopReport(StoryStopKind fallback=StoryStopKind::host) {
    if(!story)return;
    // The traditional last-stop file remains available. Automatic evidence has
    // its own bounded directory and never uses the numbered user save slots.
    try {
        std::ostringstream report;writeStopReport(report);const auto text=report.str();
        wchar_t executable[32768];const auto length=GetModuleFileNameW(nullptr,executable,32768);
        if(length && length<32768){
            const auto filename=debugScenarioActive()?"debug-scenario-last-stop.txt":"opening-preview-last-stop.txt";
            std::ofstream out((testDiagnosticDirectory.empty()?std::filesystem::path(executable).parent_path():testDiagnosticDirectory)/filename);out<<text;
        }
        if(automaticCapture&&!debugScenarioActive()){const auto kind=story->pendingService?StoryStopKind::pendingService:
            story->retainedBoundary && *story->retainedBoundary==stopped?StoryStopKind::runtime:fallback;
            automaticCapture->stopped(*story,captureJournal(),stopped,kind,text);}
    }catch(const std::exception& e){std::cerr<<"Stop report: "<<e.what()<<'\n';}
}
// The Item screen's list, where Sort is a separate focusable row.
bool itemSortScreen() {
    if(!story||!story->fieldMenu.active()||!story->fieldMenu.itemsEnabled)return false;
    const auto m=story->fieldMenu.state.view();return m.i32(0x10)==3&&m.i32(0x40)==0;
}
bool fieldDashAvailable() {
    return front.playing()&&stopped.empty()&&!gameplayPaused&&!desktopWorldMap&&!audioOptionsOpen&&!fieldConfirmChoice&&story&&scene&&
        story->battleGame.current==3&&scene->eventMode&&scene->eventMode->current==0x20000&&
        scene->eventMode->next==0x20000&&story->loop&&!story->loop->synchronousActive()&&
        !story->fieldMenu.active()&&!story->fieldShopOpen()&&!story->worldMap&&!story->chapterGateVisible()&&
        !story->clearSave&&!scene->message.active()&&!scene->sentences.awaitingInput()&&
        !scene->yesNo.active&&!scene->helpInput.active&&!scene->nameInput.active&&!scene->fade.state;
}
bool choosingFieldMember() {
    if(!story||!story->fieldMenu.active())return false;
    const auto menu=story->fieldMenu.state.view();
    return menu.i32(0x10)==0&&menu.i32(0x40)==1;
}
// Gameplay assists reach the game only as a recorded input (exact replays).
void syncAssists() {
    if(!story||!stopped.empty()||story->retainedBoundary)return;
    if(story->assists.encounters==gameplayOptions.encounters&&story->assists.text==gameplayOptions.textSpeed)return;
    StoryInput a;a.kind=StoryInput::Kind::assists;a.amount=gameplayAssistAmount(gameplayOptions);recordedInput(a);
}
void advance(bool confirm=false,bool sortItems=false,bool scriptButtonOnly=false) {
    if(!story || gameplayPaused || desktopWorldMap || fieldConfirmChoice || !stopped.empty()) return;
    syncAssists();
    try {
        if(!battleQuickAvailable())resetBattleQuickMenu();
        const auto pressed=[](unsigned key){return battleQuickRow<0&&(heldKeys[key]||padKeys[key]);};
        scene->heldKeys=(confirm || pressed(VK_RETURN) || pressed(VK_SPACE) ? 0x100000U : 0U)
            |(pressed(VK_UP) ? 0x20000U : 0U)|(pressed(VK_DOWN) ? 0x80000U : 0U)
            |(pressed(VK_LEFT) ? 0x10000U : 0U)|(pressed(VK_RIGHT) ? 0x40000U : 0U)
            |((pressed(VK_BACK) || pressed(VK_ESCAPE)) ? 0x400000U : 0U);
        if(choosingFieldMember())*scene->heldKeys|=(pressed('Q')?0x20000U:0U)|(pressed('E')?0x80000U:0U);
        if(story->fieldMenu.active()&&((story->fieldMenu.magicEnabled&&story->fieldMenu.state.view().i32(0x10)==4&&story->fieldMenu.state.view().i32(0x40)<=1)||(story->fieldMenu.equipmentEnabled&&story->fieldMenu.state.view().i32(0x10)==5&&(story->fieldMenu.state.view().i32(0x40)==1||story->fieldMenu.state.view().i32(0x40)==10))))
            *scene->heldKeys|=(pressed('Q')?0x80U:0U)|(pressed('E')?0x200U:0U);
        if(story->fieldMenu.active()&&story->fieldMenu.equipmentEnabled&&story->fieldMenu.state.view().i32(0x10)==5) *scene->heldKeys|=pressed('S')?0x200000U:0U;
        if(story->fieldMenu.active()&&story->fieldMenu.state.view().i32(0x10)==6)
            *scene->heldKeys|=(pressed('Q')?0x80U:0U)|(pressed('E')?0x200U:0U); // Status member.
        if(story->worldMap) *scene->heldKeys|=(pressed('Q')?0x80U:0U)|(pressed('E')?0x200U:0U); // World map zoom out / in.
        if(sortItems&&itemSortScreen()) *scene->heldKeys|=0x200000U;
        if(story->fieldMenu.active()&&story->fieldMenu.abilityEnabled&&story->fieldMenu.state.view().i32(0x10)==2){
            const int phase=story->fieldMenu.state.view().i32(0x40);
            if(!story->fieldMenu.jobFollow&&(phase==0||phase==0x14))*scene->heldKeys|=(pressed('Q')?0x80U:0U)|(pressed('E')?0x200U:0U);
            *scene->heldKeys|=pressed('S')?0x200000U:0U;
        }
        if(story->fieldMenu.active()&&story->fieldMenu.jobEnabled&&story->fieldMenu.state.view().i32(0x10)==1&&story->fieldMenu.state.view().i32(0x40)<=1)
            *scene->heldKeys|=(pressed('Q')?0x80U:0U)|(pressed('E')?0x200U:0U);
        if(story->fieldMenu.active()&&story->fieldMenu.equipmentAutoEnabled&&story->fieldMenu.state.view().i32(0x10)==5&&(story->fieldMenu.state.view().i32(0x40)==1||story->fieldMenu.state.view().i32(0x40)==10))
            *scene->heldKeys|=(pressed('O')?0x400U:0U)|(pressed('R')?0x800U:0U);
        if(story->fieldShopOpen()&&pressed('M'))*scene->heldKeys|=fieldShopTabKey;
        StoryInput input;input.keys=*scene->heldKeys;input.confirm=confirm;
        if(battleBack){
            const auto menu=story->battle.view();
            if(!story->battleMenuPointable()||menu.u64(0x6e20)!=battleBack->actor||
                menu.i32(0x6e18)!=battleBack->mode||bool(menu.u8(0x7c4c))!=battleBack->targeting)battleBack.reset();
            else if(menu.i32(0x6e30)<=1){
                input.keys=0x400000U;input.confirm=false;
                battleBack.reset();
            }
        }
        if(scriptButtonOnly)input.keys|=fieldScriptButtonOnlyInput;
        if(battleRunRequested)input.keys|=battleRunHeldInput;
        if(battleAutoRequested)input.keys|=battleAutoToggleInput;
        battleAutoRequested=false;
        if(story->battleGame.current==3)input.keys|=fieldSafeDashMotorInput;
        if(pressed(VK_SHIFT)&&(input.keys&0xf0000U)&&fieldDashAvailable())
            input.keys|=fieldDashInput;
        if(story->fieldMenu.active()&&*scene->heldKeys)input.keys|=fieldMenuConsoleInput;
        if(itemSortScreen()&&*scene->heldKeys)input.keys|=fieldItemsSortInput;
        if(story->fieldMenu.active())input.keys|=fieldReserveInput;
        {
            // Fast-forward replaces player input with auto-advance (recorded as usual).
            const auto skip=fastForward.advance(*story);
            if(fastForward.active()){
                input=StoryInput{};
                if(skip.confirm){input.confirm=true;input.keys=0x100000U;}
                if(story->battleGame.current==3)input.keys|=fieldSafeDashMotorInput;
                *scene->heldKeys=input.keys&0x100000U;
            }
        }
        const auto result=recordedInput(input);frame=story->frame;
        if(fastForward.dirty()&&!SceneFastForward::sceneRunning(*story))flushSeen();
        if(showTitleAfterDefeat())return;
        if(!battleQuickAvailable())resetBattleQuickMenu();
        prepareBattleArt();synchronizeConfigAudio();handleSystemMenuRequest();
        if(result.service) {
            stopped="Pending field service "+std::to_string(result.service->opcode)+": event "+std::to_string(result.service->location.event)
                +", block "+std::to_string(result.service->location.block)+", payload "+std::to_string(result.service->location.sourceOffset)+", operands";
            for(const auto argument:result.service->arguments) stopped+=" "+std::to_string(argument);
            std::cout<<stopped<<'\n';
            retainStopReport();
            if(audio)audio->pause(true);
            return;
        }
        if(audio)try {audio->synchronize(*scene);pollMusic();}catch(const std::exception& e){audioError=e.what();std::cerr<<"Audio: "<<audioError<<'\n';audio.reset();if(scene)scene->playingBgm.reset();}
    } catch(const Unsupported& e) {stopped=e.what();std::cerr<<stopped<<'\n';if(audio)audio->pause(true);prepareBattleArt();retainStopReport();}
}
constexpr int battleQuickX=12,battleQuickY=10,battleQuickWidth=142,battleQuickRowHeight=24;
void selectBattleQuickRow() {
    if(battleQuickRow==0)battleAutoRequested=true;
    if(battleQuickRow==1)battleRunRequested=!battleRunRequested;
    advance();
    battleQuickRow=-1;
    heldKeys.fill(false);padKeys.fill(false);
}
std::string saveLocationName(int mapId,std::optional<int> savedName={},int storyBank=0) {
    static std::optional<SaveLocationNames> locations;
    if(!locations||locations->root()!=root)locations.emplace(root);
    return locations->name(mapId,savedName,storyBank);
}
void refreshNativeSlots() {
    for(int i=0;i<totalSaveSlots;++i){auto& slot=saveSlots[i];slot={};if(i==debugSaveSlot)slot.label="Reserved for Sol / Nacht testing";
        if(saveDirectory.empty())continue;
        try {
            slot.exists=nativeSaveExists(nativeSlotPath(i));if(!slot.exists)continue;
            const auto s=readNativeSaveSummary(nativeSlotPath(i));slot.debug=s.debugProfile!=0;
            if(!saveSlotAcceptsProfile(i,slot.debug)){slot.label=wrongSaveSlot(slot.debug);continue;}
            if(!nativeSaveGameDataCompatible(s,checkedIdentity())){slot.label="This save needs different game data";continue;}
            slot.leader=s.leader;
            slot.location=(s.suspended?"Session from ":"")+saveLocationName(s.map,s.mapNameId,s.story)+(s.assisted?"  (Assisted)":"");
            const auto minutes=std::min(5999U,s.frames/(30*60));
            const auto partial=minutes%60;
            slot.playTime=std::to_string(minutes/60)+":"+(partial<10?"0":"")+std::to_string(partial);
            slot.party=s.party;slot.gil=s.gil;slot.story=s.story;slot.valid=true;
        }catch(const std::exception&){slot.label="Save unavailable or incompatible";}
    }
}
void refreshSlots() {
    if(!replayStates){refreshNativeSlots();return;}
    for(int i=0;i<totalSaveSlots;++i){auto& slot=saveSlots[i];slot={};if(i==debugSaveSlot)slot.label="Reserved for Sol / Nacht testing";
        if(saveDirectory.empty())continue;
        try {
            slot.exists=std::filesystem::exists(slotPath(i));if(!slot.exists)continue;
            const auto c=readStoryCheckpoint(slotPath(i));
            slot.debug=std::any_of(c.journal.inputs.begin(),c.journal.inputs.end(),[](const StoryInput& a){return a.kind==StoryInput::Kind::debugProfileSolNacht;});
            slot.valid=saveSlotAcceptsProfile(i,slot.debug);
            slot.label=std::string(slot.debug?"Debug  /  ":"Story  /  ")+saveLocationName(c.map)+"  /  "+std::to_string(c.frame/30/60)+" min";
            if(!slot.valid){slot.label=wrongSaveSlot(slot.debug);continue;}
            const auto time=std::time_t(c.savedAt);std::tm date{};
            if(time>0 && localtime_s(&date,&time)==0){char text[32];if(std::strftime(text,sizeof(text),"%Y-%m-%d %H:%M",&date))slot.label+="  /  "+std::string(text);}
        }catch(const std::exception&){slot.label="Save unavailable or incompatible";}
    }
}
std::filesystem::path quickSavePath(){return saveDirectory/"quick-save.ffs";}
std::filesystem::path nativeQuickSavePath(){return saveDirectory/"quick-save.ffsave";}
void refreshQuickSave(){
    front.hasQuickSave=false;quickSaveValid=false;if(saveDirectory.empty())return;
    // A native Quick Save takes precedence; an older quick-save.ffs still replays.
    try{if(nativeSaveExists(nativeQuickSavePath())){front.hasQuickSave=true;quickSaveValid=nativeSaveGameDataCompatible(readNativeSaveSummary(nativeQuickSavePath()),checkedIdentity());return;}}catch(const std::exception&){return;}
    try{front.hasQuickSave=std::filesystem::exists(quickSavePath());if(front.hasQuickSave){const auto c=readStoryCheckpoint(quickSavePath());quickSaveValid=c.layout==layoutFingerprint()&&storyReplayAssetsMatch(c,checkedAssets(),checkedReplayData());}}catch(const std::exception&){}
}
std::uint64_t checkedAssets(){if(!assetFingerprint)assetFingerprint=storyAssetFingerprint(root);return *assetFingerprint;}
std::uint64_t checkedReplayData(){if(!replayDataFingerprint)replayDataFingerprint=storyReplayDataFingerprint(root);return *replayDataFingerprint;}
const GameDataIdentity& checkedIdentity(){
    if(!gameDataIdentity)gameDataIdentity=GameDataIdentity{checkedReplayData(),storyGameDataContent(root)};
    return *gameDataIdentity;
}
void refreshRecovery() {
    front.hasRecovery=false;
    if(recoveryDirectory.empty())return;
    const bool exists=std::filesystem::exists(recoveryDirectory/"recovery-01.meta")||std::filesystem::exists(recoveryDirectory/"recovery-02.meta");
    if(exists)front.hasRecovery=latestNativeRecovery(recoveryDirectory,checkedIdentity()).has_value();
}
void openMenu(FrontPage page,std::optional<FrontPage> back=std::nullopt) {
    fieldConfirmChoice.reset();battleBack.reset();
    if(page==FrontPage::options){front.optionsParent=front.back;front.optionsRow=front.row;}
    front.back=back?*back:front.playing()?FrontPage::pause:front.page;
    front.open(page);frontNotice.clear();heldKeys.fill(false);audioOptionsOpen=false;
    if(page==FrontPage::load || page==FrontPage::save)refreshSlots();
    if(page==FrontPage::pause||page==FrontPage::title)refreshRecovery();
    updateAudioPause();
}
bool fieldConfigActive() {
    return story&&story->fieldMenu.active()&&story->fieldMenu.state.view().i32(0x10)==8;
}
void switchPartyConfig(bool desktop) {
    if(!desktop&&front.page==FrontPage::partyConfig)partyConfigRow=front.row;
    front.open(desktop?FrontPage::partyConfig:FrontPage::game);
    if(desktop)front.row=partyConfigRow;
    frontNotice.clear();heldKeys.fill(false);padKeys.fill(false);updateAudioPause();
}
void openDisplay() {
    displayBack=front.page;displayBackRow=front.row;
    front.open(FrontPage::display);frontNotice.clear();heldKeys.fill(false);padKeys.fill(false);updateAudioPause();
}
void openGameplay() {
    gameplayBackRow=front.row;
    front.open(FrontPage::gameplay);frontNotice.clear();heldKeys.fill(false);padKeys.fill(false);updateAudioPause();
}
void openWindowColors(FrontPage back) {
    windowColorsBack=back;windowColorsBackRow=front.row;windowColorCorner=0;
    front.open(FrontPage::windowColors);frontNotice.clear();
    heldKeys.fill(false);padKeys.fill(false);updateAudioPause();
}
void openControls(FrontPage back) {
    controlsBack=back;controlsBackRow=front.row;bindingRow=0;capturingBinding=false;
    front.open(FrontPage::controls);frontNotice.clear();
    heldKeys.fill(false);padKeys.fill(false);updateAudioPause();
}
std::filesystem::path debugCheckpointPath(bool scenario=false){
    return saveDirectory/"debug-tools"/(scenario?"scenario-checkpoint.ffsave":"field-checkpoint.ffsave");
}
std::filesystem::path debugSuspendPath(){
    return saveDirectory/"debug-tools"/"suspend.ffsave";
}
void openDebugTools() {
    fieldConfirmChoice.reset();battleBack.reset();
    debugBack=front.page;debugBackRow=front.row;front.hasDebugReturn=debugReturn.has_value();
    front.hasParkedScenario=parkedScenario.has_value();
    front.open(FrontPage::debug);frontNotice.clear();
    heldKeys.fill(false);padKeys.fill(false);updateAudioPause();
}
// Op 0x55's clear save (StartSaveScene(5)): the page reports whether a file was written.
bool clearSavePage=false,clearSaveWritten=false;
void reportClearSave() {
    if(!clearSavePage)return;
    clearSavePage=false;
    if(story&&story->clearSaveAwaitingResult()){StoryInput r;r.kind=StoryInput::Kind::clearSaveResult;r.amount=clearSaveWritten?1:0;recordedInput(r);}
}
void returnFromMenu() {
    if(front.page==FrontPage::controls){front.open(controlsBack);front.row=controlsBackRow;frontNotice.clear();capturingBinding=false;}
    else if(front.page==FrontPage::windowColors){
        front.open(windowColorsBack);front.row=windowColorsBackRow;
        frontNotice.clear();
    }
    else if(front.page==FrontPage::debug){front.open(debugBack);front.row=debugBackRow;frontNotice.clear();}
    else if(front.page==FrontPage::debugScenario){front.open(FrontPage::debug);front.row=3;frontNotice.clear();debugNumber.reset();}
    else if(front.page==FrontPage::storyInspector){front.open(FrontPage::debug);front.row=front.rows()-storyInspectorFromEnd;frontNotice.clear();}
    else if(front.page==FrontPage::stopHistory){front.open(FrontPage::debug);front.row=front.rows()-stopHistoryFromEnd;frontNotice.clear();confirmStopLoad=false;}
    else if(front.page==FrontPage::battleInspector){front.open(FrontPage::debug);front.row=front.rows()-battleInspectorFromEnd;frontNotice.clear();}
    else if(front.page==FrontPage::retryBookmarks){front.open(FrontPage::debug);front.row=front.rows()-retryBookmarksFromEnd;retryName.reset();confirmRetryLoad=false;frontNotice.clear();}
    else if(front.page==FrontPage::checkpointCompare){front.open(FrontPage::debug);front.row=front.rows()-checkpointCompareFromEnd;frontNotice.clear();compareResult.reset();}
    else if(front.page==FrontPage::loading){
        const bool verifying=pendingRetryCapture.has_value(),comparing=compareReading.has_value();
        replay.reset();pendingNativeLoad.reset();suspendReplay.reset();pendingRetryCapture.reset();compareReading.reset();
        front.open(loadingReturn);front.row=loadingRow;frontNotice=comparing?"Comparison cancelled.":verifying?"Bookmark cancelled.":"Loading cancelled.";
    }
    else if(front.page==FrontPage::overwrite){
        front.open(confirmingGameLoad?FrontPage::load:FrontPage::save);
        front.row=front.slot;confirmingGameLoad=false;
    }
    else if(front.page==FrontPage::display){front.open(displayBack);front.row=displayBackRow;}
    else if(front.page==FrontPage::gameplay){front.open(FrontPage::options);front.row=gameplayBackRow;}
    else if(front.page==FrontPage::partyConfig)switchPartyConfig(false);
    else if(front.page==FrontPage::options){front.open(front.back);front.row=front.optionsRow;front.back=front.optionsParent;}
    else if(front.page==FrontPage::pause){front.open(FrontPage::game);}
    else if(front.page!=FrontPage::title){
        const bool leavingClearSave=front.page==FrontPage::save&&front.back==FrontPage::game;
        front.open(front.back);
        if(leavingClearSave)reportClearSave();
    }
    heldKeys.fill(false);updateAudioPause();
}
NativeSaveState captureCurrentGame(NativeSaveKind kind) {
    if(!story || saveDirectory.empty())throw std::runtime_error("Save location is unavailable.");
    if(!stopped.empty())throw std::runtime_error("Saving is unavailable while a display error is active.");
    const auto savedAt=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if(kind==NativeSaveKind::quick)
        return captureNativeFieldResume(*story,kind,checkedIdentity(),checkedAssets(),std::uint64_t(savedAt));
    return captureNativeSave(*story,kind,checkedIdentity(),checkedAssets(),std::uint64_t(savedAt));
}
void saveNativeSlot(int slot) {
    if(!story)throw std::runtime_error("Save location is unavailable.");
    if(debugScenarioActive())throw std::runtime_error("Use F4 to save a debug scenario checkpoint.");
    if(!saveSlotAcceptsProfile(slot,story->debugProfile!=0))throw std::runtime_error(wrongSaveSlot(story->debugProfile!=0));
    writeNativeSave(nativeSlotPath(slot),captureCurrentGame(NativeSaveKind::normal));refreshSlots();front.open(FrontPage::save);front.row=slot;
    frontNotice=saveSlotName(slot)+" written.";
    if(clearSavePage)clearSaveWritten=true;
}
void beginNativeLoad(const std::filesystem::path& path,FrontPage returnPage,int row) {
    resetBattleQuickMenu();pendingNativeLoad=path;loadingReturn=returnPage;loadingRow=row;front.open(FrontPage::loading);frontNotice.clear();updateAudioPause();
}
bool copyDebugText(HWND window,const std::wstring& value) {
    if(!OpenClipboard(window))return false;
    const auto bytes=(value.size()+1)*sizeof(wchar_t);
    auto memory=GlobalAlloc(GMEM_MOVEABLE,bytes);
    bool copied=false;
    if(memory){
        if(auto* data=GlobalLock(memory)){
            std::memcpy(data,value.c_str(),bytes);
            GlobalUnlock(memory);
            copied=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,memory);
        }
        if(!copied)GlobalFree(memory);
    }
    CloseClipboard();
    return copied;
}
std::unique_ptr<StorySuspendReplay> verifyCurrentSuspend() {
    if(!story||!suspendRecording)throw Unsupported("Load a Game File or start a Debug Scenario to begin suspend recording.");
    if(suspendRecording->actions>StorySuspend::maxInputs)
        throw Unsupported("Suspend recording reached its input limit. Load a recent field checkpoint or start a new scenario.");
    return desktopSuspendReplay(suspendRecording->save);
}
StorySuspend verifiedCurrentSuspend(StorySuspendReplay& verify) {
    const auto candidate=verify.take(false);
    auto save=verify.releaseSave();
    save.state=storyStateFingerprint(*candidate);save.frame=candidate->frame;save.map=candidate->mapId;
    if(stopped.empty()&&(save.state!=storyStateFingerprint(*story)||save.frame!=story->frame||save.map!=story->mapId))
        throw Unsupported("The current state did not reproduce from its suspend recording.");
    return save;
}
void captureSuspend() {
    auto verify=verifyCurrentSuspend();
    while(!verify->step()){}
    writeNativeStorySuspend(debugSuspendPath(),verifiedCurrentSuspend(*verify));
    frontNotice=stopped.empty()?"Suspend written.":"Suspend written at the last completed input before the stop.";
}
void beginSuspendLoad(FrontPage page,int row) {
    auto path=debugSuspendPath();
    if(!std::filesystem::exists(path))path.replace_extension(".ffsuspend");
    if(!std::filesystem::exists(path))throw Unsupported("Write a suspend first.");
    suspendReplay=desktopSuspendReplay(readStorySuspend(path));
    loadingReturn=page;loadingRow=row;front.open(FrontPage::loading);frontNotice.clear();updateAudioPause();
}
std::filesystem::path stopPinsPath(){return saveDirectory/"debug-tools"/"pinned-stops";}
void refreshStopHistory(){
    stopHistory=debugStopHistory(recoveryDirectory,stopPinsPath());
    selectedStop=stopHistory.empty()?0:std::min(selectedStop,stopHistory.size()-1);
}
void resumeDebugStop(const DebugStopBundle& stop){
    auto prefix=readDebugStopPrefix(stop);
    if(auto* native=std::get_if<StorySuspend>(&prefix))
        suspendReplay=desktopSuspendReplay(std::move(*native));
    else replay=std::make_unique<StoryReplay>(std::get<StoryCheckpoint>(std::move(prefix)),checkedAssets(),layoutFingerprint(),root,configureStory,checkedReplayData());
    loadingReturn=FrontPage::stopHistory;loadingRow=front.row;
    front.open(FrontPage::loading);frontNotice.clear();updateAudioPause();
}
std::filesystem::path retryBookmarksPath(){return saveDirectory.empty()?std::filesystem::path{}:saveDirectory/"debug-tools"/"retry-bookmarks";}
void refreshRetryBookmarks(const std::filesystem::path& select={}){
    retryBookmarks=debugRetryBookmarks(retryBookmarksPath());
    const auto found=std::find_if(retryBookmarks.begin(),retryBookmarks.end(),[&](const auto& entry){return entry.path==select;});
    retrySelection=found==retryBookmarks.end()?(retryBookmarks.empty()?0:std::min(retrySelection,retryBookmarks.size()-1)):
        std::size_t(found-retryBookmarks.begin());
}
void beginRetryName(bool exact){
    if(!story)throw Unsupported("Load a game before making a bookmark.");
    if(!stopped.empty()||story->retainedBoundary||story->pendingService)throw Unsupported("Use Stop History to open the checkpoint before a stop.");
    if(exact){
        if(!suspendRecording)throw Unsupported("Open a Field Reload bookmark or a Game File first to start exact recording.");
        if(suspendRecording->actions>StorySuspend::maxInputs)
            throw Unsupported("Exact recording reached its input limit. Bookmark the next safe field point and reopen it.");
    }else if(const auto why=nativeSaveBlocker(*story);!why.empty())throw Unsupported(why);
    retryName=std::string(exact?"Exact":"Field")+" Frame "+std::to_string(story->frame);
    retryExact=exact;retryNameSelected=true;frontNotice.clear();
}
void saveRetryName(){
    if(!retryName)return;
    if(retryExact){
        checkDebugRetryBookmarkName(retryBookmarksPath(),*retryName);
        auto verify=verifyCurrentSuspend();
        pendingRetryCapture=std::move(*retryName);retryName.reset();suspendReplay=std::move(verify);
        loadingReturn=FrontPage::retryBookmarks;loadingRow=front.row;
        front.open(FrontPage::loading);frontNotice.clear();updateAudioPause();
    }else{
        const auto path=writeDebugRetryBookmark(retryBookmarksPath(),*retryName,captureCurrentGame(NativeSaveKind::normal));
        refreshRetryBookmarks(path);retryName.reset();frontNotice="Field reload bookmark saved.";
    }
}
void openCheckpointComparison(){
    compareSources.clear();compareSelection={};compareResult.reset();comparePage=0;
    if(!saveDirectory.empty()){
        const auto addFile=[&](const std::filesystem::path& path,std::string label){
            if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(path)))return;
            try{
                const auto save=readNativeSaveSummary(path);
                if(!save.suspended&&nativeSaveGameDataCompatible(save,checkedIdentity()))label+=" / "+saveLocationName(save.map,save.mapNameId,save.story);
                compareSources.push_back({std::move(label),path});
            }catch(const std::exception&){}
        };
        for(int slot=0;slot<normalSaveSlots;++slot)addFile(nativeSlotPath(slot),"Game File "+std::to_string(slot+1));
        addFile(nativeSlotPath(debugSaveSlot),"Debug File");addFile(nativeQuickSavePath(),"Quick Save");
        for(const auto& item:debugRetryBookmarks(retryBookmarksPath()))if(item.valid)
            compareSources.push_back({item.name+(item.exact?" / Exact session":" / Field reload"),item.path});
        for(const auto& bundle:debugStopHistory(recoveryDirectory,stopPinsPath()))if(bundle.prefix==DebugStopBundle::Prefix::native)
            compareSources.push_back({std::string(bundle.pinned?"Pinned stop #":"Stop #")+std::to_string(bundle.sequence)+" / Exact prefix",bundle});
    }
    if(compareSources.size()>1)compareSelection[1]=1;
    front.open(FrontPage::checkpointCompare);frontNotice.clear();
}
void beginCheckpointComparison(){
    if(compareSources.size()<2)throw std::runtime_error("Two native files, bookmarks or stop prefixes are needed.");
    compareResult.reset();comparePage=0;compareReading.emplace();
    loadingReturn=FrontPage::checkpointCompare;loadingRow=front.row;
    front.open(FrontPage::loading);frontNotice.clear();updateAudioPause();
}
void pumpCheckpointComparison(){
    try{
        auto& work=*compareReading;
        auto& value=work.values.at(work.side);
        if(work.replay){
            if(!work.replay->step())return;
            const auto verified=work.replay->take();
            value=std::make_unique<CheckpointComparisonState>(inspectCheckpointEndpoint(*verified,checkedReplayData()));
            work.replay.reset();
        }else{
            const auto& source=compareSources.at(compareSelection[work.side]).source;
            StorySuspend session;
            if(const auto* path=std::get_if<std::filesystem::path>(&source)){
                auto save=readNativeSave(*path);
                if(save.suspend)session=storySuspendFromNativeSave(std::move(save));
                else{
                    value=std::make_unique<CheckpointComparisonState>();
                    value->persistent=std::move(save);
                }
            }else session=std::get<StorySuspend>(readDebugStopPrefix(std::get<DebugStopBundle>(source)));
            if(!value){
                work.replay=desktopSuspendReplay(std::move(session));
                return;
            }
        }
        if(++work.side<work.values.size())return;
        CheckpointNames names;
        std::vector<std::vector<std::string>> items,jobs;
        if(nativeSaveGameDataCompatible(work.values[0]->persistent.gameData,checkedReplayData())&&
            nativeSaveGameDataCompatible(work.values[1]->persistent.gameData,checkedReplayData())){
            const auto msd=Bytes::load(root/"system_message.msd");
            items=battleLocalizedSection(msd,0x1c,2,1);jobs=battleLocalizedSection(msd,0x20,2,1);
            const auto name=[](const auto& rows,int id){return unsigned(id)<rows.size()&&!rows[id].empty()?rows[id].front():std::string{};};
            names.item=[&items,name](int id){return name(items,id);};
            names.job=[&jobs,name](int id){return name(jobs,id);};
            names.location=[](const auto& save){return saveLocationName(save.map,save.mapNameId,save.story);};
        }
        compareResult=compareCheckpoints(*work.values[0],*work.values[1],names);
        frontNotice=compareResult->empty()?"No differences in the displayed fields.":std::to_string(compareResult->size())+" differences.";
    }catch(const std::exception& e){frontNotice=std::string("Could not compare checkpoints: ")+e.what();}
    compareReading.reset();front.open(FrontPage::checkpointCompare);front.row=loadingRow;updateAudioPause();
}
// Resume on launch: newest game file, Quick Save or automatic checkpoint.
void resumeLatest() {
    try {
        std::vector<std::filesystem::path> candidates;
        if(!recoveryDirectory.empty())if(const auto recovery=latestNativeRecovery(recoveryDirectory,checkedIdentity()))candidates.push_back(*recovery);
        if(!saveDirectory.empty()){
            candidates.push_back(nativeQuickSavePath());
            for(int slot=0;slot<normalSaveSlots;++slot)candidates.push_back(nativeSlotPath(slot));
        }
        if(const auto path=newestResumableNativeSave(candidates,checkedIdentity()))beginNativeLoad(*path,FrontPage::title,0);
    }catch(const std::exception& e){frontNotice=std::string("Could not resume: ")+e.what();}
}
void beginRecovery(FrontPage page,int row) {
    const auto path=latestNativeRecovery(recoveryDirectory,checkedIdentity());
    if(!path){frontNotice="No completed field recovery is available.";return;}
    beginNativeLoad(*path,page,row);
}
void saveSlot(int slot) {
    if(!replayStates){saveNativeSlot(slot);return;}
    // Legacy Replay State writer: no key or menu reaches it since H3; the
    // frontend test still uses it to make regression fixtures.
    if(debugScenarioActive())throw std::runtime_error("Use F4 to save a debug scenario checkpoint.");
    if(nativeSession)throw std::runtime_error("Replay States need a game started from New Game or a Replay State.");
    if(!story || saveDirectory.empty())throw std::runtime_error("Save location is unavailable.");
    if(!saveSlotAcceptsProfile(slot,story->debugProfile!=0))throw std::runtime_error(wrongSaveSlot(story->debugProfile!=0));
    if(story->pendingService)throw std::runtime_error("Saving is unavailable at this unfinished story request.");
    if(!stopped.empty() && (!story->retainedBoundary || *story->retainedBoundary!=stopped))
        throw std::runtime_error("Saving is unavailable while a display error is active.");
    StoryCheckpoint c;c.seed=storySeed;c.assets=checkedAssets();c.replayData=checkedReplayData();c.layout=layoutFingerprint();c.state=storyStateFingerprint(*story);
    c.savedAt=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    c.frame=story->frame;c.map=story->mapId;c.generation=story->mapGeneration;c.boundary=stopped;c.journal=journal;
    writeStoryCheckpoint(slotPath(slot),c);refreshSlots();front.open(FrontPage::save);front.row=slot;
    frontNotice=saveSlotName(slot)+" written.";
}
void handleSystemMenuRequest(){
    if(!story||!story->menuHostReady())return;const auto action=story->menuHostAction;
    StoryInput ack;ack.kind=StoryInput::Kind::menuHostAcknowledgement;ack.amount=int(action);recordedInput(ack);
    if(action==FieldMenuHostAction::save){
        clearSavePage=story->clearSaveAwaitingResult();clearSaveWritten=false;
        replayStates=false;openMenu(FrontPage::save,FrontPage::game);return;
    }
    try{
        if(debugScenarioActive())throw std::runtime_error("Use F4 to save a debug scenario checkpoint.");
        if(saveDirectory.empty())throw std::runtime_error("Quick Save location is unavailable.");
        writeNativeSave(nativeQuickSavePath(),captureCurrentGame(NativeSaveKind::quick));refreshQuickSave();front.open(FrontPage::title);frontNotice="Quick Save complete.";heldKeys.fill(false);updateAudioPause();
    }catch(const std::exception& e){frontNotice=std::string("Quick Save failed: ")+e.what();openMenu(FrontPage::pause);frontNotice=std::string("Quick Save failed: ")+e.what();}
}
void openDebugScenario() {
    if(!story||!story->canOpenFieldMenu()||!stopped.empty())
        throw Unsupported("Open a field checkpoint or wait for field control before setting up a scenario.");
    debugNumber.reset();front.open(FrontPage::debugScenario);frontNotice.clear();
}
ParkedGame parkCurrentGame() {
    return {std::move(story),std::move(audio),std::move(journal),std::move(suspendRecording),std::move(battleArtAssets),
        std::move(stopped),std::move(battleArtError),battleArt,paused,nativeSession,std::move(battleRecent),std::move(issueInputs)};
}
void retainDebugReturn() {
    if(story&&!debugReturn&&!debugScenarioActive())debugReturn=parkCurrentGame();
}
void playDebugScenario() {
    if(!story||!story->canOpenFieldMenu())throw Unsupported("The scenario needs an idle field.");
    StorySuspend save;
    save.anchor=prepareDebugScenario(*story,captureCurrentGame(NativeSaveKind::normal),debugScenario);
    save.formation=debugScenario.formation;save.background=debugScenario.background;save.layout=layoutFingerprint();
    auto candidate=loadStorySuspendAnchor(save,root,configureStory,checkedIdentity());
    retainDebugReturn();
    parkedScenario.reset();
    audio.reset();
    story=std::move(candidate);scene=&story->scene;
    battleRecent.clear();
    issueInputs.clear();presentedGameFrame.reset();
    suspendRecording=SuspendRecording{std::move(save)};
    journal.clear();nativeSession=true;stopped.clear();frame=story->frame;paused=false;audioOptionsOpen=false;
    heldKeys.fill(false);padKeys.fill(false);battleArtAssets.reset();battleArtError.clear();battleArt=startBattleArt;
    front.hasGame=true;front.open(FrontPage::game);startAudio(true);updateAudioPause();
}
void restoreParkedGame(ParkedGame game) {
    audio=std::move(game.audio);story=std::move(game.story);scene=&story->scene;
    journal=std::move(game.journal);paused=game.paused;nativeSession=game.nativeSession;
    suspendRecording=std::move(game.suspendRecording);
    stopped=std::move(game.stopped);battleArtError=std::move(game.battleArtError);
    battleArtAssets=std::move(game.battleArtAssets);battleArt=game.battleArt;
    battleRecent=std::move(game.battleRecent);
    issueInputs=std::move(game.issueInputs);presentedGameFrame.reset();
    frame=story->frame;heldKeys.fill(false);padKeys.fill(false);audioOptionsOpen=false;
    front.hasGame=true;front.open(FrontPage::game);frontNotice.clear();updateAudioPause();
}
void swapDebugGame() {
    if(debugReturn){
        if(debugScenarioActive())parkedScenario=parkCurrentGame();
        restoreParkedGame(std::move(*debugReturn));debugReturn.reset();
    }else if(parkedScenario){
        retainDebugReturn();
        restoreParkedGame(std::move(*parkedScenario));parkedScenario.reset();
    }
}
void activateMenu(HWND window) {
    try {
        const auto page=front.page;const int row=front.row;
        if(page==FrontPage::title) {
            // Shared rows (app_title_menu.h): act on the row, never on its index.
            const auto rows=titleRows(titleState());
            switch(rows.at(std::size_t(std::clamp(row,0,int(rows.size())-1)))){
            case TitleRow::newGame:reset();break;
            case TitleRow::loadGame:replayStates=false;openMenu(FrontPage::load);break;
            case TitleRow::options:openMenu(FrontPage::options);break;
            case TitleRow::resume:front.open(FrontPage::game);heldKeys.fill(false);updateAudioPause();break;
            case TitleRow::quickSave:
                if(!quickSaveValid){frontNotice="This Quick Save needs compatible game data and text layout.";return;}
                if(std::filesystem::exists(nativeQuickSavePath())){beginNativeLoad(nativeQuickSavePath(),FrontPage::title,row);return;}
                replay=std::make_unique<StoryReplay>(readStoryCheckpoint(quickSavePath()),checkedAssets(),layoutFingerprint(),root,configureStory,checkedReplayData());
                loadingReturn=FrontPage::title;loadingRow=row;front.open(FrontPage::loading);frontNotice.clear();updateAudioPause();
                break;
            case TitleRow::recovery:beginRecovery(page,row);break;
            case TitleRow::loadState:replayStates=true;openMenu(FrontPage::load);break;
            case TitleRow::quit:if(window)DestroyWindow(window);break;
            }
        }else if(page==FrontPage::pause) {
            if(row==0)returnFromMenu();
            else if(row==1){replayStates=false;openMenu(FrontPage::save);}
            else if(row==2){replayStates=false;openMenu(FrontPage::load);}
            else if(row==3)openMenu(FrontPage::options);
            else if(row==4){front.open(FrontPage::title);refreshRecovery();frontNotice="Use Resume to return. Save your progress before closing.";updateAudioPause();}
            else if(row==5&&front.hasRecovery)beginRecovery(page,row);
            else if(window)DestroyWindow(window);
        }else if(page==FrontPage::load || page==FrontPage::save) {
            if(row==totalSaveSlots){returnFromMenu();return;}
            if(page==FrontPage::save){
                if(!story||!saveSlotAcceptsProfile(row,story->debugProfile!=0)){frontNotice=wrongSaveSlot(story&&story->debugProfile);return;}
                front.slot=row;if(saveSlots[row].exists){confirmingGameLoad=false;front.open(FrontPage::overwrite);front.row=1;}else saveSlot(row);}
            else {
                if(!saveSlots[row].valid){frontNotice=saveSlots[row].exists?saveSlots[row].label:"No game has been saved in this slot yet.";return;}
                if(!replayStates){
                    front.slot=row;confirmingGameLoad=true;front.open(FrontPage::overwrite);front.row=0;return;
                }
                replay=std::make_unique<StoryReplay>(readStoryCheckpoint(slotPath(row)),checkedAssets(),layoutFingerprint(),root,configureStory,checkedReplayData());loadingReturn=FrontPage::load;loadingRow=row;
                front.open(FrontPage::loading);frontNotice.clear();updateAudioPause();
            }
        }else if(page==FrontPage::overwrite) {
            if(row!=0)returnFromMenu();
            else if(confirmingGameLoad){
                confirmingGameLoad=false;beginNativeLoad(nativeSlotPath(front.slot),FrontPage::load,front.slot);
            }else saveSlot(front.slot);
        }else if(page==FrontPage::debug) {
            const auto path=debugCheckpointPath(debugScenarioActive());
            if(row==0){
                auto s=captureCurrentGame(NativeSaveKind::normal);
                writeNativeSave(path,s);frontNotice="Field checkpoint captured.";
            }else if(row==1){
                if(std::filesystem::exists(debugCheckpointPath()))beginNativeLoad(debugCheckpointPath(),page,row);
                else frontNotice="Capture a field checkpoint first.";
            }else if(row==2)beginRecovery(page,row);
            else if(row==3)openDebugScenario();
            else if(row==4){
                const auto savedScenario=debugCheckpointPath(true);
                if(std::filesystem::exists(savedScenario))beginNativeLoad(savedScenario,page,row);
                else frontNotice="Capture a field checkpoint while playing a debug scenario first.";
            }else if(row==5&&(front.hasDebugReturn||front.hasParkedScenario))swapDebugGame();
            else if(row==front.rows()-stopHistoryFromEnd){
                selectedStop=0;confirmStopLoad=false;refreshStopHistory();
                front.open(FrontPage::stopHistory);frontNotice.clear();
            }
            else if(row==front.rows()-storyInspectorFromEnd){
                if(!story){frontNotice="Load a game to inspect its story triggers.";return;}
                storyInspection=inspectDebugStory(*story,stopped);
                if(automaticCapture){const auto report=automaticCapture->status().lastReport;
                    if(!report.empty())storyInspection.diagnostic+="Latest stop bundle: "+report.filename().string()+"\r\n";}
                storyInspectionPage=0;front.open(FrontPage::storyInspector);frontNotice.clear();
            }
            else if(row==front.rows()-battleInspectorFromEnd){
                if(!story||story->battleGame.current!=4){frontNotice="Open during an active battle to inspect it.";return;}
                revealBattleEnemies=showBattleRecent=false;battleInspectionPage=0;
                battleInspection=inspectDebugBattle(*story,false,stopped);front.open(FrontPage::battleInspector);frontNotice.clear();
            }
            else if(row==front.rows()-retryBookmarksFromEnd){
                retrySelection=0;retryName.reset();confirmRetryLoad=false;refreshRetryBookmarks();
                front.open(FrontPage::retryBookmarks);frontNotice.clear();
            }
            else if(row==front.rows()-manualIssueFromEnd)captureManualIssue();
            else if(row==front.rows()-checkpointCompareFromEnd)openCheckpointComparison();
            else if(row==front.rows()-3)captureSuspend();
            else if(row==front.rows()-2)beginSuspendLoad(page,row);
            else returnFromMenu();
        }else if(page==FrontPage::debugScenario){
            if(row==front.rows()-2)playDebugScenario();
            else if(row==front.rows()-1)returnFromMenu();
            else debugNumber.emplace();
        }else if(page==FrontPage::storyInspector){
            if(row==0)frontNotice=copyDebugText(window,wide(storyInspection.diagnostic))?"Diagnostic copied.":"Clipboard is unavailable.";
            else returnFromMenu();
        }else if(page==FrontPage::stopHistory){
            if(row==4){returnFromMenu();return;}
            if(row==3){
                if(story&&!confirmStopLoad){confirmStopLoad=true;frontNotice="Confirm again to replace the current session with the latest field recovery.";return;}
                confirmStopLoad=false;beginRecovery(page,row);return;
            }
            if(stopHistory.empty()){frontNotice="There are no completed stop bundles.";return;}
            const auto& bundle=stopHistory.at(selectedStop);
            if(row==0){
                if(bundle.prefix==DebugStopBundle::Prefix::none){frontNotice="This stop only has a diagnostic.";return;}
                if(story&&!confirmStopLoad){confirmStopLoad=true;frontNotice="Confirm again to replace the current session. The checkpoint will open paused.";return;}
                confirmStopLoad=false;resumeDebugStop(bundle);
            }else if(row==1){pinDebugStop(bundle,stopPinsPath());refreshStopHistory();frontNotice="Stop bundle pinned.";}
            else frontNotice=copyDebugText(window,wide(readDebugStopDiagnostic(bundle)))?"Diagnostic copied.":"Clipboard is unavailable.";
        }else if(page==FrontPage::battleInspector){
            if(row==0){showBattleRecent=!showBattleRecent;battleInspectionPage=0;frontNotice.clear();}
            else if(row==1){revealBattleEnemies=!revealBattleEnemies;battleInspectionPage=0;
                battleInspection=inspectDebugBattle(*story,revealBattleEnemies,stopped);frontNotice.clear();}
            else if(row==2){
                auto diagnostic=battleInspection.diagnostic;
                for(const auto& entry:battleRecent)diagnostic+=entry+"\r\n";
                frontNotice=copyDebugText(window,wide(diagnostic))?"Diagnostic copied.":"Clipboard is unavailable.";
            }else returnFromMenu();
        }else if(page==FrontPage::retryBookmarks){
            if(retryName){saveRetryName();return;}
            if(row==3){returnFromMenu();return;}
            if(row<2){beginRetryName(row==1);return;}
            if(retryBookmarks.empty()){frontNotice="Create a bookmark first.";return;}
            const auto& entry=retryBookmarks.at(retrySelection);
            if(!entry.valid||!nativeSaveGameDataCompatible(entry.data,checkedReplayData())){frontNotice="This bookmark is damaged or needs compatible game data.";return;}
            if(story&&!confirmRetryLoad){confirmRetryLoad=true;frontNotice="Confirm again to open the bookmark and replace the current session.";return;}
            confirmRetryLoad=false;beginNativeLoad(entry.path,page,row);
        }else if(page==FrontPage::checkpointCompare){
            if(row==4){returnFromMenu();return;}
            if(row<2){if(compareSources.size()>1){compareSelection[row]=(compareSelection[row]+1)%compareSources.size();compareResult.reset();comparePage=0;frontNotice.clear();}return;}
            if(row==2){beginCheckpointComparison();return;}
            if(!compareResult){frontNotice="Compare two sources first.";return;}
            std::ostringstream text;
            text<<"Checkpoint comparison\r\nBefore: "<<compareSources[compareSelection[0]].label<<"\r\nAfter: "<<compareSources[compareSelection[1]].label<<"\r\n";
            for(const auto& row:*compareResult)text<<row.group<<" / "<<row.label<<"\t"<<row.before<<" -> "<<row.after<<"\r\n";
            frontNotice=copyDebugText(window,wide(text.str()))?"Comparison copied.":"Clipboard is unavailable.";
        }else if(page==FrontPage::display) {
            displayAdjust(window,row,1);
        }else if(page==FrontPage::gameplay) {
            if(adjustGameplayMenu(gameplayOptions,row,1))saveGameplayOptions();else returnFromMenu();
        }else if(page==FrontPage::partyConfig) {
            if(row==0)setHostSoundtrack(effectiveSoundtrack()==Soundtrack::original?Soundtrack::chiptune:Soundtrack::original);
            else if(row==1)openDisplay();
            else if(row==2)openControls(FrontPage::partyConfig);
            else if(row==3)openWindowColors(FrontPage::partyConfig);
        }else if(page==FrontPage::options) {
            if(row==3)openDisplay();
            else if(row==4)openControls(FrontPage::options);
            else if(row==5)openWindowColors(FrontPage::options);
            else if(row==6)openGameplay();
            else if(row==7)returnFromMenu();
            else if(row==0)setHostSoundtrack(effectiveSoundtrack()==Soundtrack::original?Soundtrack::chiptune:Soundtrack::original);
            else if(row==1){audioVolume=std::min(100,audioVolume+10);if(audio)audio->setVolume(audioVolume);saveAudioOptions();}
            else {audioMuted=!audioMuted;if(audio)audio->setMuted(audioMuted);saveAudioOptions();}
        }
    }catch(const std::exception& e){frontNotice=e.what();}
}
void pumpLoad() {
    if(compareReading){pumpCheckpointComparison();return;}
    if(pendingRetryCapture){
        try{
            if(!suspendReplay->step())return;
            auto save=verifiedCurrentSuspend(*suspendReplay);
            const auto path=writeDebugRetryBookmark(retryBookmarksPath(),*pendingRetryCapture,save);
            refreshRetryBookmarks(path);frontNotice="Exact session bookmark saved.";
        }catch(const std::exception& e){frontNotice=std::string("Could not save bookmark: ")+e.what();}
        pendingRetryCapture.reset();suspendReplay.reset();front.open(loadingReturn);front.row=loadingRow;updateAudioPause();
        return;
    }
    if(pendingNativeLoad||suspendReplay) {
        try {
            SuspendRecording recording;
            std::unique_ptr<FieldStoryRuntime> candidate;
            const bool suspended=bool(suspendReplay);
            if(suspended){
                if(!suspendReplay->step())return;
                candidate=suspendReplay->take();recording.save=suspendReplay->releaseSave();suspendReplay.reset();
                for(const auto& input:recording.save.journal.inputs)recording.actions+=input.repeat;
            }else{
                const auto path=*pendingNativeLoad;pendingNativeLoad.reset();
                recording.save.anchor=readNativeSave(path);recording.save.layout=layoutFingerprint();
                if(recording.save.anchor.suspend){
                    suspendReplay=desktopSuspendReplay(storySuspendFromNativeSave(std::move(recording.save.anchor)));
                    return;
                }
                candidate=loadStorySuspendAnchor(recording.save,root,configureStory,checkedIdentity());
            }
            if(candidate->debugProfile==scenarioDebugProfile){retainDebugReturn();parkedScenario.reset();}
            audio.reset();story=std::move(candidate);scene=&story->scene;
            battleRecent.clear();
            issueInputs.clear();presentedGameFrame.reset();
            suspendRecording=std::move(recording);
            resetBattleQuickMenu();journal.clear();stopped.clear();frame=story->frame;paused=suspended||loadingReturn==FrontPage::stopHistory||loadingReturn==FrontPage::retryBookmarks;nativeSession=true;
            if(!debugScenarioActive()){
                debugReturn.reset();parkedScenario.reset();
                if(automaticCapture){
                    if(suspendRecording->actions<=StorySuspend::maxInputs)automaticCapture->startNativeSession(*story,suspendRecording->save);
                    else automaticCapture->startNativeSession();
                }
            }
            heldKeys.fill(false);battleArtAssets.reset();battleArtError.clear();battleArt=startBattleArt;prepareBattleArt();
            front.hasGame=true;front.open(FrontPage::game);frontNotice.clear();startAudio(true);updateAudioPause();
        }catch(const std::exception& e){suspendReplay.reset();front.open(loadingReturn);front.row=loadingRow;frontNotice=std::string("Could not load game: ")+e.what();updateAudioPause();}
        return;
    }
    if(!replay)return;
    try {
        if(!replay->step())return;
        auto loadedJournal=replay->checkpoint().journal;auto boundary=replay->checkpoint().boundary;const auto loadedSeed=replay->checkpoint().seed;
        auto candidate=replay->take();audio.reset();story=std::move(candidate);scene=&story->scene;
        battleRecent.clear();
        issueInputs.clear();presentedGameFrame.reset();
        debugReturn.reset();parkedScenario.reset();suspendRecording.reset();
        resetBattleQuickMenu();journal=std::move(loadedJournal);stopped=std::move(boundary);frame=story->frame;paused=loadingReturn==FrontPage::stopHistory;storySeed=loadedSeed;nativeSession=false;
        if(automaticCapture)automaticCapture->startSession(*story,journal,storySeed);
        heldKeys.fill(false);battleArtAssets.reset();battleArtError.clear();battleArt=startBattleArt;prepareBattleArt();
        replay.reset();
        if(showTitleAfterDefeat())return;
        front.hasGame=true;front.open(FrontPage::game);frontNotice.clear();startAudio(true);updateAudioPause();if(!stopped.empty())retainStopReport();
    }catch(const std::exception& e){replay.reset();front.open(loadingReturn);front.row=loadingRow;frontNotice=std::string("Could not load game: ")+e.what();updateAudioPause();}
}
// The title can show both recovery and Quick Save alongside the current game.
int frontRowStep(){return front.page==FrontPage::debug?36:front.page==FrontPage::debugScenario?27:front.page==FrontPage::display?29:front.rows()>7?49:front.page==FrontPage::options||front.rows()>6?56:66;}
int frontRowTop(){return front.page==FrontPage::debug?128:front.page==FrontPage::debugScenario?106:front.page==FrontPage::display?92:180;}
int frontRowsBottom(){return frontRowTop()+front.rows()*frontRowStep();}
// Display options (also F7, F8, F11 and the [ ] \\ hotkeys during play). Every
// change applies immediately and is saved to preview-display.cfg.
void displayAdjust(HWND window,int row,int d) {
    // Shared with every frontend: app_display_menu.h.
    const auto effect=adjustDisplayMenu(display.presentation,display.fullscreen,display.expanded,row,d);
    if(effect==DisplayMenuEffect::back){returnFromMenu();return;}
    if(effect==DisplayMenuEffect::fullscreen&&window)display.applyFullscreen(window);
    display.changed(window);
    if(window&&effect==DisplayMenuEffect::windowSize&&!display.fullscreen)display.applyWindowSize(window);
}
std::vector<std::wstring> displayLabels() {
    std::vector<std::wstring> labels;
    for(const auto& label:displayMenuLabels(display.presentation,display.fullscreen,display.expanded))labels.push_back(wide(label));
    return labels;
}
std::vector<std::wstring> menuLabels() {
    switch(front.page) {
    case FrontPage::title:{std::vector<std::wstring> labels;for(const auto& label:titleLabels(titleState()))labels.push_back(std::wstring(label.begin(),label.end()));return labels;}
    case FrontPage::pause:{std::vector<std::wstring> labels{L"Resume",L"Save Game",L"Load Game",L"Options",L"Title Screen"};if(front.hasRecovery)labels.push_back(L"Resume Field Recovery");labels.push_back(L"Quit");return labels;}
    case FrontPage::options:return {(effectiveSoundtrack()==Soundtrack::chiptune?L"Soundtrack    Chiptune":L"Soundtrack    Original"),L"Volume    "+std::to_wstring(audioVolume)+L"%",audioMuted?L"Sound    Muted":L"Sound    On",L"Display",L"Controls",L"Window Colors",L"Gameplay",L"Back"};
    case FrontPage::display:return displayLabels();
    case FrontPage::gameplay:{std::vector<std::wstring> labels;for(const auto& label:gameplayMenuLabels(gameplayOptions))labels.push_back(wide(label));return labels;}
    case FrontPage::partyConfig:return {effectiveSoundtrack()==Soundtrack::chiptune?L"Soundtrack    Chiptune":L"Soundtrack    Original",L"Display",L"Controls",L"Window Colors"};
    case FrontPage::debug:{
        std::vector<std::wstring> rows{debugScenarioActive()?L"Capture Scenario Checkpoint":L"Capture Field Checkpoint",
            L"Load Field Checkpoint",L"Resume Field Recovery",L"Set Up Scenario",L"Load Scenario Checkpoint"};
        if(front.hasDebugReturn)rows.push_back(L"Return to Previous Game");
        else if(front.hasParkedScenario)rows.push_back(L"Resume Parked Scenario");
        rows.push_back(L"Story Inspector");
        rows.push_back(L"Stop History");
        rows.push_back(L"Battle Inspector");
        rows.push_back(L"Retry Bookmarks");
        rows.push_back(L"Capture Issue Report");
        rows.push_back(L"Compare Checkpoints");
        rows.push_back(L"Write Suspend");rows.push_back(L"Load Suspend");
        rows.push_back(L"Back");return rows;
    }
    default:return {};
    }
}
constexpr int savePanelX=160,savePanelY=98,savePanelWidth=640;
constexpr int saveListX=savePanelX+16,saveListY=savePanelY+52,saveListWidth=608,saveRowStep=48,saveRowHeight=44;
constexpr int fileX=160,fileY=176,fileWidth=640,fileListY=fileY+70,fileRowHeight=88;
constexpr int fileConfirmX=fileX+376,fileConfirmY=fileY+162,fileConfirmStep=57;
// Original presentation: window pixel -> logical 640x384 transform of the last painted game image.
std::optional<std::array<float,6>> originalUiTransform;
bool showingSaveScene(){return front.slotList() || front.page==FrontPage::overwrite || front.page==FrontPage::loading;}
// Save Game opened from the running game (field menu Save, the chapter-end save scene) and its
// overwrite confirmation: drawn in the game's UI layer like the party menu, with the music playing.
bool inGameFiles(){return story && !replayStates && front.back==FrontPage::game && (front.slotList() || front.page==FrontPage::overwrite);}
int savePageSize(){return replayStates?saveRowsPerPage:gameFileRowsPerPage;}
int saveSceneRowAt(float x,float y) {
    if(front.page==FrontPage::loading)return -1;
    if(!replayStates&&front.page==FrontPage::overwrite){
        for(int i=0;i<2;++i){
            const int top=fileConfirmY+i*fileConfirmStep;
            if(x>=fileConfirmX+104&&x<fileConfirmX+256&&y>=top&&y<top+40)return i;
        }
        return -1;
    }
    const int left=replayStates?saveListX:fileX+2,width=replayStates?saveListWidth:592;
    const int top=replayStates?saveListY:fileListY,step=replayStates?saveRowStep:fileRowHeight;
    const int height=replayStates?saveRowHeight:fileRowHeight;
    if(x<left||x>=left+width||y<top)return -1;
    const int offset=int((y-top)/step);
    if(offset>=savePageSize()||y>=top+offset*step+height)return -1;
    const int row=(front.slotList()?front.firstSaveRow(savePageSize()):0)+offset;
    return row<front.rows()?row:-1;
}
GameFileArt& gameFileArt(){
    static std::filesystem::path artRoot;
    static std::optional<GameFileArt> art;
    if(!art||root!=artRoot){art.emplace(root);artRoot=root;}
    return *art;
}
void drawGameFiles(Gdiplus::Graphics& g,int originX=fileX,int originY=fileY,const MenuCanvas& placement={}) {
    using namespace Gdiplus;
    auto& art=gameFileArt();
    const auto style=g.Save();
    g.TranslateTransform(float(originX),float(originY));
    g.SetInterpolationMode(InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(PixelOffsetModeHalf);
    SolidBrush ink(Color(255,255,255,255)),muted(Color(255,176,196,226)),selected(Color(255,255,232,169));
    SolidBrush backdrop(Color(255,12,24,58));
    const auto& area=placement.target;
    g.FillRectangle(&backdrop,area.x,area.y,area.width,area.height);
    Font labels(pixelFamily.get(),pixelEm(g,12),FontStyleRegular,UnitPixel);
    const auto window=[&](int x,int y,int w,int h){
        const auto r=placement.rect(x,y,w,h);previewWindow(g,r.x,r.y,r.width,r.height);
    };
    const auto selection=[&](int x,int y,int w,int h){
        const auto r=placement.rect(x,y,w,h);previewSelection(g,r.x,r.y,r.width,r.height);
    };
    const auto text=[&](const std::wstring& value,int x,int y,int width,SolidBrush& brush,StringAlignment align=StringAlignmentNear) {
        StringFormat line;line.SetTrimming(StringTrimmingEllipsisCharacter);line.SetFormatFlags(StringFormatFlagsNoWrap);line.SetAlignment(align);
        const auto r=placement.rect(x,y,width,19);
        g.DrawString(value.c_str(),-1,&labels,RectF(float(r.x),float(r.y),float(r.width),float(r.height)),&line,&brush);
    };
    const auto layout=[&](unsigned id){return fieldMenuLayout(art.layout,id);};
    const auto block=[&](unsigned id){const auto r=layout(id);window(r.x,r.y,r.width,r.height);};
    const auto fileLabel=[](int id){return id==totalSaveSlots?std::wstring(L"Back"):id==debugSaveSlot?std::wstring(L"Debug"):L"File "+std::to_wstring(id+1);};
    const auto portraits=[&](const SaveSlot& slot,int x,int y){
        for(unsigned i=0;i<slot.party.size();++i){
            if(!slot.party[i])continue;
            try{
                auto& pixels=art.portrait(slot.party[i]->image,true);
                if(pixels.rgba.empty())continue;
                Bitmap bitmap(pixels.width,pixels.height,pixels.width*4,PixelFormat32bppARGB,pixels.rgba.data());
                const auto centerX=int(std::lround(placement.x(x+48*int(i))));
                const auto centerY=int(std::lround(placement.y(y)));
                g.DrawImage(&bitmap,centerX-28,centerY-24,pixels.width,pixels.height);
            }catch(const std::exception&){
                // Missing custom artwork does not affect save compatibility.
            }
        }
    };
    const auto row=[&](int index,int y,bool active){
        window(2,y+70,592,fileRowHeight);
        if(active)selection(8,y+73,100,20);
        const auto draw=[&](unsigned id,const std::string& value,SolidBrush& color,int maxWidth=120,int dx=0){
            const auto r=layout(id);const auto align=(r.flags&7)==4?StringAlignmentFar:StringAlignmentNear;
            text(wideSaveLabel(value),r.x+dx-(align==StringAlignmentFar?maxWidth:0),y+r.y-4,maxWidth,color,align);
        };
        const auto number=layout(0x120);
        text(fileLabel(index),number.x,y+number.y-4,90,active?selected:ink);
        if(index==totalSaveSlots)return;
        const auto& slot=saveSlots.at(index);
        if(!slot.valid){
            text(wideSaveLabel(slot.exists||index==debugSaveSlot?slot.label:art.messages.at(layout(0x122).value)),
                100,y+103,390,muted,StringAlignmentCenter);return;
        }
        const auto lead=std::find_if(slot.party.begin(),slot.party.end(),[](const auto& member){return member.has_value();});
        if(slot.story>=0&&slot.story<=4)draw(0x123,art.messages.at(0x219+slot.story),ink,180,-24);
        draw(0x137,slot.location,ink,278);
        const auto time=layout(0x138);
        text(wide(slot.playTime),time.x-94,y+time.y-4,94,ink,StringAlignmentFar);
        if(lead!=slot.party.end()){
            const auto m=(*lead)->image.view();
            const auto member=[&](int kind){
                if(kind==0&&!slot.leader.empty())return slot.leader;
                if(m.u8(0x34)>=art.jobs.size()||m.u8(0x34)>=art.tables.jobs.size())return std::string{};
                return fieldMenuMemberText(m,art.tables,kind,art.jobs,[&](int id){return art.messages.at(id);});
            };
            for(unsigned id:{0x127,0x128,0x12e,0x131})draw(id,art.messages.at(layout(id).value),ink);
            draw(0x126,art.messages.at(layout(0x126).value),ink,52);
            for(unsigned id:{0x12a,0x12b,0x12c,0x12f,0x130,0x132})draw(id,member(layout(id).value),ink,
                id==0x12a?136:id==0x12b?132:68);
            const int hp=m.i32(0x118);
            SolidBrush hpColor(hp==0?Color(255,255,0,0):hp<=m.i32(0x1f0)/8?Color(255,242,101,34):Color(255,255,255,255));
            draw(0x12d,member(4),hpColor);
            const auto job=m.u8(0x34);
            if(job<20&&(m.u8(0xbc)&1)&&m.i8(0xc4+job)>=20)draw(0x135,art.messages.at(105),ink);
            else{draw(0x133,art.messages.at(82),ink,59);draw(0x134,member(3),ink,32);}
        }
        const auto anchor=layout(0x136);
        portraits(slot,anchor.x,y+anchor.y);
    };
    if(area.width!=640||area.height!=384)window(0,0,640,384);
    if(front.page==FrontPage::overwrite){
        const auto& slot=saveSlots.at(front.slot);
        window(0,0,376,336);
        window(12,76,352,100); // Holds the full stand pose (origin 150, feet +23).
        text(fileLabel(front.slot),24,88,304,ink);
        if(slot.valid){
            text(wideSaveLabel(slot.leader),24,109,304,ink);
            portraits(slot,47,150);
        }else text(wideSaveLabel(slot.label),24,120,304,muted);
        block(0x139);block(0x13a);block(0x13b);
        text(fileLabel(front.slot),376,14,264,ink,StringAlignmentCenter);
        text(confirmingGameLoad?L"Load this file?":L"Overwrite this file?",396,64,236,selected);
        for(int i=0;i<2;++i){
            const auto r=layout(0x142+i);
            window(r.x,r.y,r.width,r.height);
            if(front.row==i)selection(r.x+4,r.y+4,r.width-8,r.height-8);
            text(i==0?L"Yes":L"No",r.x,r.y+11,r.width,ink,StringAlignmentCenter);
        }
        if(slot.valid){
            text(wideSaveLabel(slot.location),392,282,232,ink,StringAlignmentCenter);
            text(L"Time  "+wide(slot.playTime),390,301,122,ink,StringAlignmentCenter);
            text(std::to_wstring(slot.gil)+L" gil",508,301,116,ink,StringAlignmentCenter);
        }
    }else{
        block(0x11c);block(0x11d);
        const auto title=front.page==FrontPage::save?L"Save Game":front.page==FrontPage::load?L"Load Game":L"Loading Game";
        text(title,0,5,640,ink,StringAlignmentCenter);
        if(front.slotList()){
            text(front.page==FrontPage::save?L"Choose a file to save to.":L"Choose a file to load.",2,36,592,ink,StringAlignmentCenter);
            const int first=front.firstSaveRow(gameFileRowsPerPage);
            for(int i=first;i<std::min(first+gameFileRowsPerPage,front.rows());++i)
                row(i,(i-first)*fileRowHeight,i==front.row);
            const auto scroll=placement.rect(610,70,0,264);
            previewScroll(g,scroll.x,scroll.y,scroll.height,front.rows(),first,gameFileRowsPerPage);
            text(std::to_wstring(first/gameFileRowsPerPage+1)+L" / "+std::to_wstring(front.lastSavePage(gameFileRowsPerPage)+1),540,345,84,muted,StringAlignmentFar);
        }
    }
    if(!frontNotice.empty())text(wideSaveLabel(frontNotice),14,345,505,selected);
    else if(front.slotList())text(gameplayPromptText("{vertical}: file    {horizontal}: page    {confirm}: select    {cancel}: back"),14,345,508,muted);
    g.Restore(style);
}
struct MenuPaint {
    Gdiplus::Graphics& g;
    const MenuCanvas& placement;
    void window(int x,int y,int w,int h) const {
        const auto r=placement.rect(x,y,w,h);previewWindow(g,r.x,r.y,r.width,r.height);
    }
    void selection(int x,int y,int w,int h) const {
        const auto r=placement.rect(x,y,w,h);previewSelection(g,r.x,r.y,r.width,r.height);
    }
    void fill(const Gdiplus::Brush* brush,int x,int y,int w,int h) const {
        const auto r=placement.rect(x,y,w,h);g.FillRectangle(brush,r.x,r.y,r.width,r.height);
    }
    Gdiplus::PointF point(float x,float y) const {
        return {float(placement.x(x)),float(placement.y(y))};
    }
    void text(const wchar_t* value,int length,const Gdiplus::Font* face,const Gdiplus::PointF& p,const Gdiplus::Brush* brush) const {
        g.DrawString(value,length,face,point(p.X,p.Y),brush);
    }
    void text(const wchar_t* value,int length,const Gdiplus::Font* face,const Gdiplus::RectF& r,
        const Gdiplus::StringFormat* format,const Gdiplus::Brush* brush) const {
        const auto x=placement.x(r.X),y=placement.y(r.Y);
        g.DrawString(value,length,face,Gdiplus::RectF(float(x),float(y),float(placement.x(r.GetRight())-x),
            float(placement.y(r.GetBottom())-y)),format,brush);
    }
};

bool expandedFrontMenu() {
    return display.presentation.mode==PresentationMode::adaptive&&display.presentation.uiLayout==UiLayoutMode::adaptive;
}
struct FrontMenuSpace {
    PixelRect viewport;
    float scale;
    MenuCanvas placement;
    float left()const{return viewport.x+(viewport.width-placement.target.width*scale)/2;}
    float top()const{return viewport.y+(viewport.height-placement.target.height*scale)/2;}
};
FrontMenuSpace frontMenuSpace(int width,int height) {
    const PixelRect client{0,0,width,height};
    const auto viewport=expandedFrontMenu()?presentationViewport(client,display.presentation):client;
    const float scale=std::min(float(viewport.width)/canvasWidth,float(viewport.height)/canvasHeight);
    const PixelRect original{0,0,canvasWidth,canvasHeight};
    auto resized=original;
    if(expandedFrontMenu()&&scale>0){
        resized.width=int(std::lround(viewport.width/scale));
        resized.height=int(std::lround(viewport.height/scale));
    }
    return {viewport,scale,{original,resized}};
}
PixelRect frontContentBounds(const MenuCanvas& placement) {
    return debugPanels()?placement.rect(0,48,canvasWidth,canvasHeight-48):placement.target;
}
void drawSaveScene(Gdiplus::Graphics& g,const MenuCanvas& placement) {
    if(!replayStates){
        if(expandedFrontMenu())drawGameFiles(g,0,0,MenuCanvas{{0,0,640,384},frontContentBounds(placement)});
        else drawGameFiles(g);
        return;
    }
    const MenuPaint paint{g,placement};
    using namespace Gdiplus;
    SolidBrush ink(Color(255,235,244,255)),muted(Color(255,178,197,221)),accent(Color(255,255,232,169));
    Font heading(pixelFamily.get(),pixelEm(g,19),FontStyleRegular,UnitPixel);
    Font label(pixelFamily.get(),pixelEm(g,16),FontStyleRegular,UnitPixel),detail(pixelFamily.get(),pixelEm(g,13),FontStyleRegular,UnitPixel);
    StringFormat text;
    text.SetTrimming(StringTrimmingEllipsisCharacter);
    text.SetFormatFlags(StringFormatFlagsNoWrap);
    paint.window(savePanelX,savePanelY,savePanelWidth,384);
    const wchar_t* title=front.page==FrontPage::load?(replayStates?L"Load State":L"Load Game"):
        front.page==FrontPage::overwrite?L"Replace this save?":
        front.page==FrontPage::loading?L"Loading Game":(replayStates?L"Save State":L"Save Game");
    paint.text(title,-1,&heading,PointF(saveListX+8,savePanelY+12),&ink);

    if(front.slotList()) {
        const int first=front.firstSaveRow();
        const auto page=L"Page "+std::to_wstring(first/saveRowsPerPage+1)+L" / "+std::to_wstring(front.lastSavePage()+1);
        paint.text(page.c_str(),-1,&detail,PointF(saveListX+476,savePanelY+17),&muted);
        for(int row=first;row<std::min(first+saveRowsPerPage,front.rows());++row) {
            const int y=saveListY+(row-first)*saveRowStep;
            paint.window(saveListX,y,saveListWidth,saveRowHeight);
            if(row==front.row)paint.selection(saveListX+4,y+4,saveListWidth-8,saveRowHeight-8);
            const auto name=row==totalSaveSlots?L"Back":wide(saveSlotName(row));
            paint.text(name.c_str(),-1,&label,PointF(saveListX+23,float(y+12)),row==front.row?&accent:&ink);
            if(row<totalSaveSlots) {
                const auto& slot=saveSlots[row];
                paint.text(wideSaveLabel(slot.label).c_str(),-1,&detail,RectF(saveListX+175,float(y+15),410,25),&text,slot.valid?&ink:&muted);
            }
        }
        paint.text(gameplayPromptText("{vertical}: select    {horizontal}: page    {confirm}: accept    {cancel}: back").c_str(),-1,&detail,PointF(saveListX+8,savePanelY+344),&muted);
    }else if(front.page==FrontPage::overwrite) {
        const wchar_t* choices[]{L"Overwrite save",L"Keep existing save"};
        for(int row=0;row<front.rows();++row) {
            const int y=saveListY+row*saveRowStep;
            paint.window(saveListX,y,saveListWidth,saveRowHeight);
            if(row==front.row)paint.selection(saveListX+4,y+4,saveListWidth-8,saveRowHeight-8);
            paint.text(choices[row],-1,&label,PointF(saveListX+23,float(y+12)),row==front.row?&accent:&ink);
        }
        const auto warning=wide(saveSlotName(front.slot))+L" will be replaced.";
        paint.text(warning.c_str(),-1,&detail,PointF(saveListX+8,savePanelY+166),&muted);
    }else if(replay) {
        const auto total=replay->total();
        const int progress=total?int(std::uint64_t(replay->completed())*100/total):100;
        paint.window(saveListX,saveListY,saveListWidth,20);
        paint.fill(&accent,saveListX+4,saveListY+4,(saveListWidth-8)*progress/100,12);
        const auto note=std::to_wstring(progress)+L"%    "+actionPrompt(cancelControl)+L": cancel";
        paint.text(note.c_str(),-1,&detail,PointF(saveListX+8,saveListY+34),&muted);
    }
    if(!frontNotice.empty())
        paint.text(wide(frontNotice).c_str(),-1,&detail,RectF(saveListX+8,savePanelY+305,592,36),&text,&accent);
}
std::wstring controlKeyName(unsigned key) {
    if(key==VK_ESCAPE)return L"Esc";
    const auto code=MapVirtualKeyW(key,MAPVK_VK_TO_VSC);
    wchar_t name[64]{};
    const long extended=(key>=VK_LEFT&&key<=VK_DOWN)||key==VK_INSERT||key==VK_DELETE?1L<<24:0;
    return GetKeyNameTextW((code<<16)|extended,name,64)?std::wstring(name):std::to_wstring(key);
}
std::wstring controlPadName(unsigned buttons) {
    return wide(desktop::padButtonName(buttons));
}
std::wstring actionPrompt(int action) {
    if(controllerPrompts&&controls.pad[action])return controlPadName(controls.pad[action]);
    return controlKeyName(controls.keys[action]);
}
std::wstring menuPrompts(){
    return actionPrompt(confirmControl)+L" Select    "+actionPrompt(cancelControl)+L" Back";
}
void saveControls(){
    frontNotice=controls.save()?"":"Controls could not be saved.";
}
void controlsKey(unsigned key) {
    if(key==VK_ESCAPE||key==VK_BACK){returnFromMenu();return;}
    if(key==VK_LEFT||key==VK_RIGHT){bindController=!bindController;return;}
    if(key==VK_UP)bindingRow=(bindingRow+controlCount+2)%(controlCount+3);
    else if(key==VK_DOWN)bindingRow=(bindingRow+1)%(controlCount+3);
    else if(key==VK_DELETE&&bindController&&bindingRow<controlCount&&DesktopControls::validPad(0,bindingRow)){
        controls.bind(bindingRow,0,true);saveControls();
    }
    else if(key==VK_RETURN){
        if(bindingRow<controlCount){
            if(!bindController||controls.controller){
                capturingBinding=true;waitForPadRelease=priorPad!=0;capturedChord=0;
            }
        }
        else if(bindingRow==controlCount){controls.controller=!controls.controller;saveControls();}
        else if(bindingRow==controlCount+1){controls.reset();saveControls();}
        else returnFromMenu();
    }
}
void drawControls(Gdiplus::Graphics& g,const MenuCanvas& placement) {
    Gdiplus::Font body(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    const auto content=expandedFrontMenu()?MenuCanvas{{170,86,620,600},frontContentBounds(placement)}:placement;
    const MenuPaint paint{g,content};
    using namespace Gdiplus;
    SolidBrush ink(Color(255,240,245,255)),accent(Color(255,255,232,169));
    Font heading(pixelFamily.get(),pixelEm(g,18),FontStyleRegular,UnitPixel);
    const auto draw=[&](const std::wstring& text,int x,int y,Font* face){paint.text(text.c_str(),-1,face,PointF(float(x),float(y)),&ink);};
    paint.window(170,86,620,600);
    draw(L"Controls",194,101,&heading);
    draw(bindController?L"Controller":L"Keyboard",639,107,&body);
    constexpr int visible=16;
    const int first=std::clamp(bindingRow-visible+1,0,controlCount+3-visible);
    for(int row=first;row<std::min(first+visible,controlCount+3);++row){
        const int y=140+(row-first)*27;
        if(row==bindingRow)paint.selection(185,y,588,25);
        if(row<controlCount){
            draw(controlActions[row].label,209,y+5,&body);
            const auto pad=controlPadName(controls.pad[row]);
            draw(bindController?(pad.empty()?L"Unassigned":pad):controlKeyName(controls.keys[row]),575,y+5,&body);
        }else if(row==controlCount)draw(controls.controller?L"Controller enabled":L"Controller disabled",209,y+5,&body);
        else draw(row==controlCount+1?L"Restore defaults":L"Back",209,y+5,&body);
    }
    const auto hint=capturingBinding?(bindController?(bindingRow>=gameplayControlCount?L"Hold two buttons together, then release.":L"Press a controller button."):L"Press a keyboard key."):
        (bindController?L"Left / Right switches device. Delete clears a shortcut chord.":L"Left / Right switches device. Confirm changes the binding.");
    paint.text(hint,-1,&body,PointF(194,636),&accent);
    if(!frontNotice.empty())draw(wide(frontNotice),194,659,&body);
}
constexpr int colorRowX=520,colorRowY=168,colorRowWidth=348,colorRowHeight=58;
constexpr int colorSliderX=600,colorSliderWidth=202,swatchX=76,swatchWidth=96,swatchY=457;
constexpr std::array<const wchar_t*,4> windowCornerLabels{L"Top left",L"Top right",L"Bottom left",L"Bottom right"};
void saveWindowColors(){
    frontNotice=windowColors.save()?"":"Window color preferences could not be saved.";
}
void windowColorsKey(unsigned key) {
    if(key==VK_BACK||key==VK_ESCAPE){returnFromMenu();return;}
    if(key==VK_UP||key==VK_DOWN){front.move(key==VK_UP?-1:1);return;}
    const bool confirm=key==VK_RETURN||key==VK_SPACE;
    if(front.row==5){if(confirm)returnFromMenu();return;}
    const bool fine=key=='Q'||key=='E';
    if(!confirm&&!fine&&key!=VK_LEFT&&key!=VK_RIGHT)return;
    const int direction=(key==VK_LEFT||key=='Q')?-1:1;
    if(front.row==0)windowColors.select(direction);
    else if(front.row==1){windowColorCorner=unsigned((int(windowColorCorner)+direction+4)%4);return;}
    else {
        const unsigned channel=unsigned(front.row-2);
        const int value=windowChannel(windowColors.corners()[windowColorCorner],channel);
        windowColors.setChannel(windowColorCorner,channel,value+direction*(fine?1:8));
    }
    saveWindowColors();
}
bool windowColorsPointer(double x,double y,bool click) {
    if(y>=swatchY&&y<swatchY+63&&x>=swatchX&&x<swatchX+4*swatchWidth){
        if(click){windowColorCorner=unsigned((x-swatchX)/swatchWidth);front.row=1;}
        return true;
    }
    if(x<colorRowX||x>=colorRowX+colorRowWidth||y<colorRowY||y>=colorRowY+6*colorRowHeight)return false;
    front.row=int((y-colorRowY)/colorRowHeight);
    if(click){
        if(front.row>=2&&front.row<=4&&x>=colorSliderX&&x<=colorSliderX+colorSliderWidth){
            windowColors.setChannel(windowColorCorner,unsigned(front.row-2),int(std::lround(255*(x-colorSliderX)/colorSliderWidth)));
            saveWindowColors();
        }else windowColorsKey(x<colorRowX+colorRowWidth/2&&front.row<=1?VK_LEFT:VK_RETURN);
    }
    return true;
}
void drawWindowColors(Gdiplus::Graphics& g,const MenuCanvas& placement) {
    using namespace Gdiplus;
    const MenuPaint paint{g,placement};
    Font title(pixelFamily.get(),pixelEm(g,24),FontStyleRegular,UnitPixel),label(pixelFamily.get(),pixelEm(g,17),FontStyleRegular,UnitPixel),
        caption(pixelFamily.get(),pixelEm(g,13),FontStyleRegular,UnitPixel);
    SolidBrush ink(Color(255,245,249,255)),dim(Color(255,180,199,225)),accent(Color(255,255,232,169)),
        editor(Color(255,15,24,43)),track(Color(255,4,10,22));
    const auto text=[&](const wchar_t* value,int x,int y,const Font& face,const Brush& brush){
        paint.text(value,-1,&face,PointF(float(x),float(y)),&brush);
    };
    paint.window(52,79,856,552);
    // Keep the editor legible when the preview itself is set to a very light color.
    paint.fill(&editor,56,83,848,544);
    text(L"Window Colors",76,102,title,ink);
    text(L"Live preview",76,176,label,ink);
    paint.window(76,212,382,218);
    text(L"The party is ready.",102,250,label,ink);
    text(L"Confirm",102,345,label,ink);
    const auto& corners=windowColors.corners();
    for(unsigned i=0;i<corners.size();++i){
        const int x=swatchX+int(i)*swatchWidth;
        if(i==windowColorCorner)paint.selection(x,swatchY,swatchWidth-4,39);
        SolidBrush swatch(Color(0xff000000U|corners[i]));paint.fill(&swatch,x+8,swatchY+6,swatchWidth-20,27);
        text(windowCornerLabels[i],x+2,swatchY+44,caption,i==windowColorCorner?accent:dim);
    }
    constexpr const wchar_t* labels[]{L"Preset",L"Corner",L"Red",L"Green",L"Blue",L"Back"};
    constexpr std::array<ARGB,3> channelColors{0xffe27077,0xff71bd87,0xff78a8f3};
    for(int row=0;row<6;++row){
        const int y=colorRowY+row*colorRowHeight;
        if(row==front.row)paint.selection(colorRowX,y,colorRowWidth,50);
        text(labels[row],colorRowX+18,y+15,label,row==front.row?accent:ink);
        if(row<2){
            const auto name=row==0?windowPresetNames[unsigned(windowColors.preset)]:windowCornerLabels[windowColorCorner];
            const std::wstring value=L"<  "+std::wstring(name)+L"  >";
            text(value.c_str(),colorRowX+116,y+16,label,ink);
        }else if(row<5){
            const unsigned channel=unsigned(row-2);
            const int value=windowChannel(corners[windowColorCorner],channel);
            paint.fill(&track,colorSliderX,y+20,colorSliderWidth,11);
            SolidBrush fill{Color(channelColors[channel])};
            const int length=colorSliderWidth*value/255;
            if(length)paint.fill(&fill,colorSliderX,y+20,length,11);
            paint.fill(&ink,colorSliderX+std::min(length,colorSliderWidth-3),y+17,3,17);
            text(std::to_wstring(value).c_str(),821,y+16,label,ink);
        }
    }
    text(gameplayPromptText("{horizontal}: adjust    {members}: fine tune    {cancel}: back").c_str(),76,560,caption,dim);
    if(!frontNotice.empty())text(wide(frontNotice).c_str(),76,592,caption,accent);
}
std::wstring gameplayPromptText(const std::string& original){
    auto label=wide(original);
    if(label.find(L'{')==std::wstring::npos)return label;
    const auto pair=[](int first,int second){return actionPrompt(first)+L" / "+actionPrompt(second);};
    const auto replace=[&](std::wstring_view from,const auto& makeLabel){
        for(auto pos=label.find(from);pos!=std::wstring::npos;){
            const auto name=makeLabel();
            label.replace(pos,from.size(),name);
            pos=label.find(from,pos+name.size());
        }
    };
    const std::pair<std::wstring_view,int> actions[]{
        {L"{confirm}",confirmControl},{L"{cancel}",cancelControl},{L"{sort}",sortControl},
        {L"{context}",shopModeControl},{L"{optimize}",optimizeControl},{L"{remove}",removeEquipmentControl},
        {L"{restore}",restoreNameControl},{L"{up}",upControl},{L"{down}",downControl},{L"{pause}",pauseControl}};
    for(const auto& [token,action]:actions)replace(token,[&]{return actionPrompt(action);});
    replace(L"{members}",[&]{return pair(previousMemberControl,nextMemberControl);});
    replace(L"{horizontal}",[&]{return pair(leftControl,rightControl);});
    replace(L"{vertical}",[&]{return pair(upControl,downControl);});
    replace(L"{move}",[&]{
        const DesktopControls defaults;
        const auto& actual=controllerPrompts?controls.pad:controls.keys;
        const auto& standard=controllerPrompts?defaults.pad:defaults.keys;
        if(std::equal(actual.begin(),actual.begin()+4,standard.begin()))return std::wstring(controllerPrompts?L"D-pad":L"Arrows");
        return pair(upControl,downControl)+L" / "+pair(leftControl,rightControl);
    });
    return label;
}
std::wstring configPagePrompt(){
    return actionPrompt(previousMemberControl)+L" / "+actionPrompt(nextMemberControl)+L" Switch tab";
}
void drawPartyConfig(Gdiplus::Graphics& g,const MenuCanvas& placement){
    using namespace Gdiplus;
    const MenuPaint paint{g,placement};
    SolidBrush ink(Color(255,240,245,255)),muted(Color(255,176,196,226));
    Font label(pixelFamily.get(),pixelEm(g,20),FontStyleRegular,UnitPixel),detail(pixelFamily.get(),pixelEm(g,15),FontStyleRegular,UnitPixel);
    paint.window(0,0,960,86);
    paint.window(0,86,960,530);
    paint.window(0,616,960,120);
    paint.text(L"Config",-1,&label,PointF(24,28),&ink);
    paint.window(528,14,210,56);paint.window(738,14,210,56);paint.selection(740,16,206,52);
    paint.text(L"Game",-1,&detail,PointF(553,32),&muted);
    paint.text(L"Desktop",-1,&detail,PointF(766,32),&ink);
    const auto rows=menuLabels();
    for(int i=0;i<int(rows.size());++i){
        const int y=110+i*92;
        if(front.row==i)paint.selection(10,y,940,70);
        paint.text(rows[i].c_str(),-1,&label,PointF(40,float(y+22)),&ink);
    }
    paint.text((configPagePrompt()+L"    "+menuPrompts()).c_str(),-1,&detail,PointF(24,643),&muted);
    if(!frontNotice.empty())paint.text(wide(frontNotice).c_str(),-1,&detail,PointF(24,683),&ink);
}
void drawFront(Gdiplus::Graphics& g,const MenuCanvas& placement) {
    using namespace Gdiplus;
    const MenuPaint paint{g,placement};
    if(front.page==FrontPage::partyConfig){drawPartyConfig(g,placement);return;}
    if(front.page==FrontPage::controls){drawControls(g,placement);return;}
    if(front.page==FrontPage::windowColors){drawWindowColors(g,placement);return;}
    if(front.page==FrontPage::loading&&(pendingRetryCapture||compareReading)){
        if(expandedFrontMenu())paint.window(0,0,canvasWidth,canvasHeight);
        paint.window(230,260,500,175);
        SolidBrush ink(Color(255,240,245,255));
        Font label(pixelFamily.get(),pixelEm(g,18),FontStyleRegular,UnitPixel),caption(pixelFamily.get(),pixelEm(g,13),FontStyleRegular,UnitPixel);
        paint.text(compareReading?L"Reading Checkpoints":L"Verifying Exact Bookmark",-1,&label,PointF(252,286),&ink);
        const auto source=compareReading?compareSources.at(compareSelection[compareReading->side]).label:*pendingRetryCapture;
        paint.text(wideSaveLabel(source).c_str(),-1,&caption,RectF(252,329,448,30),nullptr,&ink);
        paint.text(L"Esc cancels",-1,&caption,PointF(252,391),&ink);
        return;
    }
    if(showingSaveScene()){
        if(expandedFrontMenu())paint.window(0,0,canvasWidth,canvasHeight);
        drawSaveScene(g,placement);return;
    }
    if(expandedFrontMenu()){
        paint.window(0,0,502,canvasHeight);
        paint.window(502,0,canvasWidth-502,canvasHeight);
    }
    SolidBrush ink(Color(255,240,245,255)),muted(Color(255,176,196,226)),accent(Color(255,255,232,169));
    Font logo(pixelFamily.get(),pixelEm(g,26),FontStyleRegular,UnitPixel),subtitle(pixelFamily.get(),pixelEm(g,15),FontStyleRegular,UnitPixel);
    Font label(pixelFamily.get(),pixelEm(g,19),FontStyleRegular,UnitPixel),captionFont(pixelFamily.get(),pixelEm(g,13),FontStyleRegular,UnitPixel);
    if(front.page==FrontPage::checkpointCompare){
        paint.window(60,110,430,470);
        paint.text(L"Compare Checkpoints",-1,&label,PointF(82,130),&ink);
        const auto line=[&](const std::string& text,int y,Brush* brush){
            paint.text(wideSaveLabel(text).c_str(),-1,&captionFont,RectF(82,float(y),391,27),nullptr,brush);
        };
        if(compareSources.empty())line("Save a game or create a bookmark to compare.",174,&muted);
        else{
            line("Before   "+compareSources.at(compareSelection[0]).label,169,&ink);
            line("After     "+compareSources.at(compareSelection[1]).label,194,&ink);
        }
        if(compareResult&&!compareResult->empty()){
            const auto first=comparePage*compareRowsPerPage,last=std::min(first+compareRowsPerPage,compareResult->size());
            for(auto i=first;i<last;++i){
                const auto& change=compareResult->at(i);const int y=235+int(i-first)*49;
                paint.text(wideSaveLabel(change.group+" / "+change.label).c_str(),-1,&captionFont,RectF(82,float(y),391,18),nullptr,&ink);
                line(change.before+" -> "+change.after,y+19,&muted);
            }
            line("Left / Right on Compare   Page "+std::to_string(comparePage+1)+" / "+
                std::to_string((compareResult->size()+compareRowsPerPage-1)/compareRowsPerPage),544,&muted);
        }else if(compareSources.size()>1)line("Left / Right on Before or After changes the source.",544,&muted);
        paint.window(510,frontRowTop()-10,390,front.rows()*frontRowStep()+20);
        const wchar_t* actions[]{L"Before",L"After",L"Compare",L"Copy Comparison",L"Back"};
        for(int i=0;i<front.rows();++i){
            const int y=frontRowTop()+i*frontRowStep();
            if(i==front.row)paint.selection(520,y,370,frontRowStep()-6);
            paint.text(actions[i],-1,&captionFont,PointF(544,float(y+19)),i==front.row?&accent:&ink);
        }
        if(!frontNotice.empty())paint.text(wideSaveLabel(frontNotice).c_str(),-1,&captionFont,
            RectF(532,float(frontRowsBottom()+18),344,80),nullptr,&accent);
        return;
    }
    if(front.page==FrontPage::retryBookmarks){
        paint.window(60,132,430,430);
        paint.text(L"Retry Bookmarks",-1,&label,PointF(82,153),&ink);
        if(retryBookmarks.empty())paint.text(L"No bookmarks yet.",-1,&captionFont,PointF(82,201),&muted);
        const auto first=retrySelection/retryRowsPerPage*retryRowsPerPage;
        const auto last=std::min(first+retryRowsPerPage,retryBookmarks.size());
        const auto data=retryBookmarks.empty()?0:checkedReplayData();
        for(auto i=first;i<last;++i){
            const auto& entry=retryBookmarks[i];const int y=190+int(i-first)*50;const bool selected=i==retrySelection;
            if(selected)paint.selection(72,y,405,46);
            paint.text(wide(entry.name).c_str(),-1,&captionFont,PointF(82,float(y+5)),selected?&accent:&ink);
            const auto details=!entry.valid?std::string("Damaged bookmark"):!nativeSaveGameDataCompatible(entry.data,data)?std::string("Different game data"):
                std::string(entry.exact?"Exact session":"Field reload")+(entry.scenario?" (Debug)":"")+
                "   "+saveLocationName(entry.map,entry.mapNameId,entry.story)+"   Frame "+std::to_string(entry.frame);
            paint.text(wideSaveLabel(details).c_str(),-1,&captionFont,RectF(82,float(y+25),383,21),nullptr,&muted);
        }
        if(!retryBookmarks.empty()){
            const auto page=L"Left / Right   "+std::to_wstring(retrySelection+1)+L" / "+std::to_wstring(retryBookmarks.size());
            paint.text(page.c_str(),-1,&captionFont,PointF(82,528),&muted);
        }
        if(retryName){
            paint.window(510,154,390,230);
            paint.text(retryExact?L"Name the exact session":L"Name the field bookmark",-1,&label,PointF(531,174),&ink);
            paint.selection(522,218,365,40);
            const auto name=wide(*retryName)+(retryNameSelected?L"":L"_");
            paint.text(name.c_str(),-1,&captionFont,PointF(534,231),&accent);
            paint.text(L"Letters, digits, spaces, hyphens, underscores",-1,&captionFont,PointF(531,276),&muted);
            paint.selection(522,310,365,42);
            paint.text(L"Save   /   Enter",-1,&captionFont,PointF(542,324),&accent);
            paint.text(L"Esc cancels",-1,&captionFont,PointF(531,360),&muted);
        }else{
            paint.window(510,frontRowTop()-10,390,front.rows()*frontRowStep()+20);
            const wchar_t* actions[]{L"Bookmark Field Reload",L"Bookmark Exact Session",L"Open Selected Bookmark",L"Back"};
            for(int i=0;i<front.rows();++i){
                const int y=frontRowTop()+i*frontRowStep();
                if(i==front.row)paint.selection(520,y,370,frontRowStep()-6);
                paint.text(actions[i],-1,&captionFont,PointF(544,float(y+19)),i==front.row?&accent:&ink);
            }
        }
        if(!frontNotice.empty())paint.text(wideSaveLabel(frontNotice).c_str(),-1,&captionFont,
            RectF(532,retryName?404.f:float(frontRowsBottom()+18),344,85),nullptr,&accent);
        return;
    }
    if(front.page==FrontPage::stopHistory){
        paint.window(60,132,430,345);
        paint.text(L"Stop History",-1,&label,PointF(82,153),&ink);
        if(stopHistory.empty())paint.text(L"No completed stop bundles.",-1,&captionFont,PointF(82,201),&muted);
        else{
            const auto& item=stopHistory.at(selectedStop);
            const auto summary=std::string(item.pinned?"Pinned":"Recent")+"   #"+std::to_string(item.sequence)+"   Map "+std::to_string(item.map)+"   Frame "+std::to_string(item.frame);
            paint.text(wide(summary).c_str(),-1,&captionFont,PointF(82,199),&ink);
            const wchar_t* kind=item.prefix==DebugStopBundle::Prefix::native?L"Exact native resume":
                item.prefix==DebugStopBundle::Prefix::legacy?L"Exact legacy replay":L"Diagnostic only";
            paint.text(kind,-1,&captionFont,PointF(82,225),&accent);
            paint.text(wideSaveLabel(item.reason).c_str(),-1,&captionFont,RectF(82,252,382,143),nullptr,&ink);
            const auto page=L"Left / Right   "+std::to_wstring(selectedStop+1)+L" / "+std::to_wstring(stopHistory.size());
            paint.text(page.c_str(),-1,&captionFont,PointF(82,420),&muted);
        }
        paint.window(510,frontRowTop()-10,390,front.rows()*frontRowStep()+20);
        const wchar_t* actions[]{L"Open Exact Pre-stop State",L"Pin Stop Bundle",L"Copy Diagnostic",L"Latest Map-entry Recovery",L"Back"};
        for(int i=0;i<front.rows();++i){
            const int y=frontRowTop()+i*frontRowStep();
            if(i==front.row)paint.selection(520,y,370,frontRowStep()-6);
            paint.text(actions[i],-1,&captionFont,PointF(544,float(y+19)),i==front.row?&accent:&ink);
        }
        if(!frontNotice.empty())paint.text(wideSaveLabel(frontNotice).c_str(),-1,&captionFont,RectF(532,533,344,76),nullptr,&accent);
        return;
    }
    if(front.page==FrontPage::storyInspector||front.page==FrontPage::battleInspector){
        paint.window(60,98,430,468);
        const auto line=[&](const std::string& text,int y,Brush* brush){
            paint.text(wideSaveLabel(text).c_str(),-1,&captionFont,RectF(82,float(y),395,25),nullptr,brush);
        };
        const bool battle=front.page==FrontPage::battleInspector;
        paint.text(battle?L"Battle Inspector":L"Story Inspector",-1,&label,PointF(82,118),&ink);
        line(battle?battleInspection.location:storyInspection.location,155,&muted);
        line(battle?battleInspection.wait:storyInspection.wait,182,&accent);
        if(battle&&!battleInspection.queue.empty())line("Pending: "+battleInspection.queue,210,&muted);
        if(!battle&&!storyInspection.recent.empty())line("Last: "+storyInspection.recent,210,&muted);
        line(battle?(showBattleRecent?"Observed action and resource changes":"Combatants"):
            "Nearby exits and interactions",245,&ink);
        const auto page=battle?battleInspectionPage:storyInspectionPage;
        const auto count=battle?(showBattleRecent?battleRecent.size():battleInspection.roster.size()):storyInspection.nearby.size();
        const auto first=page*inspectorRowsPerPage;
        const auto last=std::min(first+inspectorRowsPerPage,count);
        if(last==first)line(battle?"No entries yet.":"No visible local triggers within 16 tiles.",276,&muted);
        for(auto i=first;i<last;++i)line(battle?(showBattleRecent?battleRecent[battleRecent.size()-1-i]:battleInspection.roster[i]):
            debugStoryTriggerLabel(storyInspection.nearby[i]),276+int(i-first)*27,&ink);
        if(count>inspectorRowsPerPage)
            line("Left / Right   Page "+std::to_string(page+1)+" / "+
                std::to_string((count+inspectorRowsPerPage-1)/inspectorRowsPerPage),508,&muted);
        line(battle?(revealBattleEnemies?"Enemy details visible.":"Enemy HP, MP and statuses are hidden."):
            "Directions are tile offsets. Story details are hidden.",534,&muted);
        paint.window(510,frontRowTop()-10,390,front.rows()*frontRowStep()+20);
        const wchar_t* storyActions[]{L"Copy Diagnostic",L"Back"};
        const wchar_t* battleActions[]{showBattleRecent?L"Show Combatants":L"Show Recent Actions",
            revealBattleEnemies?L"Hide Enemy Details":L"Reveal Enemy Details",L"Copy Diagnostic",L"Back"};
        for(int i=0;i<front.rows();++i){
            const int y=frontRowTop()+i*frontRowStep();
            if(i==front.row)paint.selection(520,y,370,frontRowStep()-6);
            paint.text(battle?battleActions[i]:storyActions[i],-1,&captionFont,PointF(544,float(y+19)),i==front.row?&accent:&ink);
        }
        if(!frontNotice.empty())paint.text(wideSaveLabel(frontNotice).c_str(),-1,&captionFont,RectF(532,float(frontRowsBottom()+18),344,68),nullptr,&accent);
        return;
    }
    if(front.page==FrontPage::debugScenario){
        paint.window(60,96,430,284);
        paint.text(L"Debug Scenario",-1,&label,PointF(82,116),&ink);
        paint.text(L"Creates a copy of the current field.",-1,&captionFont,PointF(82,160),&ink);
        paint.text(L"Left / Right adjusts a value.",-1,&captionFont,PointF(82,188),&muted);
        paint.text(L"Enter lets you type a number.",-1,&captionFont,PointF(82,212),&muted);
        paint.text(L"Member ID -1 clears the selected slot.",-1,&captionFont,PointF(82,244),&muted);
        paint.text(L"F4 offers Return to Previous Game.",-1,&captionFont,PointF(82,268),&muted);
        if(!frontNotice.empty())paint.text(wideSaveLabel(frontNotice).c_str(),-1,&captionFont,RectF(82,307,384,56),nullptr,&accent);
        paint.window(510,96,390,front.rows()*frontRowStep()+20);
        for(int i=0;i<front.rows();++i){
            const int y=frontRowTop()+i*frontRowStep();
            const bool selected=i==front.row;
            if(selected)paint.selection(520,y,370,frontRowStep()-3);
            const auto* caption=i<int(debugFields.size())?debugFields[i].label:i==int(debugFields.size())?L"Start Scenario":L"Back";
            paint.text(caption,-1,&captionFont,PointF(540,float(y+5)),selected?&accent:&ink);
            if(i<int(debugFields.size())){
                const auto& field=debugFields[i];
                const int n=debugScenario.*field.value;
                constexpr std::array<const wchar_t*,4> directions{L"Up",L"Down",L"Left",L"Right"};
                const std::wstring value=selected&&debugNumber?wide(*debugNumber)+L"_":
                    field.value==&DebugScenario::direction?directions.at(n):
                    field.defaultLabel&&n==field.minimum?field.defaultLabel:
                    field.maximum==1&&field.minimum==0&&field.defaultLabel?L"Yes":std::to_wstring(n);
                paint.text(value.c_str(),-1,&captionFont,PointF(798,float(y+5)),selected?&accent:&muted);
            }
        }
        return;
    }
    if(front.page==FrontPage::debug){
        paint.window(60,170,429,284);
        paint.text(L"Debug Tools",-1,&label,PointF(82,190),&ink);
        if(story){
            const auto location=L"Map "+std::to_wstring(story->mapId)+L"   Frame "+std::to_wstring(story->frame);
            paint.text(location.c_str(),-1,&captionFont,PointF(82,232),&ink);
            if(story->actors){
                const auto& player=story->actors->at(0);
                const auto position=L"Tile "+std::to_wstring(player[FieldActor::x])+L", "+std::to_wstring(player[FieldActor::y])+
                    L"   Layer "+std::to_wstring(player[FieldActor::layer]);
                paint.text(position.c_str(),-1,&captionFont,PointF(82,256),&ink);
            }
            const auto rng=L"Random draws "+std::to_wstring(story->randomDraws);
            paint.text(rng.c_str(),-1,&captionFont,PointF(82,280),&ink);
            if(story->loop&&!story->loop->trace().empty()){
                const auto& at=story->loop->trace().back();
                const auto event=L"Last event "+std::to_wstring(at.event)+L"   Block "+std::to_wstring(at.block);
                paint.text(event.c_str(),-1,&captionFont,PointF(82,304),&ink);
            }
            const auto why=stopped.empty()?nativeSaveBlocker(*story):stopped;
            if(!why.empty())paint.text(wideSaveLabel(why).c_str(),-1,&captionFont,RectF(82,334,388,98),nullptr,&muted);
        }else paint.text(L"Load a game to inspect the field.",-1,&captionFont,PointF(82,232),&muted);
        const auto rows=menuLabels();
        paint.window(510,frontRowTop()-10,390,int(rows.size())*frontRowStep()+20);
        for(int i=0;i<int(rows.size());++i){
            const auto y=frontRowTop()+i*frontRowStep();
            if(i==front.row)paint.selection(520,y,370,frontRowStep()-6);
            paint.text(rows[i].c_str(),-1,&captionFont,PointF(544,float(y+12)),i==front.row?&accent:&ink);
        }
        if(!frontNotice.empty())paint.text(wideSaveLabel(frontNotice).c_str(),-1,&captionFont,RectF(82,479,405,94),nullptr,&accent);
        return;
    }
    const auto logoPath=root/"TitleLogo.png";
    if(loadedLogo!=logoPath){loadedLogo=logoPath;titleLogo=std::make_unique<Image>(logoPath.c_str());}
    if(titleLogo&&titleLogo->GetWidth()&&titleLogo->GetHeight()) {
        const float scale=std::min(378.f/titleLogo->GetWidth(),240.f/titleLogo->GetHeight());
        const float width=titleLogo->GetWidth()*scale,height=titleLogo->GetHeight()*scale;
        g.DrawImage(titleLogo.get(),RectF(float(placement.x(237))-width/2,float(placement.y(293))-height/2,width,height));
    }else paint.text(L"FFSeraph",-1,&logo,PointF(160,280),&ink);
    const bool displayPage=front.page==FrontPage::display,optionsPage=front.page==FrontPage::options;
    const bool gameplayPage=front.page==FrontPage::gameplay;
    const wchar_t* title=front.page==FrontPage::title?L"Welcome":front.page==FrontPage::pause?L"Game paused":displayPage?L"Display":gameplayPage?L"Gameplay":L"Options";
    paint.text(title,-1,&label,PointF(540,displayPage?48.0f:128.0f),&ink);
    const auto rows=menuLabels();Font compact(pixelFamily.get(),pixelEm(g,14),FontStyleRegular,UnitPixel);
    constexpr int footerStep=20,footerGap=6;
    const int optionsFooter=optionsPage?footerGap+3*footerStep:0;
    paint.window(510,frontRowTop()-10,390,frontRowsBottom()-frontRowTop()+20+optionsFooter);
    for(int i=0;i<int(rows.size());++i){const int y=frontRowTop()+i*frontRowStep();if(i==front.row)paint.selection(520,y,370,frontRowStep()-(displayPage?3:6));
        paint.text(rows[i].c_str(),-1,displayPage?&compact:&label,PointF(544,float(y+(displayPage?3:6))),i==front.row?&accent:&ink);
    }
    if(displayPage) {
        paint.text(gameplayPromptText("{horizontal}: change    {confirm}: next    {cancel}: back").c_str(),-1,&captionFont,PointF(540,562),&muted);
        paint.text(display.saveError.empty()?L"Applies immediately; not part of saves or replays.":L"Display preferences could not be saved.",-1,&captionFont,PointF(540,582),&muted);
    }
    if(gameplayPage) {
        paint.text(gameplayPromptText("{horizontal}: change    {confirm}: next    {cancel}: back").c_str(),-1,&captionFont,PointF(540,float(frontRowsBottom()+footerGap)),&muted);
        paint.text(settingsError.empty()?wide(gameplayMenuHint(front.row)).c_str():L"Gameplay options could not be saved.",-1,&captionFont,PointF(540,float(frontRowsBottom()+footerGap+20)),&muted);
    }
    if(optionsPage) {
        const float y=float(frontRowsBottom()+footerGap);
        paint.text(L"Left / Right to change the selected option",-1,&captionFont,PointF(540,y),&muted);
        paint.text(L"Original music fills any missing Chiptune tracks.",-1,&captionFont,PointF(540,y+footerStep),&muted);
        paint.text(settingsError.empty()?L"Preferences save automatically.":L"Preferences could not be saved.",-1,&captionFont,PointF(540,y+2*footerStep),&muted);
    }
    if(!frontNotice.empty())paint.text(wide(frontNotice).c_str(),-1,&subtitle,RectF(84,579,800,70),nullptr,&accent);
    else if(story)paint.text((L"Current game: Map "+std::to_wstring(story->mapId)).c_str(),-1,&subtitle,PointF(84,579),&muted);
    paint.text((menuPrompts()+L"    Click to enable mouse").c_str(),-1,&captionFont,PointF(84,682),&muted);
}
void menuKey(HWND window,WPARAM key) {
    if(front.page==FrontPage::partyConfig){
        if(key=='Q'||key=='E'||key==VK_ESCAPE||key==VK_BACK)switchPartyConfig(false);
        else if(key==VK_UP)front.move(-1);
        else if(key==VK_DOWN)front.move(1);
        else if(key==VK_RETURN||key==VK_SPACE||((key==VK_LEFT||key==VK_RIGHT)&&front.row==0))activateMenu(window);
        return;
    }
    if(front.page==FrontPage::controls){controlsKey(unsigned(key));return;}
    if(front.page==FrontPage::windowColors){windowColorsKey(unsigned(key));return;}
    if(front.page==FrontPage::checkpointCompare){
        if(key==VK_BACK){returnFromMenu();return;}
        if(key==VK_F3)return;
        if(key==VK_LEFT||key==VK_RIGHT){
            const bool next=key==VK_RIGHT;
            if(front.row<2&&!compareSources.empty()){
                auto& source=compareSelection[front.row];
                source=(source+(next?1:compareSources.size()-1))%compareSources.size();
                compareResult.reset();comparePage=0;frontNotice.clear();
            }else if(compareResult){
                if(!next&&comparePage)--comparePage;
                if(next&&(comparePage+1)*compareRowsPerPage<compareResult->size())++comparePage;
            }
            return;
        }
    }
    if(front.page==FrontPage::retryBookmarks){
        if(retryName){
            if(key==VK_RETURN)activateMenu(window);
            else if(key==VK_ESCAPE){retryName.reset();frontNotice.clear();}
            return;
        }
        if(key==VK_LEFT||key==VK_RIGHT){
            if(key==VK_LEFT&&retrySelection)--retrySelection;
            if(key==VK_RIGHT&&retrySelection+1<retryBookmarks.size())++retrySelection;
            confirmRetryLoad=false;frontNotice.clear();return;
        }
        if(key==VK_UP||key==VK_DOWN){confirmRetryLoad=false;frontNotice.clear();}
        if(key==VK_BACK){returnFromMenu();return;}
        if(key==VK_F3)return;
    }
    if(front.page==FrontPage::debugScenario){
        if(debugNumber){
            if(key==VK_ESCAPE)debugNumber.reset();
            else if(key==VK_RETURN||key==VK_SPACE){
                const auto& field=debugFields.at(front.row);
                try{
                    const auto n=std::stoll(*debugNumber);
                    if(n<field.minimum||n>field.maximum)throw std::out_of_range("scenario value");
                    debugScenario.*field.value=int(n);debugNumber.reset();frontNotice.clear();
                }catch(const std::exception&){
                    frontNotice="Enter a value from "+std::to_string(field.minimum)+" through "+std::to_string(field.maximum)+".";
                }
            }
        }else if(key==VK_ESCAPE||key==VK_BACK)returnFromMenu();
        else if(key==VK_UP||key==VK_DOWN)front.move(key==VK_UP?-1:1);
        else if(key==VK_RETURN||key==VK_SPACE)activateMenu(window);
        else if((key==VK_LEFT||key==VK_RIGHT)&&front.row<int(debugFields.size())){
            const auto& field=debugFields[front.row];
            auto& n=debugScenario.*field.value;
            if(key==VK_LEFT&&n>field.minimum)--n;
            if(key==VK_RIGHT&&n<field.maximum)++n;
        }
        return;
    }
    if(key==VK_ESCAPE){returnFromMenu();return;}
    if(front.page==FrontPage::loading)return;
    if(front.page==FrontPage::storyInspector||front.page==FrontPage::battleInspector){
        const bool battle=front.page==FrontPage::battleInspector;
        auto& page=battle?battleInspectionPage:storyInspectionPage;
        const auto count=battle?(showBattleRecent?battleRecent.size():battleInspection.roster.size()):storyInspection.nearby.size();
        if(key==VK_LEFT&&page)--page;
        if(key==VK_RIGHT&&(page+1)*inspectorRowsPerPage<count)++page;
    }
    if(front.page==FrontPage::stopHistory){
        if(key==VK_LEFT||key==VK_RIGHT){
            if(key==VK_LEFT&&selectedStop)--selectedStop;
            if(key==VK_RIGHT&&selectedStop+1<stopHistory.size())++selectedStop;
            confirmStopLoad=false;frontNotice.clear();return;
        }
        if(key==VK_UP||key==VK_DOWN){confirmStopLoad=false;frontNotice.clear();}
    }
    if(front.page==FrontPage::debug||front.page==FrontPage::storyInspector||front.page==FrontPage::stopHistory||front.page==FrontPage::battleInspector){
        if(key==VK_BACK){returnFromMenu();return;}
        if(key==VK_F3)return;
    }
    if(key==VK_F3 && front.page!=FrontPage::options && front.page!=FrontPage::display && front.page!=FrontPage::overwrite){openMenu(FrontPage::options);return;}
    if(key==VK_UP)front.move(-1);else if(key==VK_DOWN)front.move(1);
    else if(key==VK_RETURN || key==VK_SPACE)activateMenu(window);
    else if(front.slotList()) {
        if(key==VK_LEFT || key==VK_PRIOR || key=='Q')front.moveSavePage(-1,savePageSize());
        else if(key==VK_RIGHT || key==VK_NEXT || key=='E')front.moveSavePage(1,savePageSize());
        else if(key==VK_HOME)front.row=0;
        else if(key==VK_END)front.row=front.rows()-1;
    }
    else if(front.page==FrontPage::display) {
        if(key==VK_LEFT||key==VK_RIGHT)displayAdjust(window,front.row,key==VK_LEFT?-1:1);
        else if(key==VK_BACK)returnFromMenu();
    }
    else if(front.page==FrontPage::gameplay) {
        if((key==VK_LEFT||key==VK_RIGHT)&&adjustGameplayMenu(gameplayOptions,front.row,key==VK_LEFT?-1:1))saveGameplayOptions();
        else if(key==VK_BACK)returnFromMenu();
    }
    else if(front.page==FrontPage::options) {
        if(key==VK_F3){returnFromMenu();return;}
        if((key==VK_LEFT || key==VK_RIGHT) && front.row<3) {
            if(front.row==1){audioVolume=std::clamp(audioVolume+(key==VK_LEFT?-10:10),0,100);if(audio)audio->setVolume(audioVolume);saveAudioOptions();}
            else activateMenu(window);
        }else if(key=='M'){audioMuted=!audioMuted;if(audio)audio->setMuted(audioMuted);saveAudioOptions();}
        else if(key==VK_ADD || key==VK_OEM_PLUS || key==VK_SUBTRACT || key==VK_OEM_MINUS) {
            audioVolume=std::clamp(audioVolume+((key==VK_ADD || key==VK_OEM_PLUS)?10:-10),0,100);if(audio)audio->setVolume(audioVolume);saveAudioOptions();
        }
    }
}
enum class SharedPadHold {none,dash,cancel};
SharedPadHold sharedPadHold=SharedPadHold::none;
void useKeyboardOrController(bool controller);
void handleController(HWND window,unsigned buttons) {
    if(buttons)useKeyboardOrController(true);
    capturedPadHeld&=buttons;
    buttons&=~capturedPadHeld;
    const unsigned edge=buttons&~priorPad;
    priorPad=buttons;
    if(front.page==FrontPage::controls&&capturingBinding) {
        controllerChords={};
        sharedPadHold=SharedPadHold::none;
        if(bindController&&bindingRow>=gameplayControlCount) {
            if(waitForPadRelease)waitForPadRelease=buttons!=0;
            else if(buttons){
                const unsigned held=buttons&supportedPadButtons;
                if(!twoPadButtons(capturedChord)||!onePadButton(held))capturedChord=held;
            }
            else if(capturedChord){
                if(controls.bind(bindingRow,capturedChord,true)){capturingBinding=false;saveControls();}
                else frontNotice="Hold exactly two supported buttons together.";
                capturedChord=0;
            }
        }else if(bindController&&onePadButton(edge&supportedPadButtons)){
            if(controls.bind(bindingRow,edge&supportedPadButtons,true)){
                capturingBinding=false;capturedPadHeld=buttons;saveControls();
            }
            else frontNotice="That button conflicts with a field control.";
        }
        padKeys.fill(false);return;
    }
    const bool game=front.playing()&&!audioOptionsOpen;
    const auto sampled=controllerChords.sample(buttons,controls);
    if(!(buttons&controls.pad[confirmControl]))suppressPadConfirm=false;
    const bool freeField=fieldDashAvailable();
    const bool shop=game&&story&&story->fieldShopOpen();
    const unsigned sharedButton=controls.pad[cancelControl]==controls.pad[dashControl]?controls.pad[dashControl]:0;
    if(!(sampled.held&sharedButton))sharedPadHold=SharedPadHold::none;
    if(sampled.pressed&sharedButton)sharedPadHold=freeField?SharedPadHold::dash:SharedPadHold::cancel;
    const auto enabled=[&](int action){
        if(action==dashControl&&sharedButton)return freeField&&sharedPadHold==SharedPadHold::dash;
        if(action==cancelControl&&sharedButton)return !freeField&&sharedPadHold==SharedPadHold::cancel;
        if(action==sortControl&&controls.pad[sortControl]==controls.pad[shopModeControl])return !shop;
        return true;
    };
    padKeys.fill(false);
    if(game)for(int i=0;i<gameplayControlCount;++i)
        if(i!=partyMenuControl&&i!=cancelControl&&i!=shopModeControl&&!(i==confirmControl&&suppressPadConfirm))
            padKeys[controlActions[i].key]=enabled(i)&&bool(sampled.held&controls.pad[i]);
    for(int i=gameplayControlCount;i<controlCount;++i)if(sampled.shortcuts[i]){
        SendMessageW(window,WM_KEYDOWN,controlActions[i].key,logicalControllerInput);
        return;
    }
    for(int i=0;i<gameplayControlCount;++i)if(i!=dashControl&&!(i==confirmControl&&suppressPadConfirm)&&enabled(i)&&(sampled.pressed&controls.pad[i])) {
        const auto key=controlActions[i].key;
        // Continuous gameplay held directions and context actions use the
        // next simulation tick. Modal navigation and host actions need edges.
        if(!game||desktopWorldMap||battleQuickRow>=0||fieldConfirmChoice||key==VK_ESCAPE||key==VK_RETURN||key==VK_BACK||key=='M'||key=='P'||key==VK_TAB||key==VK_F2||((key=='Q'||key=='E')&&fieldConfigActive()))
            SendMessageW(window,WM_KEYDOWN,key,logicalControllerInput);
        if(!game||!front.playing())break;
    }
}
void pollController(HWND window) {
    if(!controls.controller||GetForegroundWindow()!=window){padKeys.fill(false);priorPad=0;controllerChords={};sharedPadHold=SharedPadHold::none;return;}
    handleController(window,controllerButtons());
}
// ---- Presentation (docs/PRESENTATION.md) ----------------------------------
// Rendering reads the live owners only. Presentation settings are never part
// of the journal, saves or replay fingerprints.
// Owns GDI+ objects: wmain resets it before GdiplusShutdown (a static destructor after shutdown crashed every frontend test).
GameLayers::Cache presentationCache;
PresentationFrame presentationFrame; // reused physical frame (no per-frame reallocation at a fixed size)
bool presentationSceneOnly=false; // presentation matrix: scene layer only
std::optional<PresentationLayout> lastLayout; // last painted layout: input mapping and status
bool lastLayoutBattle=false;
bool classicBattleUi(){return display.presentation.mode==PresentationMode::adaptive&&display.presentation.classicBattleLayout;}
std::optional<std::array<double,2>> gameUiPoint(int px,int py,UiFamily family=UiFamily::panel,UiAnchor anchor=UiAnchor::center) {
    if(lastLayout){const auto d=(family==UiFamily::panel?lastLayout->panel:lastLayout->overlay).toDesign(px,py,anchor);return std::array<double,2>{d[0],d[1]};}
    if(!originalUiTransform)return std::nullopt;
    const auto& m=*originalUiTransform;const double det=double(m[0])*m[3]-double(m[1])*m[2];if(det==0)return std::nullopt;
    const double x=px-m[4],y=py-m[5];
    return std::array<double,2>{(x*m[3]-y*m[2])/det,(y*m[0]-x*m[1])/det};
}
int lastCroppedCombatants=0;
bool fieldExpansionAllowed() {
    return story->battleGame.current==3 && !story->battleOpeningStage && !story->fieldSceneReleased && !story->fieldShopOpen();
}
// Read-only combatant boxes (scene pixels) for the crop hint and the optional
// visibility-safe pan. Same position source as the ailment overlay.
std::vector<std::pair<unsigned,SceneBox>> battleSlotBoxes();
std::vector<SceneBox> battleCombatantBoxes() {
    std::vector<SceneBox> boxes;for(const auto& [slot,box]:battleSlotBoxes())boxes.push_back(box);
    return boxes;
}
// Drawn combatant boxes in battle scene coordinates, with their actor slots.
std::vector<std::pair<unsigned,SceneBox>> battleSlotBoxes() {
    std::vector<std::pair<unsigned,SceneBox>> boxes;if(!story || !story->scene.effects)return boxes;
    const bool back=(story->battle.view().u32(0x7de8)&4U)!=0;
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=story->battle.actor(slot);const auto handle=a.u64(0x648);
        if(!a.u8(0)||(a.u8(0xb4)&0xc0)||!handle||handle>story->scene.effects->objects.size())continue;
        const auto& model=story->battleModels[slot];if(!model.visible)continue;
        const auto& object=story->scene.effects->objects[std::size_t(handle-1)];
        float x=model.presentation.valid?model.presentation.position[0]:object.x;const float y=model.presentation.valid?model.presentation.position[1]:object.y;
        if(back)x=490-x;
        const float w=std::max(8.0f,model.box[0]),h=std::max(8.0f,model.box[1]);
        boxes.emplace_back(slot,SceneBox{x-w/2,y-h,x+w/2,y});
    }
    return boxes;
}
UiAnchor anchorFor(const std::array<int,4>& r) {
    const int cx=r[0]+r[2]/2,cy=r[1]+r[3]/2;
    const bool right=cx>=presentationNativeWidth/2,bottom=cy>=presentationNativeHeight/2;
    return bottom?(right?UiAnchor::bottomRight:UiAnchor::bottomLeft):(right?UiAnchor::topRight:UiAnchor::topLeft);
}
std::optional<std::pair<int,int>> battleRowAt(int px,int py);
std::optional<unsigned> drawnBattleList();
bool battleInventoryPage(){
    const auto v=story->battle.view();
    return !v.u8(0x7c4c)&&v.i32(0x6e18)>=2&&v.i32(0x6e18)<=5;
}
UiAnchor battleHeadingAnchor(){return battleInventoryPage()?UiAnchor::top:UiAnchor::topRight;}
UiAnchor battleListAnchor(const std::array<int,4>& rect){return battleInventoryPage()?UiAnchor::top:anchorFor(rect);}
std::wstring targetButtonLabel(unsigned index,const BattleMenuButton& b) {
    if(b.image==0xa1){const auto& r=story->battleControls.rows.at(index);
        const bool all=r.cursor>=0&&r.cursor<int(r.values.size())&&r.values[std::size_t(r.cursor)]<0;return all?L"One":L"All";}
    return b.id==-5||b.id==-4?L"Enemies":L"Allies";
}
// The battle list drawGameUi shows: 0 commands, depth+1 spells/items, depth+3 targets, 5 equipment.
std::optional<unsigned> drawnBattleList() {
    if(!story||story->battleGame.current!=4||!battleArt||!battleArtAssets.has_value()||!story->battleMenuPointable())return {};
    const auto v=story->battle.view();if(v.u8(0x7d78))return {};
    const auto actor=battleActorSlot(v.u64(0x6e20));if(!actor)return {};
    const int depth=story->battle.actor(unsigned(*actor)).i32(0x478);
    if(v.u8(0x7c4c))return depth>=0&&depth<3?std::optional<unsigned>(unsigned(depth+3)):std::nullopt;
    if(v.i32(0x6e18)==4||v.i32(0x6e18)==5)return 5U;
    if(v.i32(0x6e18)==2||v.i32(0x6e18)==3)return depth>=0&&depth<4?std::optional<unsigned>(unsigned(depth+1)):std::nullopt;
    return 0U;
}
// Pointer hit on the drawn battle list (the rects drawGameUi uses): {list, row}; list 6 = a hand box.
std::optional<std::pair<int,int>> battleRowAt(int px,int py) {
    const auto index=drawnBattleList();if(!index)return {};
    if(*index==5&&battleInventoryPage()) if(const auto p=gameUiPoint(px,py,UiFamily::overlay,UiAnchor::top)) {
        for(int hand=0;hand<2;++hand){const double x=hand*294+2;if((*p)[0]>=x&&(*p)[0]<x+294&&(*p)[1]>=56&&(*p)[1]<95)return std::make_pair(6,hand);}
    }
    if(story->battle.view().u8(0x7c4c)) {
        for(const auto& button:story->battleControls.targetButtons.at(*index)) {
            if(!button)continue;const auto& r=button->rect;
            if(const auto p=gameUiPoint(px,py,UiFamily::overlay,anchorFor(r)))
                if((*p)[0]>=r[0]&&(*p)[0]<r[0]+r[2]&&(*p)[1]>=r[1]&&(*p)[1]<r[1]+r[3])return std::make_pair(8,button->id+8);
        }
    }
    const auto& rows=story->battleControls.rows.at(*index);const auto* list=story->battleScene.subLists.at(*index).get();
    if(!list||list->buttons.empty())return {};
    if(*index==0&&classicBattleUi()){
        const auto p=gameUiPoint(px,py,UiFamily::overlay,UiAnchor::bottom);
        if(!p||(*p)[0]<classicCommandPanel.x||(*p)[0]>=classicCommandPanel.right()||
            (*p)[1]<classicCommandTop||(*p)[1]>=classicCommandTop+classicCommandRows*classicCommandRowHeight)return {};
        const int row=firstClassicCommand(rows)+int((*p)[1]-classicCommandTop)/classicCommandRowHeight;
        if(row<int(list->buttons.size())&&row<int(rows.values.size())&&!list->buttons[row]->text.empty())return std::make_pair(0,row);
        return {};
    }
    const auto p=gameUiPoint(px,py,UiFamily::overlay,battleListAnchor(list->rect));if(!p)return {};
    const double x=(*p)[0],y=(*p)[1];const auto& r=list->rect;
    if(x<r[0]+4||x>=r[0]+r[2]-4||y<r[1]+4||y>=r[1]+r[3]-4)return {};
    for(unsigned i=0;i<list->buttons.size()&&i<rows.values.size();++i) {
        const auto& b=*list->buttons[i];if(!b.visible||b.text.empty())continue;
        const double top=b.rect[1]+int(list->scroll[1]);
        if(x>=b.rect[0]&&x<b.rect[0]+b.rect[2]&&y>=top&&y<top+b.rect[3])return std::make_pair(int(*index),int(i));
    }
    return {};
}
// A combatant under the pointer while the target cursor is open: {7, slot}, nearest centre wins.
std::optional<std::pair<int,int>> battleSpriteAt(int px,int py) {
    if(!drawnBattleList()||!story->battle.view().u8(0x7c4c))return {};
    std::array<double,2> at{};
    if(lastLayout&&lastLayoutBattle)at=lastLayout->battle.toScene(px,py);
    else if(!lastLayout&&originalUiTransform){const auto p=gameUiPoint(px,py);if(!p)return {};at=*p;}
    else return {};
    std::optional<std::pair<int,int>> best;double bestDistance=0;
    for(const auto& [slot,box]:battleSlotBoxes()) {
        if(at[0]<box.left||at[0]>=box.right||at[1]<box.top||at[1]>=box.bottom)continue;
        const double dx=at[0]-(box.left+box.right)/2,dy=at[1]-(box.top+box.bottom)/2,d=dx*dx+dy*dy;
        if(!best||d<bestDistance){best=std::make_pair(7,int(slot));bestDistance=d;}
    }
    return best;
}
std::optional<std::pair<int,int>> lastBattleHover;
bool gameMouseReady(){return front.playing()&&story&&scene&&!paused&&!gameplayPaused&&!desktopWorldMap&&!audioOptionsOpen&&stopped.empty();}
bool gamePointerReady(){return gameMouseReady()&&!fieldConfirmChoice&&battleQuickRow<0;}
void backFromGameplay();
constexpr int battleBackButtonId=2;
bool battleBackAt(int px,int py){
    const auto list=drawnBattleList();
    if(!list||!*list)return false;
    const auto& heading=story->battleControls.headings.at(*list);
    if(!heading||heading->id!=battleBackButtonId)return false;
    const auto& r=heading->rect;
    const auto p=gameUiPoint(px,py,UiFamily::overlay,battleHeadingAnchor());
    return p&&(*p)[0]>=r[0]&&(*p)[0]<r[0]+r[2]&&(*p)[1]>=r[1]&&(*p)[1]<r[1]+r[3];
}
void sendBattlePointer(int list,int row,bool pick) {
    StoryInput a;a.kind=StoryInput::Kind::battlePointer;a.amount=(list<<16)|(row<<1)|int(pick);recordedInput(a);
}
// Hover highlights a row (recorded once per row change); a click picks it. True when over a row.
bool pointBattle(int px,int py,bool pick) {
    if(!gamePointerReady())return false;
    if(battleBackAt(px,py)){
        lastBattleHover.reset();
        if(pick)backFromGameplay();
        return true;
    }
    auto hit=battleRowAt(px,py);if(!hit)hit=battleSpriteAt(px,py);
    if(!hit){lastBattleHover.reset();return false;}
    if(!pick) {
        if(lastBattleHover==hit)return true;
        lastBattleHover=hit;
        if(hit->first==6||hit->first==8)return true; // Buttons act on the click only.
        if(hit->first<6&&story->battleControls.rows.at(unsigned(hit->first)).cursor==hit->second)return true;
    }
    sendBattlePointer(hit->first,hit->second,pick);return true;
}
// The wheel steps the drawn battle list's highlight like Up/Down, without spending a frame.
bool wheelBattle(int notches) {
    if(!gamePointerReady()||!notches)return false;
    const auto index=drawnBattleList();if(!index)return false;
    const auto& rows=story->battleControls.rows.at(*index);const int n=int(rows.values.size());
    if(!n||rows.cursor<0)return true;
    const int step=std::max(1,rows.columns);
    const int row=std::clamp(rows.cursor-notches*step,0,n-1);
    if(row!=rows.cursor){lastBattleHover.reset();sendBattlePointer(int(*index),row,false);}
    return true;
}
// Field text waiting for a key: a click is the confirm key, as a released tap is on Android.
bool fieldTextWaiting() {
    if(!gameMouseReady()||story->battleGame.current==4)return false;
    if(scene->nameInput.active||scene->helpInput.active||scene->yesNo.active||story->fieldMenu.active()||story->fieldShopOpen()||story->chapterGateVisible()||story->clearSave||story->worldMap)return false;
    return scene->message.active()||scene->sentences.awaitingInput()||story->loop->awaitingKey();
}
// The field HUD script button under the pointer (drawn at its rect, anchored like other overlay UI).
std::optional<int> scriptButtonAt(int px,int py) {
    if(!gameMouseReady()||story->battleGame.current==4||!story->scriptButtonsShown())return {};
    for(const auto& b:*story->scene.scriptButtons) {
        if(!b)continue;const std::array<int,4> r{b->x,b->y,b->width,b->height};
        if(const auto p=gameUiPoint(px,py,UiFamily::overlay,anchorFor(r)))
            if((*p)[0]>=r[0]&&(*p)[0]<r[0]+r[2]&&(*p)[1]>=r[1]&&(*p)[1]<r[1]+r[3])return b->id;
    }
    return {};
}
void pressScriptButton(int id){StoryInput a;a.kind=StoryInput::Kind::scriptButton;a.amount=id;recordedInput(a);}
void selectScriptButton(int id){
    pressScriptButton(id);
    heldKeys.fill(false);padKeys.fill(false);
    advance(false,false,true);
}
void chooseFieldConfirm(){
    const auto choice=*fieldConfirmChoice;
    fieldConfirmChoice.reset();
    heldKeys.fill(false);padKeys.fill(false);
    if(story->confirmScriptButton()!=choice.button)return;
    if(choice.row)selectScriptButton(choice.button);
    else advance(true);
}
void vehicleConfirm(){
    const auto button=story->confirmScriptButton();
    if(!button)return;
    heldKeys.fill(false);padKeys.fill(false);
    if(story->fieldInteractionAvailable())fieldConfirmChoice=FieldConfirmChoice{*button};
    else selectScriptButton(*button);
}
// A key pressed for one frame (right-click Back, wheel in the field menu).
void pulseKey(unsigned key){heldKeys[key]=true;advance();heldKeys[key]=false;}
bool fieldBackMenu(){
    return story->fieldMenu.active()||story->fieldShopOpen()||story->worldMap||story->clearSave||
        scene->yesNo.active||scene->helpInput.active||story->chapterGateVisible();
}
void backFromGameplay(){
    heldKeys.fill(false);padKeys.fill(false);
    if(fieldConfirmChoice){fieldConfirmChoice.reset();return;}
    if(battleQuickRow>=0){battleQuickRow=-1;return;}
    if(desktopWorldMap){desktopWorldMap.reset();return;}
    if(battleRunRequested){battleRunRequested=false;advance();return;}
    if(battleQuickAvailable()&&story->battleMenuPointable()&&story->battle.view().i32(0x6e30)>1){
        // Keep one desktop Back edge through the original selection delay.
        // The replay receives the normal cancel bit on the actionable frame.
        const auto menu=story->battle.view();
        battleBack=BattleBackRequest{menu.u64(0x6e20),menu.i32(0x6e18),bool(menu.u8(0x7c4c))};
        advance();return;
    }
    battleBack.reset();
    if(fieldBackMenu()||inBattle())pulseKey(VK_BACK);
    else if(fieldTextWaiting()&&(scene->message.active()||scene->sentences.awaitingInput()))advance(true);
}
FieldMenuPresentation fieldMenuView(std::array<int,2> sprites={}) {
    return story->fieldMenu.presentation(story->scene.partyMembers->ids(),story->battlePersistent,story->memberTables,
        story->scene.money->wallets.at(story->scene.money->side),[](int id){return story->battleSystemMessage(id);},story->banks.inventory.get(),sprites);
}
FieldShopLayout shopLayout(const UiSpace* panel,bool comparison) {
    return fieldShopLayout(panel?panel->band(UiAnchor::center,0,0).width:640,comparison);
}
bool fieldShopMouse(double x,double y,bool click) {
    const auto& shop=*story->fieldShop;
    const auto panel=lastLayout?&lastLayout->panel:nullptr;
    const auto layout=shopLayout(panel,shop.hasEquipmentOffers(story->battlePersistent));
    const auto point=MenuCanvas{{layout.x,0,layout.width,384},menuPanelBounds(panel)}.toSource(x,y);
    x=point[0];y=point[1];
    const bool canSelect=shop.phase==FieldShop::Phase::buy||shop.phase==FieldShop::Phase::sell;
    for(bool sell:{false,true}) {
        const auto r=layout.tab(sell);
        if(x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3]){
            if(click&&canSelect&&sell!=shop.selling())pulseKey('M');
            return true;
        }
    }
    const int target=shop.rowAt(layout,x,y);
    if(target<0)return false;
    const bool selectingQuantity=shop.phase==FieldShop::Phase::buyItem||shop.phase==FieldShop::Phase::buyMagic||
        shop.phase==FieldShop::Phase::sellItem;
    if(!canSelect) {
        if(click&&selectingQuantity&&target==shop.cursor)advance(true);
        return true;
    }
    const int columns=shop.selling()?2:1;
    // Use the same recorded input as the keyboard.
    while(story->fieldShopOpen()&&shop.cursor!=target) {
        const int current=shop.cursor;
        const int rowDelta=target/columns-current/columns;
        // The final row of the two-column Sell grid can have just a left entry.
        if(rowDelta>0&&current+columns>=int(shop.rows.size()))pulseKey(VK_LEFT);
        else pulseKey(rowDelta<0?VK_UP:rowDelta>0?VK_DOWN:target<current?VK_LEFT:VK_RIGHT);
        if(!story->fieldShopOpen())return true;
        advance();
        if(!story->fieldShopOpen()||shop.cursor==current)return true;
    }
    if(click&&story->fieldShopOpen())advance(true);
    return true;
}
// Field menu and shop mouse: the menus are keyboard-driven, so a pointer becomes the arrow
// presses that walk the highlight onto the pointed entry (each a recorded key frame and a
// release frame), and a click on the highlighted entry is Enter. Only inside the window that
// holds the highlight; it stops when a press makes no progress or would turn back.
std::optional<std::tuple<std::array<int,4>,int,int>> fieldHoverMiss;
bool fieldMenuMouse(int px,int py,bool click) {
    const auto open=[]{return gameMouseReady()&&(story->fieldMenu.active()||story->fieldShopOpen());};
    if(!open())return false;
    const auto p=gameUiPoint(px,py);if(!p)return false;
    if(story->fieldShopOpen())return fieldShopMouse((*p)[0],(*p)[1],click);
    const auto point=MenuCanvas{{0,0,640,384},menuPanelBounds(lastLayout?&lastLayout->panel:nullptr)}.toSource((*p)[0],(*p)[1]);
    const double x=point[0],y=point[1];
    if(fieldConfigActive()&&x>=configTabX&&x<configTabX+2*configTabWidth&&y>=configTabY&&y<configTabY+configTabHeight){
        if(click&&x>=configTabX+configTabWidth)switchPartyConfig(true);
        return true;
    }
    const auto inside=[&](const std::array<int,4>& r){return x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];};
    const auto nearest=[&](const FieldMenuPresentation& m) {
        std::array<int,4> best=m.selections.front();double bestDistance=1e18;
        for(const auto& r:m.selections){const double dx=x-std::clamp(x,double(r[0]),double(r[0]+r[2])),dy=y-std::clamp(y,double(r[1]),double(r[1]+r[3]));
            if(dx*dx+dy*dy<bestDistance){bestDistance=dx*dx+dy*dy;best=r;}}
        return best;
    };
    const auto menu=story->fieldMenu.state.view();
    const int mode=menu.i32(0x10),phase=menu.i32(0x40);
    if((mode==3&&phase==5)||(mode==4&&phase==2)){
        const bool magic=mode==4;
        const bool all=magic?menu.i32(0x2b4)!=0:menu.u8(0x2c4)!=0;
        const auto ids=scene->partyMembers->ids();
        for(int slot=0;slot<int(ids.size());++slot){
            if(ids[slot]<0||!inside(fieldTargetCard(magic,slot)))continue;
            // The two-column cards still use native roster-order movement.
            for(int step=0;!all&&menu.i32(0x30)!=slot&&step<int(ids.size());++step){
                pulseKey(slot>menu.i32(0x30)?VK_DOWN:VK_UP);
                if(!open()||menu.i32(0x10)!=mode||menu.i32(0x40)!=phase)return true;
                advance();
            }
            if(click&&(all||menu.i32(0x30)==slot))advance(true);
            return true;
        }
        return false;
    }
    const bool itemList=itemSortScreen();
    if(itemList&&inside(fieldItemsSortRect)){
        if(click){advance(false,true);advance();}
        return true;
    }
    {   // The equipment list still has its own sort shortcut.
        const auto m=fieldMenuView();
        for(const auto& arrow:m.scrollArrows)if(inside(arrow.rect)){
            if(click)pulseKey(arrow.down?VK_DOWN:VK_UP);
            return true;
        }
        if(click)for(const auto& t:m.text)if(t.text.find("{sort}: sort (")!=std::string::npos){
            const int left=(t.flags&7)==4?t.x-(t.width?t.width:300):t.x,width=t.width?t.width:300;
            if(x>=left&&x<left+width&&y>=t.y&&y<t.y+t.height){pulseKey('S');return true;}
        }
    }
    unsigned last=0;
    for(int step=0;step<32&&open();++step) {
        auto m=fieldMenuView();
        if(m.selections.empty())return false;
        if(std::any_of(m.selections.begin(),m.selections.end(),inside)){fieldHoverMiss.reset();if(click)advance(true);return true;}
        const auto s=nearest(m);
        // The window that holds the highlight (the smallest one around its centre) bounds the walk.
        std::optional<std::array<int,4>> frame;const double cx=s[0]+s[2]/2.0,cy=s[1]+s[3]/2.0;
        for(const auto& w:m.windows)if(cx>=w[0]&&cx<w[0]+w[2]&&cy>=w[1]&&cy<w[1]+w[3]&&(!frame||w[2]*w[3]<(*frame)[2]*(*frame)[3]))frame=w;
        if(!frame||(!inside(*frame)&&!(itemList&&story->fieldMenu.itemSortFocus&&y>=32&&y<312&&x>=0&&x<640)))return false;
        const auto miss=std::make_tuple(s,int(x)/16,int(y)/16);
        if(!click&&step==0&&fieldHoverMiss==miss)return true;
        const double dx=x<s[0]?x-s[0]:x>=s[0]+s[2]?x-(s[0]+s[2]):0,dy=y<s[1]?y-s[1]:y>=s[1]+s[3]?y-(s[1]+s[3]):0;
        const unsigned key=dy!=0?(dy<0?VK_UP:VK_DOWN):(dx<0?VK_LEFT:VK_RIGHT);
        const auto opposite=[](unsigned k){return k==VK_UP?VK_DOWN:k==VK_DOWN?VK_UP:k==VK_LEFT?VK_RIGHT:VK_LEFT;};
        if(last&&key==opposite(last)){fieldHoverMiss=miss;return true;}
        pulseKey(key);if(!open())return true;advance();last=key;
        auto after=fieldMenuView();
        if(after.selections.empty()||nearest(after)==s){fieldHoverMiss=miss;return true;}
    }
    return true;
}
// Scene raster (BGRA for GDI+). Battle images include the actor-attached
// ailment sprites, so they follow the battle transform with their actors.
ImagePixels renderGameScene(bool showingBattleArt,FieldRenderArea area,std::vector<SceneBox>* visibleCombatants=nullptr) {
    ImagePixels image;
    if(showingBattleArt){
        auto render=renderBattleStory(*story,*battleArtAssets,
            story->battle.view().i32(0x6de8)==0?BattleRenderMode::sceneVisibility:BattleRenderMode::setupInspection);
        if(visibleCombatants)*visibleCombatants=visibleBattleCombatants(render);
        image=std::move(render.pixels);
    }else image=display.presentation.fieldPerspective?renderFieldPerspective(*story,fieldConstants,area).pixels:renderFieldView(*story,fieldConstants,area).pixels;
    if(showingBattleArt&&!story->battleEnd.completed){
        if(!battleHudAssets)battleHudAssets=prepareBattleHudAssets(root);
        const bool mirrored=(story->battle.view().u32(0x7de8)&4U)!=0;
        for(unsigned slot=0;slot<13;++slot){const auto a=story->battle.actor(slot);const auto& model=story->battleModels[slot];const auto handle=a.u64(0x648);
            if(!a.u8(0)||!handle||handle>story->scene.effects->objects.size())continue;
            const auto& object=story->scene.effects->objects[std::size_t(handle-1)];
            const auto position=model.presentation.valid?std::array<float,2>{model.presentation.position[0],model.presentation.position[1]}:std::array<float,2>{object.x,object.y};
            const auto flip=model.presentation.valid?model.presentation.flip:model.placement.flip;
            if(const auto d=battleBasicAilmentDraw(story->battle,slot,model.visible,position,{0,model.statusOffsetY},flip))
                for(const auto& cmd:battleBasicAilmentSprites(*d,battleHudAssets->statusAnimation,mirrored)){
                    if(cmd.texture<1||cmd.texture>4)throw Unsupported("Basic ailment icon requires its original borrowed system image");
                    drawBattleBasicAilmentSprite(image,artworkPixels(battleHudAssets->images.at(unsigned(cmd.texture-1))),cmd);
                }
        }
    }
    for(std::size_t p=0;p<image.rgba.size();p+=4) std::swap(image.rgba[p],image.rgba[p+2]);
    return image;
}
Gdiplus::Color presentationColor(std::uint32_t rgba){return Gdiplus::Color(BYTE(rgba&255U),BYTE((rgba>>24)&255U),BYTE((rgba>>16)&255U),BYTE((rgba>>8)&255U));}
// Every in-game interface family, in original draw order. Each group is drawn
// in its original 640x384 design coordinates and anchored by `layers`; screen
// effects keep their original position between groups.
void drawGameUi(GameLayers& layers,bool showingBattleArt) {
    const bool classic=showingBattleArt&&classicBattleUi();
    const auto drawIcon=[&](Gdiplus::Graphics& g,int icon,int x,int y){
        if(!battleHudAssets)battleHudAssets=prepareBattleHudAssets(root);
        BattleHudDraw d;d.kind=BattleHudKind::icon;d.value=icon;d.rect={x,y,0,0};auto cmd=battleHudIcon(*battleHudAssets,d);const auto position=cmd.destination;cmd.destination[0]=cmd.destination[1]=0;
        ImagePixels pixels{cmd.source[2],cmd.source[3],std::vector<std::uint8_t>(std::size_t(cmd.source[2])*cmd.source[3]*4)};
        drawBattleRectangle(pixels,artworkPixels(battleHudAssets->images.at(cmd.texture)),cmd);for(std::size_t i=0;i<pixels.rgba.size();i+=4)std::swap(pixels.rgba[i],pixels.rgba[i+2]);
        Gdiplus::Bitmap bitmap(pixels.width,pixels.height,pixels.width*4,PixelFormat32bppARGB,pixels.rgba.data());g.DrawImage(&bitmap,int(position[0]),int(position[1]),pixels.width,pixels.height);
    };
    const auto hud=[&](Gdiplus::Graphics& g,const std::vector<BattleHudDraw>& commands){
        Gdiplus::Font hudFont(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        for(const auto& d:commands){const auto& r=d.rect;
            if(d.kind==BattleHudKind::window){previewWindow(g,r[0],r[1],r[2],r[3]);continue;}
            if(d.kind==BattleHudKind::border){if(d.value==2)previewSelection(g,r[0],r[1],r[2],r[3]);continue;}
            if(d.kind==BattleHudKind::icon){auto cmd=battleHudIcon(*battleHudAssets,d);const auto position=cmd.destination;cmd.destination[0]=cmd.destination[1]=0;
                ImagePixels pixels{cmd.source[2],cmd.source[3],std::vector<std::uint8_t>(std::size_t(cmd.source[2])*cmd.source[3]*4)};
                drawBattleRectangle(pixels,artworkPixels(battleHudAssets->images.at(cmd.texture)),cmd);for(std::size_t i=0;i<pixels.rgba.size();i+=4)std::swap(pixels.rgba[i],pixels.rgba[i+2]);
                Gdiplus::Bitmap bitmap(pixels.width,pixels.height,pixels.width*4,PixelFormat32bppARGB,pixels.rgba.data());g.DrawImage(&bitmap,int(position[0]),int(position[1]),pixels.width,pixels.height);continue;}
            Gdiplus::SolidBrush ink(Gdiplus::Color(d.color&255U,d.color>>24,(d.color>>16)&255U,(d.color>>8)&255U));
            if(d.kind==BattleHudKind::fill){g.FillRectangle(&ink,r[0],r[1],r[2],r[3]);continue;}
            Gdiplus::StringFormat align;align.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);align.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            const bool right=(d.flags&7)==4;align.SetAlignment(right?Gdiplus::StringAlignmentFar:Gdiplus::StringAlignmentNear);
            const int width=d.text=="/"?12:right?48:classic&&r[0]>=319?std::min(80,636-r[0]):
                (r[0]==6?132:((r[0]==180||r[0]==179||r[0]==12||r[0]==11)?100:136));
            g.DrawString(wide(d.text).c_str(),-1,&hudFont,Gdiplus::RectF(float(r[0]-(right?width:0)),float(r[1]),float(width),20),&align,&ink);
        }
    };
    // Full-width original windows (x0, width 640) span the adaptive canvas.
    const auto bandWindow=[&](Gdiplus::Graphics& g,int y,int h){const auto b=layers.band(y,h);previewWindow(g,b.x,b.y,b.width,b.height);};
    if(showingBattleArt && !story->battleEnd.completed && battlePartyHudVisible(story->battle)) {
        if(!battleHudAssets)battleHudAssets=prepareBattleHudAssets(root);
        const bool targets=story->battle.view().u8(0x7c4c)!=0;
        const auto party=battlePartyHud(story->battle,5,battleHudAssets->animation,targets,
            [&](int id){const auto m=story->battlePersistent.members.at(id).view();std::string name;for(unsigned i=0;i<0x30&&m.u8(i);++i)name+=char(m.u8(i));return name;},
            [&](int id){return story->battleSystemMessage(id);},story->battleControls.language,classic);
        // Party status at the bottom-right, enemy names at the bottom-left.
        hud(layers.ui(UiFamily::overlay,UiAnchor::bottomRight),party);
        if(classic||!targets)hud(layers.ui(UiFamily::overlay,UiAnchor::bottomLeft),battleEnemyHud(story->battle,[&](int id){return story->battleControls.enemies.at(id);}));
    }
    if(showingBattleArt && story->battle.view().i32(0x6dfc)==2 && story->battle.view().u8(0x6e0d) &&
        !story->battle.view().u8(0x7d78)) {
        const auto v=story->battle.view();unsigned index=0;
        if(v.u8(0x7c4c)) {
            const auto actor=battleActorSlot(v.u64(0x6e20));
            if(!actor) throw Unsupported("Battle menu drawing lost its actor");
            index=unsigned(story->battle.actor(unsigned(*actor)).i32(0x478)+3);
        }
        if(!v.u8(0x7c4c) && (v.i32(0x6e18)==2 || v.i32(0x6e18)==3)) {
            const auto slot=battleActorSlot(v.u64(0x6e20));if(!slot)throw Unsupported("Item drawing lost its actor");
            index=unsigned(story->battle.actor(unsigned(*slot)).i32(0x478)+1);
        }
        const bool equipment=!v.u8(0x7c4c) && (v.i32(0x6e18)==4 || v.i32(0x6e18)==5);
        if(equipment)index=5;
        const auto& rows=story->battleControls.rows.at(index);const auto& list=*story->battleScene.subLists.at(index);
        if(!list.buttons.empty()) {
            Gdiplus::SolidBrush ink(Gdiplus::Color(255,245,248,255)),disabled(Gdiplus::Color(255,133,154,186)),accent(Gdiplus::Color(255,255,232,169));
            Gdiplus::Font menuFont(pixelFamily.get(),12,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
            Gdiplus::StringFormat middle;middle.SetLineAlignment(Gdiplus::StringAlignmentCenter);middle.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);middle.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::StringFormat centered;centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);centered.SetAlignment(Gdiplus::StringAlignmentCenter);centered.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            if(classic&&index==0){
                auto& g=layers.ui(UiFamily::overlay,UiAnchor::bottom);
                const auto& r=classicCommandPanel;
                previewWindow(g,r.x,r.y,r.width,r.height);
                const auto quick=actionPrompt(shopModeControl)+L" Menu";
                Gdiplus::Font hint(pixelFamily.get(),pixelEm(g,9),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
                Gdiplus::StringFormat right;right.SetAlignment(Gdiplus::StringAlignmentFar);right.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                g.DrawString(wide(rows.heading).c_str(),-1,&menuFont,Gdiplus::RectF(float(r.x+10),float(r.y+4),75,18),&middle,&accent);
                g.DrawString(quick.c_str(),-1,&hint,Gdiplus::RectF(float(r.x+83),float(r.y+4),50,18),&right,&disabled);
                const int start=firstClassicCommand(rows);
                for(int row=0;row<classicCommandRows&&start+row<int(list.buttons.size());++row){
                    const auto& button=*list.buttons[start+row];
                    const int y=classicCommandTop+row*classicCommandRowHeight;
                    if(start+row==rows.cursor)previewSelection(g,r.x+4,y,r.width-12,classicCommandRowHeight);
                    g.DrawString(wide(button.text).c_str(),-1,&menuFont,Gdiplus::RectF(float(r.x+12),float(y),float(r.width-24),float(classicCommandRowHeight)),&middle,button.active?&ink:&disabled);
                }
                previewScroll(g,r.right()-7,classicCommandTop,classicCommandRows*classicCommandRowHeight,int(list.buttons.size())*classicCommandRowHeight,
                    start*classicCommandRowHeight,classicCommandRows*classicCommandRowHeight);
            }else{
            {
                auto& g=layers.ui(UiFamily::overlay,battleHeadingAnchor());
                const auto& heading=story->battleControls.headings.at(index);
                const auto r=heading?heading->rect:std::array<int,4>{500,8,136,40};
                const auto label=heading&&heading->id==battleBackButtonId?wide(rows.heading)+L"   "+actionPrompt(cancelControl):wide(rows.heading);
                previewWindow(g,r[0],r[1],r[2],r[3]);
                g.DrawString(label.c_str(),-1,&menuFont,Gdiplus::RectF(float(r[0]+10),float(r[1]),float(r[2]-20),float(r[3])),&middle,&ink);
            }
            {auto& g=layers.ui(UiFamily::overlay,battleListAnchor(list.rect));
            previewWindow(g,list.rect[0],list.rect[1],list.rect[2],list.rect[3]);
            const auto clip=g.Save();g.SetClip(Gdiplus::Rect(list.rect[0]+4,list.rect[1]+4,list.rect[2]-8,list.rect[3]-8));
            for(unsigned i=0;i<list.buttons.size();++i) {
                const auto& row=*list.buttons[i];if(!row.visible)continue;const int y=row.rect[1]+int(list.scroll[1]);
                if(int(i)==rows.cursor && !row.text.empty())previewSelection(g,row.rect[0]+1,y+1,row.rect[2]-4,row.rect[3]-2);
                const int mode=v.i32(0x6e18);int icon=-1;
                if(!v.u8(0x7c4c)&&row.id>0){
                    if(mode==2)icon=battleSpellListIcon(story->battlePersistent.magic.at(row.id).view().u8(0x10),row.active);
                    if(mode==3||equipment)icon=battleItemListIcon(story->battlePersistent.items.at(row.id).view().u8(0x10),row.active);
                }
                if(icon>=0)drawIcon(g,icon,row.rect[0]+14,y+13);
                const float countSpace=row.count>=0?44.0f:0.0f;const int inset=icon>=0?36:16;
                g.DrawString(wide(row.text).c_str(),-1,&menuFont,Gdiplus::RectF(float(row.rect[0]+inset),float(y),float(row.rect[2]-inset-6)-countSpace,float(row.rect[3])),&middle,row.active?&ink:&disabled);
                if(row.count>=0){Gdiplus::StringFormat right;right.SetLineAlignment(Gdiplus::StringAlignmentCenter);right.SetAlignment(Gdiplus::StringAlignmentFar);g.DrawString(std::to_wstring(row.count).c_str(),-1,&menuFont,Gdiplus::RectF(float(row.rect[0]+row.rect[2]-48),float(y),38,float(row.rect[3])),&right,row.active?&accent:&disabled);}
            }
            g.Restore(clip);
            previewScroll(g,list.rect[0]+list.rect[2]-7,list.rect[1]+7,list.rect[3]-14,int(list.contentSize[1]),-int(list.scroll[1]),list.rect[3]-8);
            if(!v.u8(0x7c4c) && v.i32(0x6e18)==3 && std::none_of(rows.values.begin(),rows.values.end(),[](int id){return id>0;}))
                g.DrawString(L"No usable items.",-1,font.get(),Gdiplus::PointF(18,152),format.get(),&disabled);
            }
            if(v.u8(0x7c4c)&&index>=3&&index<6) {
                // SelectTargetExec's own buttons: side switch (0xa3) and one-or-all (0xa1), at their original rects.
                for(const auto& button:story->battleControls.targetButtons.at(index)) {
                    if(!button)continue;const auto& r=button->rect;auto& g=layers.ui(UiFamily::overlay,anchorFor(r));
                    previewWindow(g,r[0],r[1],r[2],r[3]);
                    g.DrawString(targetButtonLabel(index,*button).c_str(),-1,&menuFont,Gdiplus::RectF(float(r[0]),float(r[1]),float(r[2]),float(r[3])),&centered,&ink);
                }
            }
            // In the compact 16:9 overlay, the bottom anchor moves up by
            // 24 pixels. Keep the footer below the top-anchored list.
            int footerBottom=384;
            if(layers.adaptive()){
                const auto& space=layers.space(0);
                footerBottom+=space.offset(UiAnchor::bottom)[1]-space.offset(UiAnchor::top)[1];
            }
            const int footerTop=std::max(280,footerBottom-104);
            const int hintsY=footerBottom-38;
            const auto inventoryFooter=[&]() -> Gdiplus::Graphics& {
                auto& footer=layers.ui(UiFamily::overlay,UiAnchor::top);
                previewWindow(footer,0,footerTop,640,std::max(1,footerBottom-footerTop));
                return footer;
            };
            if(equipment) {
                const auto a=story->battle.actor(unsigned(*battleActorSlot(v.u64(0x6e20))));const auto m=story->battlePersistent.members.at(a.i32(0x10)).view();
                {auto& g=layers.ui(UiFamily::overlay,UiAnchor::top);
                previewWindow(g,0,8,492,40);g.DrawString(wide(story->battleSystemMessage(0x1b)).c_str(),-1,&menuFont,Gdiplus::RectF(16,8,460,40),&middle,&ink);
                for(int hand=0;hand<2;++hand) {
                    const int x=hand*294,id=a.i32(0x164+4*hand);const bool active=equipmentPartSelectable(story->battlePersistent,m,hand);
                    previewWindow(g,x+2,56,294,39);if(hand==v.i32(0x6e18)-4)previewSelection(g,x+5,59,288,33);
                    const int label=equipmentTakesBothHands(story->battlePersistent,m,hand)?0x49:0x4a+hand;
                    g.DrawString(wide(story->battleSystemMessage(label)).c_str(),-1,&menuFont,Gdiplus::RectF(float(x+10),56,65,39),&middle,active?&ink:&disabled);
                    const int icon=id>0?battleItemListIcon(story->battlePersistent.items.at(id).view().u8(0x10),active):-1;
                    if(icon>=0)drawIcon(g,icon,x+78,68);
                    const int inset=icon>=0?98:78;
                    g.DrawString(id>0?wide(story->battleControls.items.at(id)[0]).c_str():L"Empty",-1,&menuFont,Gdiplus::RectF(float(x+inset),56,float(283-inset),39),&middle,active?&ink:&disabled);
                    if(rows.cursor<0 && hand==v.i32(0x6e18)-4)g.DrawString(L">",-1,&menuFont,Gdiplus::PointF(float(x+2),66),&ink);
                }}
                auto& g=inventoryFooter();
                const int selected=rows.cursor<0?a.i32(0x164+4*(v.i32(0x6e18)-4)):rows.values.at(std::size_t(rows.cursor));
                const auto description=selected>0?wide(story->battleControls.items.at(selected)[1]):selected==0?wide(story->battleSystemMessage(0x71)):L"";
                g.DrawString(description.c_str(),-1,&menuFont,Gdiplus::RectF(14,float(footerTop+10),610,float(std::max(1,hintsY-footerTop-10))),format.get(),&ink);
                g.DrawString(gameplayPromptText(rows.cursor<0?"{horizontal}: hand    {down}: equipment    {cancel}: items":
                    "{up}: hand    {confirm}: equip    {cancel}: items").c_str(),-1,&menuFont,Gdiplus::RectF(14,float(hintsY),610,28),&middle,&disabled);
            }
            if(!v.u8(0x7c4c) && v.i32(0x6e18)==2) {
                const auto a=story->battle.actor(unsigned(*battleActorSlot(v.u64(0x6e20))));
                {auto& g=layers.ui(UiFamily::overlay,UiAnchor::top);
                previewWindow(g,0,8,492,40);g.DrawString(wide(story->battleControls.commands.at(v.i32(0x6e28))[0]).c_str(),-1,&menuFont,Gdiplus::RectF(16,8,460,40),&middle,&ink);}
                auto& g=inventoryFooter();
                const int selected=rows.values.at(std::size_t(rows.cursor));
                if(selected>0){const auto m=story->battlePersistent.magic.at(selected).view();const auto cost=battleMagicCost(story->battlePersistent,a,m);
                    g.DrawString(wide(story->battleControls.spells.at(selected)[1]).c_str(),-1,&menuFont,Gdiplus::RectF(14,float(footerTop+10),600,float(std::max(1,hintsY-footerTop-10))),format.get(),&ink);
                    const auto label=L"MP "+std::to_wstring(cost)+L"   /   "+std::to_wstring(a.i32(0x38))+L" available";
                    g.DrawString(label.c_str(),-1,&menuFont,Gdiplus::RectF(14,float(hintsY),310,28),&middle,&accent);
                }
                g.DrawString(gameplayPromptText("{confirm}: select    {cancel}: commands").c_str(),-1,&menuFont,Gdiplus::RectF(330,float(hintsY),300,28),&middle,&ink);
            }
            if(!v.u8(0x7c4c) && v.i32(0x6e18)==3) {
                {auto& g=layers.ui(UiFamily::overlay,UiAnchor::top);
                previewWindow(g,0,8,492,40);g.DrawString(L"Items",-1,&menuFont,Gdiplus::RectF(16,8,460,40),&middle,&ink);}
                auto& g=inventoryFooter();
                const auto selected=rows.values.at(std::size_t(rows.cursor));
                const auto description=selected>0?wide(story->battleControls.items.at(selected)[1]):selected==-2?L"Change equipment.":L"Choose an item.";
                g.DrawString(description.c_str(),-1,font.get(),Gdiplus::RectF(14,float(footerTop+10),610,float(std::max(1,hintsY-footerTop-10))),format.get(),&ink);
                g.DrawString(gameplayPromptText("{confirm}: select    {cancel}: commands").c_str(),-1,&menuFont,Gdiplus::RectF(14,float(hintsY),610,28),&middle,&ink);
            }
            }
        }
    }
    if(showingBattleArt && !story->battleEnd.completed) if(const auto result=battleVictoryPresentation(story->battle,5,
        [&](int id){return story->battleSystemMessage(id);},[&](unsigned slot){return story->battleResultMemberText(slot);})) {
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        for(const auto& r:result->windows)previewWindow(g,r[0],r[1],r[2],r[3]);
        Gdiplus::Font resultFont(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        for(const auto& t:result->text){Gdiplus::SolidBrush ink(Gdiplus::Color(t.color&255U,t.color>>24,(t.color>>16)&255U,(t.color>>8)&255U));
            Gdiplus::StringFormat align;align.SetAlignment(t.flags==0x14?Gdiplus::StringAlignmentFar:Gdiplus::StringAlignmentNear);align.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(wide(t.text).c_str(),-1,&resultFont,Gdiplus::RectF(float(t.x-(t.flags==0x14?140:0)),float(t.y-10),140,20),&align,&ink);
        }
    }
    if(showingBattleArt && !story->battleEnd.completed) if(const auto text=battleTopMessageText(story->battle)) {
        const int icon=story->battle.view().i32(0x7d74);
        // Original TopMessageDraw: window0,0,640,32 alpha160; white text
        // centered at320,16. Desktop font/raster remains a presentation seam.
        auto& g=layers.ui(UiFamily::overlay,UiAnchor::top);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,255,255));
        bandWindow(g,0,32);Gdiplus::StringFormat centered;
        centered.SetAlignment(Gdiplus::StringAlignmentCenter);centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(wide(*text).c_str(),-1,font.get(),Gdiplus::RectF(0,0,640,32),&centered,&ink);
        if(icon>=1){const int textWidth=measure(*text);drawIcon(g,icon,320-textWidth/2-22,8);}
    }
    if(showingBattleArt && !story->battleEnd.completed && story->battle.view().u8(0x7d78)) {
        constexpr int y=276;
        auto& g=layers.ui(UiFamily::overlay,UiAnchor::bottom);
        previewWindow(g,10,y,620,100);
        const auto clip=g.Save();
        g.SetClip(Gdiplus::Rect(20,y+4,600,88),Gdiplus::CombineModeIntersect);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,240,245,255));
        const auto first=story->battle.view().u32(0x7d8c);
        const auto& lines=story->battleScene.bottomMessageLines;
        for(unsigned i=0;i<4&&std::size_t(first)+i<lines.size();++i)
            g.DrawString(wide(lines[first+i]).c_str(),-1,font.get(),
                Gdiplus::PointF(20,float(y+4+i*22)),format.get(),&ink);
        g.Restore(clip);
        if(battleBottomMessageArrow(story->battle))previewContinue(g,614,y+89);
    }
    // ScreenEffectDraw B layer: after HUD/menus/results, before item results.
    if(showingBattleArt && !story->battleEnd.completed) if(const auto rgba=battleScreenColor(story->battle,0xa8)) layers.fullscreen(presentationColor(*rgba));
    if(showingBattleArt && !story->battleEnd.completed) if(const auto result=battleItemResultPresentation(story->battle,
        [&](int id){return story->battleSystemMessage(id);},[&](int id){return std::make_pair(story->battleControls.items.at(id)[0],int(story->battlePersistent.items.at(id).view().u8(0x10)));})) {
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        const auto& body=result->windows[1];previewWindow(g,body[0],body[1],body[2],body[3]);
        Gdiplus::Font itemFont(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,255,255));
        Gdiplus::StringFormat centered;centered.SetAlignment(Gdiplus::StringAlignmentCenter);centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::StringFormat right;right.SetAlignment(Gdiplus::StringAlignmentFar);right.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::StringFormat left;left.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        for(const auto& row:result->rows) {
            if(row.icon>=0)drawIcon(g,row.icon,row.x,row.y-8);
            g.DrawString(wide(row.name).c_str(),-1,&itemFont,Gdiplus::RectF(float(row.x+16),float(row.y-10),180,20),&left,&ink);
            g.DrawString(std::to_wstring(row.count).c_str(),-1,&itemFont,Gdiplus::RectF(float(row.x+176),float(row.y-10),48,20),&right,&ink);
        }
        auto& title=layers.ui(UiFamily::panel,UiAnchor::top);
        const auto& bar=result->windows[0];previewWindow(title,bar[0],bar[1],bar[2],bar[3]);
        title.DrawString(wide(result->title).c_str(),-1,&itemFont,Gdiplus::RectF(0,0,640,32),&centered,&ink);
        if(result->fade)layers.fullscreen(presentationColor(result->fade));
    }
    if(showingBattleArt && story->battle.view().i32(0x6de8)==1) {
        // BattleSceneDraw's white startup layer covers the complete BattleDraw,
        // including the HUD. The raster above leaves this final layer to us.
        layers.fullscreen(Gdiplus::Color(BYTE(battleFadeWhiteAlpha(story->battle)),255,255,255));
    }
    if(!showingBattleArt) {
    if(auto minimap=minimapShown&&!desktopWorldMap?fieldMiniMapOverlay(*story,fieldConstants):std::nullopt) {
        for(std::size_t i=0;i<minimap->rgba.size();i+=4)std::swap(minimap->rgba[i],minimap->rgba[i+2]);
        auto& ui=layers.ui(UiFamily::overlay,UiAnchor::topRight);
        Gdiplus::Bitmap bitmap(minimap->width,minimap->height,minimap->width*4,PixelFormat32bppARGB,minimap->rgba.data());
        ui.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        ui.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        ui.DrawImage(&bitmap,514,52,minimap->width,minimap->height);
    }
    if(const auto name=fieldMapNamePresentation(story->work.mapNameEnabled,story->work.mapNameId,[&](int id){return id>0&&std::size_t(id)<story->mapNames.size()?story->mapNames[std::size_t(id)]:std::string{};})) {
        auto& g=layers.ui(UiFamily::overlay,UiAnchor::top);const auto b=layers.band(8,36);
        Gdiplus::Bitmap window(b.width,36,PixelFormat32bppARGB);Gdiplus::Graphics skin(&window);previewWindow(skin,0,0,b.width,36);
        Gdiplus::ColorMatrix opacity{{{1,0,0,0,0},{0,1,0,0,0},{0,0,1,0,0},{0,0,0,float(name->alpha)/255,0},{0,0,0,0,1}}};Gdiplus::ImageAttributes attributes;attributes.SetColorMatrix(&opacity);
        g.DrawImage(&window,Gdiplus::Rect(b.x,8,b.width,36),0,0,b.width,36,Gdiplus::UnitPixel,&attributes);
        Gdiplus::StringFormat centered;centered.SetAlignment(Gdiplus::StringAlignmentCenter);centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,255,255));
        g.DrawString(wide(name->text).c_str(),-1,font.get(),Gdiplus::RectF(0,8,640,36),&centered,&ink);
    }
    const auto& activeEffects=story->effectPlayer.runtime->active;
    const bool screenCounter=layers.adaptive()&&std::any_of(activeEffects.begin(),activeEffects.end(),
        [&](int id){return story->effectPlayer.isScreenCounter(id);});
    if(screenCounter) {
        auto& g=layers.ui(UiFamily::overlay,UiAnchor::topLeft);
        previewWindow(g,8,8,240,56);
    }
    for(int i=0;i<16;++i) {
        const auto& slot=scene->sentences.slots()[std::size_t(i)];if(slot.state==0) continue;
        const auto& c=slot.command;
        // The script's upper-left balance text shares the counter's UI anchor.
        const bool counterText=screenCounter&&c.x==4&&c.y==4&&c.width==128&&c.height==52;
        const int offsetX=counterText?12:0,offsetY=counterText?14:0;
        auto& g=layers.ui(UiFamily::overlay,counterText?UiAnchor::topLeft:UiAnchor::center);
        const auto clip=g.Save();g.SetClip(Gdiplus::Rect(c.x+offsetX,c.y+offsetY,c.width,c.height));
        for(const auto& line:scene->sentences.drawLines(i)) {
            int x=line.anchorX+offsetX;const auto width=int(line.text.size())*6;
            if(line.alignment==0) x-=width/2;else if(line.alignment==2) x-=width;
            Gdiplus::SolidBrush brush(Gdiplus::Color(255,(line.rgb>>16)&255,(line.rgb>>8)&255,line.rgb&255));
            for(char letter:line.text) if(letter!='\n') {
                wchar_t wc=wchar_t(static_cast<unsigned char>(letter));
                g.DrawString(&wc,1,font.get(),Gdiplus::PointF(float(x),float(line.y+offsetY)),format.get(),&brush);
                x+=6;
            }
        }
        g.Restore(clip);
    }
    // Original DrawFade: after sentences, before dialogue.
    for(const auto rgba:fieldFadeLayers(scene->fade,fieldConstants))layers.fullscreen(presentationColor(rgba));
    if(story->chapterGateVisible()) {
        const auto& gate=*scene->connect;
        const auto next=story->fieldSystemMessage(0x215),save=story->fieldSystemMessage(0x216);
        const int width=std::max({80,measure(next)+48,measure(save)+48}),x=std::max(8,614-width);
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,240,245,255));
        Gdiplus::StringFormat align;
        align.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        previewWindow(g,x,192,width+4,100);
        previewSelection(g,x+4,200+34*gate.selection,width-4,32);
        g.DrawString(wideSaveLabel(next).c_str(),-1,font.get(),Gdiplus::RectF(float(x+18),200,float(width-22),32),&align,&ink);
        g.DrawString(wideSaveLabel(save).c_str(),-1,font.get(),Gdiplus::RectF(float(x+18),234,float(width-22),32),&align,&ink);
        if(gate.current==7) {
            previewWindow(g,86,120,468,112);
            g.DrawString(wideSaveLabel(story->chapterGateSaveNotice()).c_str(),-1,font.get(),Gdiplus::RectF(102,130,436,92),&align,&ink);
        }
    }
    if(story->clearSave&&!story->clearSaveAwaitingResult()&&story->clearSave->state!=1) {
        // SaveSceneExec kind 5's yes/no dialogs (system messages 0x1a3 / 0x1a4).
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,240,245,255));
        Gdiplus::StringFormat align;align.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        previewWindow(g,46,96,548,136);
        g.DrawString(wideSaveLabel(story->clearSavePrompt()).c_str(),-1,font.get(),Gdiplus::RectF(62,104,516,120),&align,&ink);
        previewWindow(g,250,240,140,76);
        previewSelection(g,254,248+34*story->clearSave->selection,132,32);
        g.DrawString(L"Yes",-1,font.get(),Gdiplus::RectF(272,248,110,32),&align,&ink);
        g.DrawString(L"No",-1,font.get(),Gdiplus::RectF(272,282,110,32),&align,&ink);
    }
    const auto verticalAnchor=[](int y,int h){return y+h/2<presentationNativeHeight/2?UiAnchor::top:UiAnchor::bottom;};
    if(scene->message.active()) {
        const auto& m=scene->message;const auto& state=m.words;
        if(!scene->messageConstants || state[FieldMessage::style]!=scene->messageConstants->u8(0x6e)) throw Unsupported("Inspection message drawing requires the retail paged style");
        const int pageSize=scene->messageConstants->u8(0x70);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,240,245,255));
        // The original layout wraps to 600 pixels. The former 400-pixel skin
        // drew those longer lines outside its right edge.
        // Keep the historical PC skin; apply the adopted position/gate separately.
        const int messageY=story->work.dialogueControlsScripted?(fieldMessageWindowY(m)==292?276:0):276;
        auto& g=layers.ui(UiFamily::overlay,verticalAnchor(messageY,100));
        previewWindow(g,10,messageY,620,100);
        const auto messageClip=g.Save();g.SetClip(Gdiplus::Rect(20,messageY+4,600,84),Gdiplus::CombineModeIntersect);
        if(story->work.dialogueControlsScripted?fieldMessageSpeakerVisible(story->work.messageSkipMode,m):(m.nameShown && !m.speaker.empty())) g.DrawString(wide(m.speaker).c_str(),-1,font.get(),Gdiplus::PointF(20,float(messageY+4)),format.get(),&ink);
        const auto first=state[FieldMessage::page]*pageSize;
        for(int i=0;i<std::min(pageSize,state[FieldMessage::shown]);++i) {
            const auto index=first+i;if(index<0 || std::size_t(index)>=m.lines.size()) continue;
            g.DrawString(wide(m.lines[std::size_t(index)]).c_str(),-1,font.get(),Gdiplus::PointF(20,float(messageY+22+i*22)),format.get(),&ink);
        }
        g.Restore(messageClip);
        if(!scene->yesNo.active||state[FieldMessage::mode]==3)previewContinue(g,614,messageY+89);
    }
    if(story->work.dialogueControlsScripted && story->work.messageSkipMode) {
        if(!scene->money)throw Unsupported("Message money drawing requires its persistent wallet");
        const auto p=fieldMessageMoneyPresentation(true,scene->message.windowPosition(),scene->money->wallets.at(scene->money->side),[&](int){return story->fieldCurrencyText();});
        // Original geometry. The message box itself retains the existing PC skin.
        auto& g=layers.ui(UiFamily::overlay,verticalAnchor(p->window[1],p->window[3]));
        previewWindow(g,p->window[0],p->window[1],p->window[2],p->window[3]);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,255,255));Gdiplus::StringFormat right;
        right.SetAlignment(Gdiplus::StringAlignmentFar);right.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(wide(p->text).c_str(),-1,font.get(),Gdiplus::PointF(float(p->x),float(p->y)),&right,&ink);
    }
    if(const auto& choice=scene->yesNo;choice.active) {
        const auto& r=choice.rect;
        auto& g=layers.ui(UiFamily::overlay,verticalAnchor(r[1],r[3]));
        previewWindow(g,r[0],r[1],r[2],r[3]);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,240,245,255));
        Gdiplus::StringFormat centered;
        centered.SetAlignment(Gdiplus::StringAlignmentCenter);
        centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        for(int i=0;i<choice.visibleRows();++i) {
            const int row=r[1]+4+48*i;
            const int index=choice.first+i;
            if(choice.cursor==index)previewSelection(g,r[0]+4,row,r[2]-8,44);
            g.DrawString(wide(choice.labels[index]).c_str(),-1,font.get(),Gdiplus::RectF(float(r[0]),float(row),float(r[2]),44),&centered,&ink);
        }
    }
    if(scene->helpInput.active) {
        const auto& help=scene->helpInput;const auto& catalog=scene->helpCatalog;
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        Gdiplus::SolidBrush background(Gdiplus::Color(255,15,24,40)),ink(Gdiplus::Color(255,240,245,255));
        const auto panel=layers.adaptive()?&layers.space(1):nullptr;
        const MenuCanvas placement{{0,0,640,384},menuPanelBounds(panel)};
        const MenuPaint paint{g,placement};
        const auto all=layers.canvas();g.FillRectangle(&background,all.x,all.y,all.width,all.height);
        paint.window(0,0,640,28);paint.window(0,24,640,312);
        if(panel&&panel->adaptive)paint.window(0,336,640,48);
        Gdiplus::StringFormat center;center.SetAlignment(Gdiplus::StringAlignmentCenter);
        const auto title=help.current==2?catalog.columns.at(help.column).title:std::string("Help");
        paint.text(wide(title).c_str(),-1,font.get(),Gdiplus::RectF(0,0,640,24),&center,&ink);
        const auto clip=g.Save();
        const auto body=placement.rect(0,26,640,308);
        g.SetClip(Gdiplus::Rect(body.x,body.y,body.width,body.height));
        if(help.current==2) {
            const auto& lines=catalog.columns.at(help.column).lines;
            for(unsigned i=0;i<lines.size();++i) {
                const float y=float(34+int(i)*24-help.scroll);if(y<8 || y>334) continue;
                g.DrawString(wide(lines[i]).c_str(),-1,font.get(),paint.point(38,y),format.get(),&ink);
            }
        } else {
            for(unsigned i=0;i<catalog.columns.size();++i) {
                const float y=float(32+int(i)*44-help.scroll);if(y<-12 || y>334) continue;
                const auto text=(int(i)==help.column?"> ":"  ")+catalog.columns[i].title;
                g.DrawString(wide(text).c_str(),-1,font.get(),paint.point(22,y),format.get(),&ink);
            }
        }
        g.Restore(clip);
        const auto hint=gameplayPromptText(help.current==2?"{vertical}: scroll    {horizontal}: page    {confirm}: next    {cancel}: back":
            "{vertical}: select    {confirm}: read    {cancel}: back");
        paint.text(hint.c_str(),-1,font.get(),Gdiplus::RectF(12,344,620,34),format.get(),&ink);
    }
    if(scene->nameInput.active) {
        const auto& input=scene->nameInput;Gdiplus::SolidBrush ink(Gdiplus::Color(255,240,245,255));
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        previewWindow(g,100,90,440,210);previewWindow(g,114,214,412,30);
        g.DrawString(wide(input.caption).c_str(),-1,font.get(),Gdiplus::RectF(120,110,400,90),format.get(),&ink);
        g.DrawString(wide(input.text).c_str(),-1,font.get(),Gdiplus::PointF(120,220),format.get(),&ink);
        const auto nameHint=L"Type up to 6 characters.\n"+gameplayPromptText("{confirm}: accept    {restore}: restore default");
        g.DrawString(nameHint.c_str(),-1,font.get(),Gdiplus::RectF(120,245,400,50),format.get(),&ink);
    }
    }
    if(story->battleGame.current!=4&&story->scriptButtonsShown()) {
        // Field HUD script buttons (op 0xa0, e.g. Embark / Disembark) at their scripted rects.
        Gdiplus::Font buttonFont(pixelFamily.get(),12,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        Gdiplus::StringFormat centered;centered.SetAlignment(Gdiplus::StringAlignmentCenter);centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);centered.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,245,248,255)),hint(Gdiplus::Color(255,169,188,212));
        for(const auto& b:*story->scene.scriptButtons) {
            if(!b)continue;const std::array<int,4> r{b->x,b->y,b->width,b->height};auto& g=layers.ui(UiFamily::overlay,anchorFor(r));
            previewWindow(g,r[0],r[1],r[2],r[3]);
            g.DrawString(wide(story->scriptButtonLabel(*b)).c_str(),-1,&buttonFont,Gdiplus::RectF(float(r[0]),float(r[1]),float(r[2]),float(r[3])),&centered,&ink);
            g.DrawString(actionPrompt(b->select?confirmControl:shopModeControl).c_str(),-1,&buttonFont,
                Gdiplus::RectF(float(r[0]),float(r[1]+r[3]),float(r[2]),14.0f),&centered,&hint);
        }
    }
    if(fieldConfirmChoice){
        using namespace Gdiplus;
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        SolidBrush ink(Color(255,245,248,255)),hint(Color(255,169,188,212));
        Font label(pixelFamily.get(),pixelEm(g,14),FontStyleRegular,UnitPixel),detail(pixelFamily.get(),pixelEm(g,11),FontStyleRegular,UnitPixel);
        previewWindow(g,fieldChoiceX,fieldChoiceY,fieldChoiceWidth,82);
        std::wstring vehicle;
        for(const auto& button:*story->scene.scriptButtons)
            if(button&&button->id==fieldConfirmChoice->button)vehicle=wide(story->scriptButtonLabel(*button));
        for(int row=0;row<2;++row){
            const int y=fieldChoiceY+4+row*fieldChoiceRowHeight;
            if(row==fieldConfirmChoice->row)previewSelection(g,fieldChoiceX+4,y,fieldChoiceWidth-8,fieldChoiceRowHeight);
            g.DrawString(row?vehicle.c_str():L"Interact",-1,&label,PointF(fieldChoiceX+18,float(y+4)),&ink);
        }
        g.DrawString(menuPrompts().c_str(),-1,&detail,PointF(fieldChoiceX+12,fieldChoiceY+60),&hint);
    }
    if(story->fieldMenu.active()||story->fieldShopOpen()) {
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        const auto panel=layers.adaptive()?&layers.space(1):nullptr;
        const auto bounds=menuPanelBounds(panel);
        MenuCanvas placement{{0,0,640,384},bounds};
        std::optional<FieldShopComparison> comparison;
        FieldShopLayout stock;
        const auto menu=[&]{
            if(!story->fieldShopOpen())return fieldMenuView({bounds.width,bounds.height});
            const auto& shop=*story->fieldShop;
            stock=shopLayout(panel,shop.hasEquipmentOffers(story->battlePersistent));
            placement.source={stock.x,0,stock.width,384};
            if(const int id=shop.comparisonItem(story->battlePersistent))
                comparison=fieldShopCompareEquipment(id,scene->partyMembers->ids(),story->battlePersistent,story->memberTables);
            return shop.presentation(*scene->money,*story->banks.inventory,story->battlePersistent,stock,comparison?&*comparison:nullptr);
        }();
        Gdiplus::SolidBrush background(Gdiplus::Color(255,12,24,58));const auto all=layers.canvas();g.FillRectangle(&background,all.x,all.y,all.width,all.height);
        for(const auto& r:menu.windows){const auto box=placement.rect(r[0],r[1],r[2],r[3]);previewWindow(g,box.x,box.y,box.width,box.height);}
        for(const auto& r:menu.selections){const auto box=placement.rect(r[0],r[1],r[2],r[3]);previewSelection(g,box.x,box.y,box.width,box.height);}
        for(const auto& arrow:menu.scrollArrows){
            const auto& r=arrow.rect;
            const auto box=placement.rect(r[0]+3,r[1]+3,r[2]-6,r[3]-6);
            const int tip=arrow.down?box.y+box.height:box.y;
            const int base=arrow.down?box.y:box.y+box.height;
            Gdiplus::Point triangle[]{{box.x,base},{box.x+box.width,base},{box.x+box.width/2,tip}};
            Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,223,136));
            g.FillPolygon(&ink,triangle,3);
        }
        for(const auto& icon:menu.icons)drawIcon(g,icon[0],int(std::lround(placement.x(icon[1]))),int(std::lround(placement.y(icon[2]))));
        if(!menu.sprites.rgba.empty()){
            auto pixels=menu.sprites.rgba;for(std::size_t i=0;i<pixels.size();i+=4)std::swap(pixels[i],pixels[i+2]);
            Gdiplus::Bitmap bitmap(bounds.width,bounds.height,bounds.width*4,PixelFormat32bppARGB,pixels.data());
            g.DrawImage(&bitmap,bounds.x,bounds.y,bounds.width,bounds.height);
        }
        if(comparison) {
            auto& art=gameFileArt();
            for(int i=0;i<int(comparison->party.size());++i) {
                const auto& entry=comparison->party[i];
                const auto location=stock.portrait(i);
                const std::array<int,2> p{int(std::lround(placement.x(location[0]))),int(std::lround(placement.y(location[1])))};
                auto& pixels=art.portrait(story->battlePersistent.members.at(entry.member),true);
                if(!pixels.rgba.empty()) {
                    Gdiplus::Bitmap bitmap(pixels.width,pixels.height,pixels.width*4,PixelFormat32bppARGB,pixels.rgba.data());
                    g.DrawImage(&bitmap,p[0]-21,p[1]-18,42,36);
                }
                const int x=p[0]-22,y=p[1]+10;
                switch(entry.mark) {
                case FieldShopMark::better:
                case FieldShopMark::worse: {
                    const bool up=entry.mark==FieldShopMark::better;
                    Gdiplus::SolidBrush ink{Gdiplus::Color(up?0xff9be9b1U:0xffffadacU)};
                    const Gdiplus::Point triangle[]{{x,y+(up?8:0)},{x+10,y+(up?8:0)},{x+5,y+(up?0:8)}};
                    g.FillPolygon(&ink,triangle,3);
                    break;
                }
                case FieldShopMark::equal: {
                    Gdiplus::SolidBrush ink{Gdiplus::Color(0xffe4e8f0U)};
                    g.FillRectangle(&ink,x,y+2,10,2);g.FillRectangle(&ink,x,y+6,10,2);
                    break;
                }
                case FieldShopMark::equipped: {
                    Gdiplus::SolidBrush ink{Gdiplus::Color(0xffffdc8eU)};
                    g.FillEllipse(&ink,x+1,y+1,8,8);
                    break;
                }
                case FieldShopMark::unable:break;
                }
            }
        }
        Gdiplus::Font menuFont(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel),compactFont(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        for(const auto& t:menu.text){Gdiplus::SolidBrush ink(Gdiplus::Color(t.color&255,t.color>>24,(t.color>>16)&255,(t.color>>8)&255));
            Gdiplus::StringFormat alignment;alignment.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            int x=t.x,y=t.y,width=t.width;
            if((t.flags&7)==4){alignment.SetAlignment(Gdiplus::StringAlignmentFar);if(!width){width=300;x-=width;}}
            else if((t.flags&7)==2)alignment.SetAlignment(Gdiplus::StringAlignmentCenter);
            if((t.flags&0x38)==0x10)alignment.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            const auto box=placement.rect(x,y,width?width:placement.source.right()-x,t.height);
            const auto text=gameplayPromptText(t.text);
            g.DrawString(text.c_str(),-1,t.fontSize==12?&compactFont:&menuFont,
                Gdiplus::RectF(float(box.x),float(box.y),float(box.width),float(box.height)),&alignment,&ink);
        }
        if(fieldConfigActive()){
            const MenuPaint paint{g,placement};
            Gdiplus::SolidBrush ink(Gdiplus::Color(255,245,248,255));
            paint.selection(configTabX,configTabY,configTabWidth,configTabHeight);
            paint.window(configTabX+configTabWidth,configTabY,configTabWidth,configTabHeight);
            paint.text(L"Game",-1,&compactFont,Gdiplus::PointF(configTabX+14,configTabY+4),&ink);
            paint.text(L"Desktop",-1,&compactFont,Gdiplus::PointF(configTabX+configTabWidth+14,configTabY+4),&ink);
            paint.text(configPagePrompt().c_str(),-1,&compactFont,Gdiplus::PointF(14,350),&ink);
        }
    }
    if(story->worldMap||desktopWorldMap) {
        // Op 0xaa's World Map (DrawWorldMap). The 384x384 view keeps the original layout; the
        // map texture is drawn at an integer nearest-neighbour scale chosen from the zoom, and
        // the view centre keeps the same map point as the original's fractional scale would.
        const auto& m=desktopWorldMap?*desktopWorldMap:*story->worldMap;
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        const auto panel=layers.adaptive()?&layers.space(1):nullptr;
        MenuCanvas placement{{0,0,640,384},menuPanelBounds(panel)};
        Gdiplus::SolidBrush background(Gdiplus::Color(255,12,24,58));const auto all=layers.canvas();g.FillRectangle(&background,all.x,all.y,all.width,all.height);
        const auto view=placement.rect(0,0,384,384);
        std::array<int,2> scale{},offset{};
        const std::array<int,2> extent{view.width,view.height},imageSize{m.image.width,m.image.height};
        for(unsigned axis=0;axis<2;++axis) {
            const double native=double(extent[axis])*m.zoom[axis];
            scale[axis]=std::max(1,int(native/imageSize[axis]));
            const int shown=imageSize[axis]*scale[axis];
            const double centre=(192.0-m.view[axis])/(384.0*m.zoom[axis]);
            int at=int(std::lround(extent[axis]/2.0-centre*shown));
            at=shown>=extent[axis]?std::clamp(at,extent[axis]-shown,0):(extent[axis]-shown)/2;
            offset[axis]=at;
        }
        const auto cell=[&](int x,int y){
            const double fw=double(m.image.width-0x24)/m.mapSize[0],fh=double(m.image.height-0x24)/m.mapSize[1];
            return std::array<int,2>{view.x+offset[0]+int(std::lround((fw*x+18.0)*scale[0])),view.y+offset[1]+int(std::lround((fh*y+18.0)*scale[1]))};
        };
        g.SetClip(Gdiplus::Rect(view.x,view.y,view.width,view.height));
        {
            auto pixels=m.image.rgba;for(std::size_t i=0;i+3<pixels.size();i+=4)std::swap(pixels[i],pixels[i+2]);
            Gdiplus::Bitmap bitmap(m.image.width,m.image.height,m.image.width*4,PixelFormat32bppARGB,pixels.data());
            const auto mode=g.GetInterpolationMode();const auto offsetMode=g.GetPixelOffsetMode();
            g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            g.DrawImage(&bitmap,view.x+offset[0],view.y+offset[1],m.image.width*scale[0],m.image.height*scale[1]);
            g.SetInterpolationMode(mode);g.SetPixelOffsetMode(offsetMode);
        }
        const int mark=std::max(2,int(std::lround(2.0*m.image.width*scale[0]/384.0)));
        const auto colour=[](int kind){const auto c=0xbf+std::size_t(kind)*3;return Gdiplus::Color(255,fieldConstants.u8(c),fieldConstants.u8(c+1),fieldConstants.u8(c+2));};
        const int highlighted=m.highlighted(),kind=FieldWorldMap::tabKind(m.tab);
        for(std::size_t i=0;i<m.places.size();++i) {
            const auto& p=m.places[i];if(p.kind!=kind||int(i)==highlighted)continue;
            const auto at=cell(p.x,p.y);Gdiplus::SolidBrush ink(colour(p.kind));g.FillRectangle(&ink,at[0],at[1],mark,mark);
        }
        // Icons 166/167 (vehicles) and 0xa5 (player) stand in as outlined squares.
        if(m.frames/6%4<2)for(const auto& v:m.vehicles){const auto at=cell(v.x,v.y);Gdiplus::SolidBrush ink(Gdiplus::Color(255,120,220,255));Gdiplus::Pen edge(Gdiplus::Color(255,0,0,0));
            g.FillRectangle(&ink,at[0]-mark,at[1]-mark,mark*3,mark*3);g.DrawRectangle(&edge,at[0]-mark,at[1]-mark,mark*3,mark*3);}
        if(m.frames/6%4<3){const auto at=cell(m.player[0],m.player[1]);Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,236,120));Gdiplus::Pen edge(Gdiplus::Color(255,0,0,0));
            g.FillRectangle(&ink,at[0]-mark,at[1]-mark,mark*3,mark*3);g.DrawRectangle(&edge,at[0]-mark,at[1]-mark,mark*3,mark*3);}
        if(highlighted>=0) {
            const auto& p=m.places[std::size_t(highlighted)];const auto at=cell(p.x,p.y);Gdiplus::SolidBrush ink(colour(p.kind));
            if(m.frames/8%4<3)g.FillRectangle(&ink,at[0]-2,at[1]-2,mark+4,mark+4);
            Gdiplus::Pen cursor(Gdiplus::Color(255,255,255,255),2.0f);g.DrawRectangle(&cursor,at[0]-mark-3,at[1]-mark-3,mark*3+6,mark*3+6);
        }
        g.ResetClip();
        Gdiplus::Font font(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,255,255)),dim(Gdiplus::Color(255,150,158,176));
        Gdiplus::StringFormat centred;centred.SetAlignment(Gdiplus::StringAlignmentCenter);centred.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::StringFormat left;left.SetLineAlignment(Gdiplus::StringAlignmentCenter);left.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        const auto button=[&](int x,int y,int w,int h,int message,bool active){
            const auto r=placement.rect(x,y,w,h);previewWindow(g,r.x,r.y,r.width,r.height);if(active)previewSelection(g,r.x,r.y,r.width,r.height);
            g.DrawString(wide(story->worldMapLabel(message)).c_str(),-1,&font,Gdiplus::RectF(float(r.x),float(r.y),float(r.width),float(r.height)),&centred,active?&ink:&dim);
        };
        button(0x184,2,0x7e,0x28,0x1ea,m.tab==0);button(0x202,2,0x7e,0x28,0x1eb,m.tab==1);
        {const auto r=placement.rect(0x184,0x2c,0xfc,0x124);previewWindow(g,r.x,r.y,r.width,r.height);}
        constexpr int rowHeight=36,rows=8;
        const int first=std::clamp(m.selection-rows+1,0,std::max(0,int(m.list.size())-rows));
        for(int row=0;row<rows&&first+row<int(m.list.size());++row) {
            const int item=first+row;const auto r=placement.rect(0x184+6,0x2c+4+row*rowHeight,216,rowHeight);
            if(item==m.selection)previewSelection(g,r.x,r.y,r.width,r.height);
            const auto& p=m.places[std::size_t(m.list[std::size_t(item)])];
            g.DrawString(wide(story->worldMapText(p.message)).c_str(),-1,&font,Gdiplus::RectF(float(r.x+8),float(r.y),float(r.width-8),float(r.height)),&left,&ink);
        }
        button(0x200,0x158,0x80,0x28,0x1b8,false);
        const MenuPaint paint{g,placement};
        paint.text(gameplayPromptText("{members}: zoom    {confirm}: centre").c_str(),-1,&font,Gdiplus::PointF(398,306),&dim);
        paint.text(gameplayPromptText("{cancel}: back").c_str(),-1,&font,Gdiplus::PointF(398,362),&ink);
    }
    if(inGameFiles()) {
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        Gdiplus::SolidBrush background(Gdiplus::Color(255,12,24,58));const auto all=layers.canvas();g.FillRectangle(&background,all.x,all.y,all.width,all.height);
        drawGameFiles(g,0,0,MenuCanvas{{0,0,640,384},menuPanelBounds(layers.adaptive()?&layers.space(1):nullptr)});
    }
    if(battleQuickRow>=0||battleRunRequested||(battleQuickAvailable()&&story->battle.autoOn())){
        auto& g=layers.ui(UiFamily::panel,UiAnchor::topLeft);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,245,248,255));
        Gdiplus::Font label(pixelFamily.get(),pixelEm(g,14),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        Gdiplus::StringFormat middle;middle.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        const auto row=[&](int i,const wchar_t* text){
            const int y=battleQuickY+4+i*battleQuickRowHeight;
            if(battleQuickRow==i)previewSelection(g,battleQuickX+4,y,battleQuickWidth-8,battleQuickRowHeight);
            g.DrawString(text,-1,&label,Gdiplus::RectF(battleQuickX+17,y,battleQuickWidth-22,battleQuickRowHeight),&middle,&ink);
        };
        if(battleQuickRow>=0){
            previewWindow(g,battleQuickX,battleQuickY,battleQuickWidth,2*battleQuickRowHeight+23);
            Gdiplus::Font hint(pixelFamily.get(),pixelEm(g,9),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
            g.DrawString(gameplayPromptText("{confirm}: select    {cancel}: back").c_str(),-1,&hint,
                Gdiplus::RectF(battleQuickX+8,battleQuickY+2*battleQuickRowHeight+6,battleQuickWidth-16,14),&middle,&ink);
            row(0,story->battle.autoOn()?L"Auto  On":L"Auto  Off");
            row(1,battleRunRequested?L"Stop running":L"Run");
        }else if(!battleTopMessageText(story->battle)){
            previewWindow(g,battleQuickX,battleQuickY,battleQuickWidth,battleQuickRowHeight+8);
            row(0,battleRunRequested?(L"Run   "+actionPrompt(cancelControl)+L" Stop").c_str():L"Auto Mode");
        }
    }
    if(story&&(fastForward.active()||gameplayOptions.gameSpeed>1||(!gameplayPaused&&gameplayOptions.sceneSkip&&fastForward.available(*story)))) {
        // Fast-forward / seen-scene hint / game speed indicator, top right.
        auto& g=layers.ui(UiFamily::panel,UiAnchor::topRight);
        Gdiplus::SolidBrush accentInk(Gdiplus::Color(255,255,230,140)),mutedInk(Gdiplus::Color(255,200,205,220));
        Gdiplus::StringFormat center;
        center.SetAlignment(Gdiplus::StringAlignmentCenter);center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        if(fastForward.active()){
            previewWindow(g,566,4,70,22);
            g.DrawString((L">> "+std::to_wstring(SceneFastForward::speed)+L"x").c_str(),-1,font.get(),Gdiplus::RectF(566,4,70,22),&center,&accentInk);
        }else if(!gameplayPaused&&gameplayOptions.sceneSkip&&fastForward.available(*story)){
            previewWindow(g,526,4,110,22);
            g.DrawString(L"Seen scene  >>",-1,font.get(),Gdiplus::RectF(526,4,110,22),&center,&mutedInk);
        }else{
            previewWindow(g,586,4,50,22);
            g.DrawString((std::to_wstring(gameplayOptions.gameSpeed)+L"x").c_str(),-1,font.get(),Gdiplus::RectF(586,4,50,22),&center,&accentInk);
        }
    }
    if(gameplayPaused&&!audioOptionsOpen) {
        // BattleSceneDraw state 5 uses the frozen battle view with a dimmed
        // canvas and a compact PAUSE window. This desktop overlay never ticks
        // the battle or serializes input for time spent in the pause.
        layers.fullscreen(Gdiplus::Color(0xa0,0,0,0));
        auto& g=layers.ui(UiFamily::panel,UiAnchor::center);
        Gdiplus::SolidBrush ink(Gdiplus::Color(255,255,255,255));
        Gdiplus::StringFormat center;
        center.SetAlignment(Gdiplus::StringAlignmentCenter);center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        if(inBattle()){
            previewWindow(g,240,168,160,48);
            g.DrawString(wide(story->battleSystemMessage(469)).c_str(),-1,font.get(),
                Gdiplus::RectF(240,168,160,48),&center,&ink);
            previewContinue(g,397,213);
        }else{
            previewWindow(g,210,158,220,68);
            const auto hint=gameplayPromptText("{pause}: resume");
            g.DrawString(L"Paused",-1,font.get(),Gdiplus::RectF(210,164,220,24),&center,&ink);
            g.DrawString(hint.c_str(),-1,font.get(),Gdiplus::RectF(210,193,220,24),&center,&ink);
        }
    }
    layers.finish();
}
// Adaptive presentation: scene and UI with independent transforms.
void drawAdaptiveGame(Gdiplus::Graphics& g,int w,int h,bool showingBattleArt) {
    const auto region=presentationRegion(w,h,debugPanels(),canvasHeight);
    const bool expandField=!showingBattleArt && display.expanded && fieldExpansionAllowed();
    // Unused presentation space (aspect bars, letterbox, pillarbox) is black.
    presentationFrame.reset(region);
    try {
        const bool classic=showingBattleArt&&classicBattleUi();
        std::vector<SceneBox> boxes;
        std::optional<ImagePixels> battleImage;
        if(showingBattleArt){
            battleImage=renderGameScene(true,{},classic?&boxes:nullptr);
            if(!classic&&!story->battleEnd.completed)boxes=battleCombatantBoxes();
        }
        const auto focus=presentationUnion(boxes);
        lastLayout=computePresentationLayout(region,display.presentation,expandField,focus);lastLayoutBattle=showingBattleArt;originalUiTransform.reset();
        if(classic)applyClassicBattleLayout(*lastLayout,display.presentation,focus);
        const auto& layout=*lastLayout;
        lastCroppedCombatants=showingBattleArt?presentationCroppedBoxes(layout.battle,boxes):0;
        if(showingBattleArt) {
            // BattleSceneDraw state0 white and the retained ending colour are
            // whole-screen layers: extend them over the complete viewport.
            if(story->battleEnd.completed){if(const auto c=battleScreenColor(story->battle,0xa8))composeFill(presentationFrame,layout.effects,presentationArgb(presentationColor(*c)));}
            else if(story->battle.view().i32(0x6de8)==0)composeFill(presentationFrame,layout.effects,0xffffffffU);
            const auto& image=*battleImage;
            composeScene(presentationFrame,reinterpret_cast<const std::uint32_t*>(image.rgba.data()),image.width,image.height,{0,0,image.width,image.height},layout.battle);
        } else {
            const auto& t=layout.field;
            const auto image=renderGameScene(false,{t.logical.x,t.logical.y,t.logical.width,t.logical.height,!presentationSceneOnly});
            // Released and battle-opening frames are fixed 640x384 images.
            const PixelRect drawn=image.width==t.logical.width&&image.height==t.logical.height?t.logical:PixelRect{0,0,image.width,image.height};
            composeScene(presentationFrame,reinterpret_cast<const std::uint32_t*>(image.rgba.data()),image.width,image.height,drawn,t);
        }
        if(!presentationSceneOnly){GameLayers layers(presentationFrame,layout,presentationCache);drawGameUi(layers,showingBattleArt);}
    } catch(const std::exception& e) {
        const bool changed=stopped.empty();if(changed)stopped=e.what();paused=true;
        if(changed) {std::cerr<<stopped<<'\n';retainStopReport(StoryStopKind::display);}
    }
    presentFrame(g,presentationFrame);
}
std::optional<std::array<int,2>> pointer;
bool mouseInputEnabled=false;
void useKeyboardOrController(bool controller) {
    controllerPrompts=controller;
    if(!mouseInputEnabled)return;
    mouseInputEnabled=false;
    pointer.reset();
    lastBattleHover.reset();
    fieldHoverMiss.reset();
}
std::wstring presentationStatus() {
    const auto& p=display.presentation;
    if(p.mode==PresentationMode::original)return L"Original presentation   Shift+F7 adaptive";
    const auto scale=[](double s){std::ostringstream out;out<<s;return out.str()+"x";};
    std::string text="Adaptive "+aspectName(p);
    if(lastLayout) {
        if(lastLayoutBattle)text+="   Battle "+battleZoomLabel(p)+(p.battleZoom==BattleZoomMode::autoCover||p.battleZoom==BattleZoomMode::autoFit?" "+scale(lastLayout->battle.scale):"");
        else text+="   Field "+fieldZoomLabel(p)+(p.fieldZoom==FieldZoomMode::automatic?" "+scale(lastLayout->field.scale):"")+(display.expanded?" expanded":"");
        text+="   UI "+scale(lastLayout->overlay.scale)+(p.uiLayout==UiLayoutMode::original?" original":"");
        if(lastLayoutBattle&&lastCroppedCombatants)text+="   "+std::to_string(lastCroppedCombatants)+" cropped: \\ Auto Fit";
        if(pointer&&lastLayout->viewport.contains((*pointer)[0],(*pointer)[1])) {
            const auto& t=lastLayoutBattle?lastLayout->battle:lastLayout->field;const auto sc=t.toScene((*pointer)[0],(*pointer)[1]);
            const auto ui=lastLayout->overlay.toCanvas((*pointer)[0],(*pointer)[1]);
            text+="   Pointer scene "+std::to_string(int(std::floor(sc[0])))+","+std::to_string(int(std::floor(sc[1])))+
                  " UI "+std::to_string(int(std::floor(ui[0])))+","+std::to_string(int(std::floor(ui[1])));
        }
    }
    if(!display.saveError.empty())text+="   (preferences not saved)";
    return wide(text);
}
void showArtworkNotice(std::wstring message) {
    artworkNotice=std::move(message);
    artworkNoticeUntil=std::chrono::steady_clock::now()+std::chrono::seconds(3);
}
void acceptArtwork(ArtworkOverlay overlay) {
    if(overlay.empty())throw std::runtime_error("The overlay has no eligible images");
    mobileArtwork=std::move(overlay);
}
void rejectArtwork(const std::exception& error) {
    artworkError=std::string("Mobile artwork rejected: ")+error.what();
    useMobileArtwork=false;
    std::cerr<<artworkError<<'\n';
    showArtworkNotice(wide(artworkError));
}
bool pollArtwork() {
    if(!pendingArtwork.valid()||pendingArtwork.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return false;
    try {
        acceptArtwork(pendingArtwork.get());
        useMobileArtwork=true;
        showArtworkNotice(L"Mobile artwork");
    }catch(const std::exception& error){rejectArtwork(error);}
    return true;
}
void toggleArtwork() {
    if(mobileArtwork) {
        useMobileArtwork=!useMobileArtwork;
        showArtworkNotice(useMobileArtwork?L"Mobile artwork":L"Android artwork");
    }else if(artworkDirectory&&artworkError.empty()){
        try {
            if(!pendingArtwork.valid())pendingArtwork=std::async(std::launch::async,
                [directory=*artworkDirectory,excluded=disabledArtwork]{return ArtworkOverlay(directory,excluded);});
            showArtworkNotice(L"Preparing Mobile artwork…");
        }catch(const std::exception& error){rejectArtwork(error);}
    }else showArtworkNotice(artworkError.empty()?L"Import Mobile artwork in the launcher first.":wide(artworkError));
}
// Presentation hotkeys stay outside gameplay input and the journal.
bool presentationKey(HWND window,WPARAM key) {
    if(key==VK_F1){toggleArtwork();InvalidateRect(window,nullptr,FALSE);return true;}
    auto& p=display.presentation;const bool shift=GetKeyState(VK_SHIFT)<0;
    if(key==VK_F7){
        if(shift)p.mode=p.mode==PresentationMode::adaptive?PresentationMode::original:PresentationMode::adaptive;
        else cycleAspect(p);
        display.changed(window);return true;
    }
    if(key!=VK_OEM_4&&key!=VK_OEM_5&&key!=VK_OEM_6)return false;
    if(!front.playing()||audioOptionsOpen||!story||(scene&&scene->nameInput.active))return false;
    p.mode=PresentationMode::adaptive;
    const bool battle=story->battleGame.current==4&&battleArt&&battleArtAssets.has_value();
    const int delta=key==VK_OEM_6?1:-1;
    if(shift&&key!=VK_OEM_5)stepUiScale(p,delta);
    else if(key==VK_OEM_5){if(battle)toggleBattleFit(p);else p.fieldZoom=FieldZoomMode::automatic;}
    else if(battle)stepBattleZoom(p,lastLayout&&lastLayoutBattle?lastLayout->battle.scale:p.battleScale,delta);
    else stepFieldZoom(p,lastLayout&&!lastLayoutBattle?lastLayout->field.scale:p.fieldScale,delta);
    display.changed(window);return true;
}
void draw(HDC dc,int w,int h) {
    const ArtworkFrame artwork(useMobileArtwork&&mobileArtwork?&*mobileArtwork:nullptr);
    Gdiplus::Graphics g(dc);g.Clear(Gdiplus::Color(255,0,0,0));if(w<=0 || h<=0) return;
    const float scale=std::min(float(w)/canvasWidth,float(h)/canvasHeight);
    g.TranslateTransform((w-canvasWidth*scale)/2,(h-canvasHeight*scale)/2);g.ScaleTransform(scale,scale);
    const bool frontMenu=!front.playing()&&!inGameFiles();
    if(frontMenu&&expandedFrontMenu()){
        const auto menu=frontMenuSpace(w,h);
        if(menu.scale>0){
            const auto saved=g.Save();g.ResetTransform();
            g.SetClip(Gdiplus::Rect(menu.viewport.x,menu.viewport.y,menu.viewport.width,menu.viewport.height));
            g.TranslateTransform(menu.left(),menu.top());g.ScaleTransform(menu.scale,menu.scale);
            drawFront(g,menu.placement);g.Restore(saved);
        }
    }
    Gdiplus::Font heading(L"Segoe UI",20,Gdiplus::FontStyleBold,Gdiplus::UnitPixel),body(L"Segoe UI",14,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    Gdiplus::SolidBrush white(Gdiplus::Color(255,240,245,255)),muted(Gdiplus::Color(255,169,188,212));
    if(debugPanels()&&front.page!=FrontPage::partyConfig) {
    g.DrawString(previewWindowTitle.c_str(),-1,&heading,Gdiplus::PointF(20,12),&white);
    const auto audioStatus=!front.playing()?audioMuted?L"Muted":L"Volume "+std::to_wstring(audioVolume)+L"%":!audioError.empty()?audio?L"Music unavailable":L"Audio unavailable":audio?audioMuted?L"Muted":L"Audio "+std::to_wstring(audioVolume)+L"%":L"Audio off";
    g.DrawString(audioStatus.c_str(),-1,&body,Gdiplus::PointF(760,10),&muted);
    const std::wstring style=(effectiveSoundtrack()==Soundtrack::chiptune?L"Chiptune":L"Original")+std::wstring(audio && audio->loading()?L" / loading":L" / F3");
    g.DrawString(style.c_str(),-1,&body,Gdiplus::PointF(760,28),&muted);
    }
    if(front.page!=FrontPage::partyConfig&&std::chrono::steady_clock::now()<artworkNoticeUntil)
        g.DrawString(artworkNotice.c_str(),-1,&body,Gdiplus::RectF(20,39,910,23),nullptr,&white);
    if(frontMenu){if(!expandedFrontMenu())drawFront(g,MenuCanvas{});return;}
    const bool showingBattleArt=story->battleGame.current==4 && battleArt && battleArtAssets.has_value();
    if(display.presentation.mode==PresentationMode::original) {
    // Original compatibility: one logical surface, one integer transform.
    lastLayout.reset();
    const auto viewport=display.viewport(w,h,canvasHeight);
    const auto area=expandedPreviewArea(viewport,display.expanded && fieldExpansionAllowed());
    Gdiplus::Bitmap gameImage(area.width,area.height,PixelFormat32bppARGB);
    {
    Gdiplus::Graphics g(&gameImage);g.Clear(Gdiplus::Color(255,0,0,0));g.TranslateTransform(float(-area.x),float(-area.y));
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit);
    try {
    {
        auto image=renderGameScene(showingBattleArt,{area.x,area.y,area.width,area.height});
        Gdiplus::Bitmap bitmap(image.width,image.height,image.width*4,PixelFormat32bppARGB,image.rgba.data());
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.DrawImage(&bitmap,area.x,area.y,image.width,image.height);
    }
    GameLayers layers(g,area);drawGameUi(layers,showingBattleArt);
    } catch(const std::exception& e) {
        // Complete this paint with its diagnostic, rather than leaving the last
        // successful frame's "running" footer visible after a drawing failure.
        const bool changed=stopped.empty();if(changed)stopped=e.what();paused=true;
        if(changed) {std::cerr<<stopped<<'\n';retainStopReport(StoryStopKind::display);}
    }
    }
    const auto saved=g.Save();expandedPreviewTransform(g,viewport);
    {Gdiplus::Matrix m;g.GetTransform(&m);std::array<float,6> e{};m.GetElements(e.data());originalUiTransform=e;}
    g.DrawImage(&gameImage,Gdiplus::Rect(area.x,area.y,area.width,area.height),0,0,area.width,area.height,Gdiplus::UnitPixel);g.Restore(saved);
    } else drawAdaptiveGame(g,w,h,showingBattleArt);
    if(debugPanels()) {
    g.DrawString(presentationStatus().c_str(),-1,&body,Gdiplus::RectF(220,18,530,22),nullptr,&muted);
    std::wstring status=L"Opening story running";
    if(scene->sentences.awaitingInput()) status=actionPrompt(confirmControl)+L" to continue";
    if(!scene->effects->active.empty()) status=L"Original opening effect playing";
    if(story->loop->awaitingKey()) status=actionPrompt(confirmControl)+L" to continue";
    if(scene->message.active()) status=actionPrompt(confirmControl)+L" to continue";
    if(scene->nameInput.active) status=L"Choose a character name";
    if(scene->helpInput.active) status=L"Help";
    const bool fieldInput=story->scene.eventMode->current==0x20000 && !story->loop->synchronousActive() && !scene->message.active() && !scene->nameInput.active && !scene->helpInput.active;
    if(fieldInput&&story->battleGame.current==3)status=fieldConfirmChoice?L"Choose a field action":L"Explore";
    if(paused) status=L"Paused";
    const bool atBattleStop=battleStop();
    if(!stopped.empty()) status=atBattleStop?L"Opening preview reached the first battle":L"Opening paused at the next unfinished gameplay step";
    if(showingBattleArt) status=stopped.empty()?L"Battle opening preview":L"Battle art preview (gameplay paused)";
    if(showingBattleArt && stopped.empty() && story->battle.view().i32(0x6de8)==3)status=L"Items received";
    if(showingBattleArt && stopped.empty() && story->battle.view().i32(0x6dfc)==2 && story->battle.view().u8(0x6e0d)) status=story->battle.view().u8(0x7c4c)?L"Choose a target":story->battle.view().i32(0x6e18)==3?L"Choose an item":L"Choose a command";
    if(story->battleEnd.completed && story->battleGame.current==4) status=L"Battle finished; party state saved. Returning to the field";
    if(story->battleSceneEnd.completed && story->battleGame.current==3) {
        if(story->fieldSceneReleased) status=L"Restoring the field";
        else if(!stopped.empty()) status=L"Returned to the field; paused at the next unfinished story step";
    }
    if(story->fieldMenu.active())status=L"Party menu";
    if(story->fieldShopOpen())status=wide(story->fieldShop->title);
    if(story->worldMap||desktopWorldMap)status=L"World Map";
    if(debugScenarioActive())status=L"Debug scenario | "+status;
    else if(story->debugProfile)status=L"Debug Sol / Nacht | "+status;
    status+=L"  |  Tick "+std::to_wstring(frame)+L"  |  Map "+std::to_wstring(story->mapId);
    g.DrawString(status.c_str(),-1,&body,Gdiplus::PointF(20,632),&white);
    if(!stopped.empty()) {
        const auto detail=!battleArtError.empty()?L"Battle art could not be prepared: "+wide(battleArtError)
            :wide(stopped);
        g.DrawString(detail.c_str(),-1,&body,Gdiplus::RectF(20,654,920,42),nullptr,&muted);
    }
    const auto confirm=actionPrompt(confirmControl),cancel=actionPrompt(cancelControl),context=actionPrompt(shopModeControl);
    const auto pause=actionPrompt(pauseControl),members=actionPrompt(previousMemberControl)+L" / "+actionPrompt(nextMemberControl);
    std::wstring controls;
    if(fieldConfirmChoice)controls=menuPrompts();
    else if(story->fieldShopOpen())controls=menuPrompts()+L"    "+context+L" Buy / Sell";
    else if(story->worldMap||desktopWorldMap)controls=confirm+L" Centre    "+members+L" Zoom    "+cancel+L" Back";
    else if(fieldConfigActive())controls=configPagePrompt()+L"    "+cancel+L" Back";
    else if(story->fieldMenu.active())controls=menuPrompts();
    else if(story->battleGame.current==4)
        controls=story->battle.view().i32(0x6de8)==3?confirm+L" Continue    "+pause+L" Pause":
            menuPrompts()+L"    "+context+L" Auto / Run    "+pause+L" Pause";
    else if(fieldInput)controls=confirm+L" Interact    "+actionPrompt(dashControl)+L" Dash    "+actionPrompt(partyMenuControl)+L" Menu    "+pause+L" Pause";
    else controls=confirm+L" Continue    "+cancel+L" Dismiss    "+pause+L" Pause";
    g.DrawString(controls.c_str(),-1,&body,Gdiplus::PointF(20,710),&muted);
    g.DrawString(L"F4 Debug Tools   F8 expanded map   F9 panels   F11 full screen   F7 aspect   [ ] zoom   \\ auto fit   Shift+[ ] UI scale",-1,&body,Gdiplus::PointF(20,689),&muted);
    }
    if(!stopped.empty()&&!developerMode()) {
        // The player-facing stop page; the technical text stays in the report.
        Gdiplus::SolidBrush shade(Gdiplus::Color(200,0,0,0)),ink(Gdiplus::Color(255,255,255,255)),accentInk(Gdiplus::Color(255,255,230,140));
        Gdiplus::Font title(pixelFamily.get(),pixelEm(g,24),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel),
            body(pixelFamily.get(),pixelEm(g,12),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        Gdiplus::StringFormat center;center.SetAlignment(Gdiplus::StringAlignmentCenter);
        g.FillRectangle(&shade,0,0,canvasWidth,canvasHeight);previewWindow(g,180,250,600,210);
        g.DrawString(L"Something went wrong",-1,&title,Gdiplus::RectF(180,280,600,34),&center,&ink);
        const bool recovery=latestNativeRecovery(recoveryDirectory,checkedIdentity()).has_value();
        g.DrawString(recovery?L"Your game was saved just before this point.":L"Choose a save to continue.",-1,&body,Gdiplus::RectF(200,335,560,20),&center,&ink);
        const auto line=actionPrompt(confirmControl)+L" Continue      "+actionPrompt(cancelControl)+L" Title";
        g.DrawString(line.c_str(),-1,&body,Gdiplus::RectF(200,405,560,20),&center,&accentInk);
    }
    if(audioOptionsOpen) {
        Gdiplus::SolidBrush shade(Gdiplus::Color(220,0,0,0)),panel(Gdiplus::Color(255,20,30,44)),accent(Gdiplus::Color(255,155,210,245));
        g.FillRectangle(&shade,0,48,960,576);previewWindow(g,170,145,620,400);
        g.DrawString(L"Audio settings",-1,&heading,Gdiplus::PointF(205,173),&white);
        g.DrawString(L"Soundtrack",-1,&body,Gdiplus::PointF(205,228),&muted);
        g.DrawString(effectiveSoundtrack()==Soundtrack::chiptune?L"<  Chiptune  >":L"<  Original  >",-1,&heading,Gdiplus::PointF(420,222),&accent);
        g.DrawString((L"Volume: "+std::to_wstring(audioVolume)+L"%"+(audioMuted?L"  (muted)":L"")).c_str(),-1,&body,Gdiplus::PointF(205,276),&white);
        g.DrawString(L"Original is used where a Chiptune version is unavailable.",-1,&body,Gdiplus::PointF(205,325),&muted);
        g.DrawString(L"Changing soundtracks restarts the current music when ready.",-1,&body,Gdiplus::PointF(205,351),&muted);
        const auto note=!settingsError.empty()?L"Settings could not be saved. See console for details.":audio && audio->loading()?L"Loading music in the background...":audioSettingsFile.empty()?L"Snapshot settings are temporary.":L"Your audio preferences are saved automatically.";
        g.DrawString(note,-1,&body,Gdiplus::PointF(205,394),&muted);
        g.DrawString(L"Left/Right: soundtrack    +/-: volume    M: mute",-1,&body,Gdiplus::PointF(205,453),&white);
        g.DrawString(gameplayPromptText("{confirm} or {cancel}: return to the game").c_str(),-1,&body,Gdiplus::PointF(205,484),&white);
    }
}
template<class Paint> void writePreviewPng(const std::filesystem::path& path,int width,int height,const Paint& paint) {
    Gdiplus::Bitmap bitmap(width,height,PixelFormat32bppARGB);Gdiplus::Graphics g(&bitmap);
    HDC dc=g.GetHDC();
    if(!dc)throw std::runtime_error("Cannot capture preview pixels");
    try {paint(dc);}
    catch(...) {g.ReleaseHDC(dc);throw;}
    g.ReleaseHDC(dc);
    UINT count=0,size=0;Gdiplus::GetImageEncodersSize(&count,&size);std::vector<std::uint8_t> data(size);
    auto codecs=reinterpret_cast<Gdiplus::ImageCodecInfo*>(data.data());Gdiplus::GetImageEncoders(count,size,codecs);
    for(UINT i=0;i<count;++i) if(wcscmp(codecs[i].MimeType,L"image/png")==0) {
        if(bitmap.Save(path.c_str(),&codecs[i].Clsid,nullptr)!=Gdiplus::Ok) throw std::runtime_error("Snapshot save failed");return;
    }
    throw std::runtime_error("PNG encoder missing");
}
void snapshot(const std::filesystem::path& path,int width,int height) {
    writePreviewPng(path,width,height,[&](HDC dc){PreviewBuffer buffer;buffer.present(dc,width,height,draw);});
}
std::filesystem::path manualIssuesPath(){return saveDirectory.empty()?std::filesystem::path{}:saveDirectory/"debug-tools"/"issue-reports";}
void captureManualIssue(){
    if(!story)throw std::runtime_error("Open a game to capture an issue report.");
    std::ostringstream diagnostic;
    writeStopReport(diagnostic);
    diagnostic<<"State fingerprint="<<storyStateFingerprint(*story)<<"  Field RNG draws="<<story->randomDraws<<'\n';
    try{
        const auto data=checkedReplayData(),assets=checkedAssets();
        diagnostic<<"Game data="<<data<<"  Artwork="<<assets<<'\n';
    }catch(const std::exception&){diagnostic<<"Asset identity unavailable\n";}
    if(story->actors&&story->battleGame.current==3&&!story->fieldSceneReleased){
        const auto& player=story->actors->at(0);
        diagnostic<<"Player layer="<<player[FieldActor::layer]<<" x="<<player[FieldActor::x]<<" y="<<player[FieldActor::y]<<'\n';
        if(story->scene.yesNo.active)diagnostic<<"Waiting for a choice\n";
        else if(story->scene.message.active()||story->scene.sentences.awaitingInput())diagnostic<<"Dialogue is open\n";
        else if(story->loop)if(const auto* wait=story->loop->synchronousWaitDescription())diagnostic<<wait<<'\n';
    }
    if(story->pendingService){
        const auto& request=*story->pendingService;
        diagnostic<<"Pending field service opcode="<<unsigned(request.opcode)<<" event="<<request.location.event<<" block="<<request.location.block<<'\n';
    }
    if(story->battleGame.current==4){
        const auto inspection=inspectDebugBattle(*story,false,stopped);
        diagnostic<<"Battle wait: "<<inspection.wait<<"\nPending actions: "<<inspection.queue<<'\n';
        for(const auto& observation:battleRecent)diagnostic<<observation<<'\n';
    }
    diagnostic<<"\nDisplay settings\n"<<serializeDisplayFile(display.expanded,display.debug,display.fullscreen,display.presentation);
    std::function<void(const std::filesystem::path&)> image;
    if(presentedGameFrame){
        const auto& painted=*presentedGameFrame;
        diagnostic<<"\nPresented image frame="<<painted.frame<<" map="<<painted.map<<" generation="<<painted.generation
            <<" size="<<gameFrameBuffer.width()<<'x'<<gameFrameBuffer.height()<<'\n';
        image=[](const auto& path){writePreviewPng(path,gameFrameBuffer.width(),gameFrameBuffer.height(),[](HDC dc){gameFrameBuffer.copyTo(dc);});};
    }
    const auto report=writeManualIssueBundle(manualIssuesPath(),diagnostic.str(),issueInputs,image);
    frontNotice=std::string(report.screenshot?"Report saved: ":"Diagnostic saved: ")+report.directory.filename().string()+
        " under saves/debug-tools/issue-reports.";
}
LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    try {
        if(message==WM_PAINT) {
            if(story&&(front.playing()||inGameFiles())){
                presentedGameFrame.reset();
                if(paintPreview(window,gameFrameBuffer,draw))presentedGameFrame=PresentedGameFrame{story->frame,story->mapGeneration,story->mapId};
            }else paintPreview(window,windowBuffer,draw);
            return 0;
        }
        if(message==WM_SIZE) {InvalidateRect(window,nullptr,FALSE);return 0;}
        if(message==WM_GETMINMAXINFO) {minimumPreviewTrack(window,*reinterpret_cast<MINMAXINFO*>(lp),debugPanels()?canvasHeight:576);return 0;}
        if(message==WM_DPICHANGED) {resizePreviewForDpi(window,*reinterpret_cast<RECT*>(lp));return 0;}
        if(message==WM_ERASEBKGND) return 1;
        if(message==WM_KEYUP) {const auto key=controls.logicalKey(unsigned(wp));if(key<heldKeys.size())heldKeys[key]=false;return 0;}
        if(message==WM_KILLFOCUS) {heldKeys.fill(false);padKeys.fill(false);return 0;}
        if(message==WM_KEYDOWN||message==WM_SYSKEYDOWN)useKeyboardOrController((lp&logicalControllerInput)!=0);
        if(!mouseInputEnabled) {
            if(message==WM_LBUTTONUP||message==WM_RBUTTONUP||message==WM_MBUTTONUP||message==WM_XBUTTONUP) {
                mouseInputEnabled=true;
                return message==WM_XBUTTONUP?TRUE:0;
            }
            if(message==WM_MOUSEMOVE||message==WM_MOUSEWHEEL)return 0;
        }
        if(fieldConfirmChoice&&front.playing()&&(message==WM_LBUTTONUP||message==WM_RBUTTONUP||message==WM_MOUSEMOVE)){
            if(message==WM_RBUTTONUP)backFromGameplay();
            else if(const auto p=gameUiPoint(short(LOWORD(lp)),short(HIWORD(lp)))){
                const double x=(*p)[0],y=(*p)[1];
                if(x>=fieldChoiceX&&x<fieldChoiceX+fieldChoiceWidth&&y>=fieldChoiceY+4&&y<fieldChoiceY+4+2*fieldChoiceRowHeight){
                    fieldConfirmChoice->row=int((y-fieldChoiceY-4)/fieldChoiceRowHeight);
                    if(message==WM_LBUTTONUP)chooseFieldConfirm();
                }
            }
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_MOUSEWHEEL&&front.playing()&&(fieldConfirmChoice||battleQuickRow>=0))return 0;
        if((message==WM_LBUTTONUP||message==WM_MOUSEMOVE)&&battleQuickRow>=0&&gameMouseReady()){
            const auto pt=gameUiPoint(short(LOWORD(lp)),short(HIWORD(lp)),UiFamily::panel,UiAnchor::topLeft);
            if(pt&&(*pt)[0]>=battleQuickX&&(*pt)[0]<battleQuickX+battleQuickWidth&&
                (*pt)[1]>=battleQuickY+4&&(*pt)[1]<battleQuickY+4+2*battleQuickRowHeight){
                battleQuickRow=int((*pt)[1]-battleQuickY-4)/battleQuickRowHeight;
                if(message==WM_LBUTTONUP)selectBattleQuickRow();
            }
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_MOUSEMOVE && front.playing()) {
            // Debug readout of the inverse scene/UI transforms, and the battle list hover.
            pointer=std::array<int,2>{int(short(LOWORD(lp))),int(short(HIWORD(lp)))};
            if(pointBattle((*pointer)[0],(*pointer)[1],false)||fieldMenuMouse((*pointer)[0],(*pointer)[1],false)||debugPanels())InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_LBUTTONUP && front.playing()) {
            if(gameplayPaused&&inBattle()&&!audioOptionsOpen){setGameplayPaused(false);InvalidateRect(window,nullptr,FALSE);return 0;}
            const int x=short(LOWORD(lp)),y=short(HIWORD(lp));
            if(!gameplayPaused&&!audioOptionsOpen&&(desktopWorldMap||(story&&story->worldMap))){
                if(const auto p=gameUiPoint(x,y)){
                    const auto point=MenuCanvas{{0,0,640,384},menuPanelBounds(lastLayout?&lastLayout->panel:nullptr)}.toSource((*p)[0],(*p)[1]);
                    if(point[0]>=0x200&&point[0]<0x280&&point[1]>=0x158&&point[1]<0x180)backFromGameplay();
                }
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(const auto button=scriptButtonAt(x,y))selectScriptButton(*button);
            else if(!pointBattle(x,y,true)&&!fieldMenuMouse(x,y,true)&&gameMouseReady()) {
                // Elsewhere a click is the confirm key: waiting field text, or a battle with no command menu open.
                if(fieldTextWaiting()||(story->battleGame.current==4&&!story->battleMenuPointable()))advance(true);
            }
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_RBUTTONUP) {
            if(!front.playing())menuKey(window,VK_ESCAPE);
            else if(audioOptionsOpen){audioOptionsOpen=false;updateAudioPause();}
            else if(desktopWorldMap||(gameMouseReady()&&(fieldBackMenu()||story->battleMenuPointable()||battleQuickRow>=0||fieldConfirmChoice||battleRunRequested)))
                backFromGameplay();
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if((message==WM_LBUTTONUP || message==WM_MOUSEMOVE) && inGameFiles()) {
            if(const auto d=gameUiPoint(short(LOWORD(lp)),short(HIWORD(lp)))) {
                const auto p=MenuCanvas{{0,0,640,384},menuPanelBounds(lastLayout?&lastLayout->panel:nullptr)}.toSource((*d)[0],(*d)[1]);
                const int row=saveSceneRowAt(float(p[0])+fileX,float(p[1])+fileY);
                if(row>=0){
                    if(front.row!=row){front.row=row;if(front.page==FrontPage::stopHistory){confirmStopLoad=false;frontNotice.clear();}InvalidateRect(window,nullptr,FALSE);}
                    if(message==WM_LBUTTONUP){activateMenu(window);InvalidateRect(window,nullptr,FALSE);}
                }
            }
            return 0;
        }
        if((message==WM_LBUTTONUP || message==WM_MOUSEMOVE) && !front.playing()) {
            if(front.page==FrontPage::debugScenario&&debugNumber)return 0;
            RECT client{};GetClientRect(window,&client);
            const auto menu=frontMenuSpace(client.right,client.bottom);
            const int px=short(LOWORD(lp)),py=short(HIWORD(lp));
            if(menu.scale>0&&px>=menu.viewport.x&&px<menu.viewport.right()&&py>=menu.viewport.y&&py<menu.viewport.bottom()){
                const auto localX=(px-menu.left())/menu.scale,localY=(py-menu.top())/menu.scale;
                const auto point=menu.placement.toSource(localX,localY);
                const auto x=point[0],y=point[1];
                if(front.page==FrontPage::partyConfig){
                    if(message==WM_LBUTTONUP&&x>=528&&x<738&&y>=14&&y<70)switchPartyConfig(false);
                    else if(x>=10&&x<950&&y>=110&&y<478){
                        const int offset=int(y-110);
                        if(offset%92<70){
                            front.row=offset/92;
                            if(message==WM_LBUTTONUP)activateMenu(window);
                        }
                    }
                    InvalidateRect(window,nullptr,FALSE);return 0;
                }
                if(front.page==FrontPage::windowColors){
                    if(windowColorsPointer(x,y,message==WM_LBUTTONUP))InvalidateRect(window,nullptr,FALSE);
                    return 0;
                }
                if(front.page==FrontPage::retryBookmarks){
                    if(retryName){
                        if(message==WM_LBUTTONUP&&x>=522&&x<887&&y>=310&&y<352){activateMenu(window);InvalidateRect(window,nullptr,FALSE);}
                        return 0;
                    }
                    if(x>=72&&x<477&&y>=190&&y<190+50*int(retryRowsPerPage)){
                        const auto selected=retrySelection/retryRowsPerPage*retryRowsPerPage+std::size_t((y-190)/50);
                        if(message==WM_LBUTTONUP&&selected<retryBookmarks.size()){
                            retrySelection=selected;confirmRetryLoad=false;frontNotice.clear();InvalidateRect(window,nullptr,FALSE);
                        }
                        return 0;
                    }
                }
                int row=-1;
                if(showingSaveScene()){
                    if(!replayStates&&expandedFrontMenu()){
                        const auto file=MenuCanvas{{0,0,640,384},frontContentBounds(menu.placement)}.toSource(localX,localY);
                        row=saveSceneRowAt(float(file[0])+fileX,float(file[1])+fileY);
                    }else row=saveSceneRowAt(float(x),float(y));
                }
                else if(x>=520 && x<890 && y>=frontRowTop()) {
                    const int candidate=int((y-frontRowTop())/frontRowStep());
                    if(candidate<front.rows() && y<frontRowTop()+candidate*frontRowStep()+frontRowStep()-6)row=candidate;
                }
                if(row>=0){
                    if(front.row!=row){
                        front.row=row;
                        if(front.page==FrontPage::retryBookmarks){confirmRetryLoad=false;frontNotice.clear();}
                        if(front.page==FrontPage::stopHistory){confirmStopLoad=false;frontNotice.clear();}
                        InvalidateRect(window,nullptr,FALSE);
                    }
                    if(message==WM_LBUTTONUP){activateMenu(window);InvalidateRect(window,nullptr,FALSE);}
                }
            }
            return 0;
        }
        if(message==WM_MOUSEWHEEL && front.slotList()) {
            const int pages=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA;
            if(pages)front.moveSavePage(-pages,savePageSize());
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_MOUSEWHEEL&&front.page==FrontPage::retryBookmarks&&!retryName&&!retryBookmarks.empty()){
            const int notches=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA;
            retrySelection=std::size_t(std::clamp(std::int64_t(retrySelection)-notches,std::int64_t(0),std::int64_t(retryBookmarks.size()-1)));
            confirmRetryLoad=false;frontNotice.clear();InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_MOUSEWHEEL && gameMouseReady() && scene->helpInput.active) {
            if(scene->helpInput.stage==1){StoryInput input;input.kind=StoryInput::Kind::scroll;input.amount=-GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA*72;
                recordedInput(input);}
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_MOUSEWHEEL && front.playing()) {
            const int notches=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA;
            if(!wheelBattle(notches)&&notches&&gameMouseReady()&&(story->fieldMenu.active()||story->fieldShopOpen()))pulseKey(notches>0?VK_UP:VK_DOWN);
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_CHAR&&front.page==FrontPage::debugScenario&&debugNumber){
            if(wp==8&&!debugNumber->empty())debugNumber->pop_back();
            else if((wp>='0'&&wp<='9'&&debugNumber->size()<11)||(wp=='-'&&debugNumber->empty()))debugNumber->push_back(char(wp));
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_CHAR&&front.page==FrontPage::retryBookmarks&&retryName){
            if(wp==8){
                if(retryNameSelected)retryName->clear();else if(!retryName->empty())retryName->pop_back();
                retryNameSelected=false;
            }else if(wp<127&&retryBookmarkNameCharacter(char(wp))){
                if(retryNameSelected)retryName->clear();
                retryNameSelected=false;
                if(retryName->size()<retryBookmarkNameLimit)retryName->push_back(char(wp));
            }
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_CHAR && (!front.playing() || gameplayPaused || desktopWorldMap || audioOptionsOpen))return 0;
        if(message==WM_CHAR && scene && scene->nameInput.active && scene->nameInput.stage==1) {
            auto text=scene->nameInput.text;
            if(wp==8) {if(!text.empty()) text.pop_back();}
            else if(wp>=33 && wp<127 && text.size()<6)text.push_back(char(wp));else return 0;
            StoryInput input;input.kind=StoryInput::Kind::name;input.text=text;recordedInput(input);
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_TIMER && wp==1) {
            if(pollArtwork())InvalidateRect(window,nullptr,FALSE);
            if(front.page==FrontPage::loading){pumpLoad();InvalidateRect(window,nullptr,FALSE);return 0;}
            pollController(window);
            const bool loading=audio && audio->loading();pollMusic();
            if(front.playing()&&desktopWorldMap&&!gameplayPaused){desktopWorldMap->step(0,[](int){});InvalidateRect(window,nullptr,FALSE);}
            else if(front.playing()&&!paused&&!gameplayPaused&&!audioOptionsOpen&&stopped.empty()) {
                // Game speed: extra simulation steps, each with its own recorded input.
                for(int step=0;step<(fastForward.active()?std::max(SceneFastForward::speed,gameplayOptions.gameSpeed):gameplayOptions.gameSpeed)&&front.playing()&&!paused&&!gameplayPaused&&stopped.empty();++step)advance();
                InvalidateRect(window,nullptr,FALSE);
            }
            else if(audioOptionsOpen || loading || front.page==FrontPage::controls)InvalidateRect(window,nullptr,FALSE);
            return 0;
        }
        if(message==WM_KEYDOWN && !(lp&(1L<<30))) {
            const bool fromController=(lp&logicalControllerInput)!=0;
            if(front.page==FrontPage::controls&&capturingBinding){
                if(!fromController&&wp==VK_ESCAPE&&bindController)capturingBinding=false;
                else if(!fromController&&!bindController&&bindableControlKey(unsigned(wp))){
                    if(controls.bind(bindingRow,unsigned(wp),false)){capturingBinding=false;saveControls();}
                    else frontNotice="That key conflicts with a shared control.";
                }
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            const auto physical=wp;
            if(front.page==FrontPage::retryBookmarks&&retryName){
                if(wp==VK_RETURN||wp==VK_ESCAPE)menuKey(window,wp);
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(!fromController&&front.page==FrontPage::debugScenario&&debugNumber&&(physical==VK_RETURN||physical==VK_ESCAPE)){
                menuKey(window,physical);InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(!fromController)wp=controls.sharedCancelKey(unsigned(wp))&&!fieldDashAvailable()?VK_BACK:controls.logicalKey(unsigned(wp));
            if(display.key(window,wp)){heldKeys.fill(false);return 0;}
            if(presentationKey(window,wp)){if(!display.fullscreen&&wp!=VK_F1)display.applyWindowSize(window);if(wp!=VK_F1)heldKeys.fill(false);return 0;}
            if(wp==VK_F12){
                RECT client{};GetClientRect(window,&client);
                if(client.right<=0||client.bottom<=0)return 0;
                const auto directory=audioSettingsFile.parent_path()/"screenshots";
                std::filesystem::create_directories(directory);
                const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
                snapshot(directory/("ffseraph-"+std::to_string(stamp)+".png"),client.right,client.bottom);
                return 0;
            }
            if(wp==VK_F4&&front.page!=FrontPage::loading&&developerMode()){
                if(front.page==FrontPage::debug||front.page==FrontPage::debugScenario||front.page==FrontPage::storyInspector||front.page==FrontPage::stopHistory||front.page==FrontPage::battleInspector||front.page==FrontPage::retryBookmarks||front.page==FrontPage::checkpointCompare){returnFromMenu();InvalidateRect(window,nullptr,FALSE);return 0;}
                else openDebugTools();
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(!wp&&!(physical==VK_RETURN&&(GetKeyState(VK_CONTROL)&0x8000)))return 0;
            if(!front.playing()){
                if(fromController&&wp==VK_RETURN)suppressPadConfirm=true;
                const bool repeatTab=front.page==FrontPage::partyConfig&&(wp=='Q'||wp=='E')&&(lp&(1L<<30));
                if(wp&&!repeatTab)menuKey(window,wp==VK_BACK?VK_ESCAPE:wp);
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(!gameplayPaused&&!desktopWorldMap&&!audioOptionsOpen&&fieldConfigActive()){
                if(wp=='Q'||wp=='E'){
                    if(!(lp&(1L<<30)))switchPartyConfig(true);InvalidateRect(window,nullptr,FALSE);return 0;
                }
            }
            if(!wp)return 0;
            // Player stop page (Developer mode off): Continue from the last
            // recovery point, or go to the title. The report is already saved.
            if(!stopped.empty()&&!developerMode()){
                if(wp==VK_RETURN||wp==VK_SPACE){
                    if(latestNativeRecovery(recoveryDirectory,checkedIdentity()))beginRecovery(FrontPage::game,0);
                    else{replayStates=false;openMenu(FrontPage::load);}
                }else if(wp==VK_ESCAPE||wp==VK_BACK){front.open(FrontPage::title);refreshRecovery();frontNotice.clear();updateAudioPause();}
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp==VK_F3) {audioOptionsOpen=!audioOptionsOpen;heldKeys.fill(false);updateAudioPause();InvalidateRect(window,nullptr,FALSE);return 0;}
            if(audioOptionsOpen) {
                if(wp==VK_ESCAPE || wp==VK_BACK || wp==VK_RETURN || wp==VK_SPACE) {audioOptionsOpen=false;heldKeys.fill(false);updateAudioPause();}
                else if(wp==VK_LEFT || wp==VK_RIGHT) {
                    setHostSoundtrack(effectiveSoundtrack()==Soundtrack::original?Soundtrack::chiptune:Soundtrack::original);
                } else if(wp=='M') {audioMuted=!audioMuted;if(audio)audio->setMuted(audioMuted);saveAudioOptions();}
                else if(wp==VK_OEM_PLUS || wp==VK_ADD || wp==VK_OEM_MINUS || wp==VK_SUBTRACT) {
                    audioVolume=std::clamp(audioVolume+((wp==VK_OEM_PLUS || wp==VK_ADD)?10:-10),0,100);if(audio)audio->setVolume(audioVolume);saveAudioOptions();
                }
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp=='P'||(gameplayPaused&&inBattle()&&(wp==VK_RETURN||wp==VK_SPACE))){
                if(fromController&&wp==VK_RETURN)suppressPadConfirm=true;
                setGameplayPaused(!gameplayPaused);InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(gameplayPaused)return 0;
            if(desktopWorldMap){
                const unsigned keys=wp==VK_LEFT?0x10000U:wp==VK_RIGHT?0x40000U:wp==VK_UP?0x20000U:
                    wp==VK_DOWN?0x80000U:wp=='Q'?0x80U:wp=='E'?0x200U:
                    wp==VK_RETURN||wp==VK_SPACE?0x100000U:wp==VK_BACK||wp==VK_ESCAPE||wp=='M'?0x400000U:0;
                if(keys&&desktopWorldMap->step(keys,[](int){}))desktopWorldMap.reset();
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp==VK_F10){openMenu(FrontPage::pause);InvalidateRect(window,nullptr,FALSE);return 0;}
            if(fieldConfirmChoice){
                if(wp==VK_UP||wp==VK_DOWN)fieldConfirmChoice->row=1-fieldConfirmChoice->row;
                else if(wp==VK_BACK||wp==VK_ESCAPE)fieldConfirmChoice.reset();
                else if((wp==VK_RETURN||wp==VK_SPACE)&&!(lp&(1L<<30))){
                    if(fromController)suppressPadConfirm=true;
                    chooseFieldConfirm();
                }
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(battleQuickRow>=0&&(wp=='M'||wp==VK_UP||wp==VK_DOWN||wp==VK_BACK||wp==VK_ESCAPE||wp==VK_RETURN||wp==VK_SPACE)){
                if(wp==VK_UP||wp==VK_DOWN)battleQuickRow=1-battleQuickRow;
                else if(wp==VK_RETURN||wp==VK_SPACE){
                    if(fromController)suppressPadConfirm=true;
                    selectBattleQuickRow();
                }else battleQuickRow=-1;
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp==VK_ESCAPE){
                if(fieldBackMenu()){if(!(lp&(1L<<30)))backFromGameplay();}
                else if(story->canOpenFieldMenu()){StoryInput a;a.kind=StoryInput::Kind::fieldMenuRest;a.amount=int(effectiveSoundtrack());recordedInput(a);heldKeys.fill(false);advance();}
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp=='M'){
                if(battleQuickAvailable()){battleQuickRow=0;battleBack.reset();heldKeys.fill(false);padKeys.fill(false);}
                else if(story->fieldShopOpen())pulseKey('M');
                else if(story->scriptButtonsShown()&&std::any_of(story->scene.scriptButtons->begin(),story->scene.scriptButtons->end(),
                    [](const auto& b){return b&&!b->select;})){
                    for(const auto& b:*story->scene.scriptButtons)if(b&&!b->select){selectScriptButton(b->id);break;}
                }else if(stopped.empty()&&story->canOpenFieldMenu()&&story->map.optionDc33&&story->resources.miniMap()){
                    try{desktopWorldMap=story->makeWorldMap();heldKeys.fill(false);padKeys.fill(false);}
                    catch(const std::exception& e){showArtworkNotice(L"World map unavailable. "+wide(e.what()));}
                }
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp=='F'&&story&&gameplayOptions.sceneSkip&&!(scene&&scene->nameInput.active)){
                if(fastForward.active())fastForward.stop();
                else if(!fastForward.start(*story))frontNotice="Fast-forward works in scenes whose dialogue you have already seen.";
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp=='G'&&!(scene&&scene->nameInput.active)){
                gameplayOptions.gameSpeed=stepGameSpeed(gameplayOptions.gameSpeed,1);saveGameplayOptions();
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp==VK_TAB){
                if(story->battleGame.current==3&&story->map.optionDc33)minimapShown=!minimapShown;
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp==VK_BACK){
                if(!(lp&(1L<<30)))backFromGameplay();
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            // F5/F6: the native Game Files, as on Linux (H3). Replay States
            // (*.ffs) stay loadable from the title's Load State; nothing writes new ones.
            if(wp==VK_F5){
                const auto why=inBattle()?std::string("Saving is unavailable in battle."):nativeSaveBlocker(*story);
                if(why.empty()){replayStates=false;openMenu(FrontPage::save,FrontPage::game);}else showArtworkNotice(wideSaveLabel(why));
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp==VK_F6){replayStates=false;openMenu(FrontPage::load,FrontPage::game);InvalidateRect(window,nullptr,FALSE);return 0;}
            if((wp==VK_RETURN||wp==VK_SPACE)&&fieldDashAvailable()&&story->confirmScriptButton()){
                if(!(lp&(1L<<30)))vehicleConfirm();
                if(fromController)suppressPadConfirm=true;
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if((wp==VK_RETURN||wp==VK_SPACE)&&(fieldBackMenu()||story->battleMenuPointable()||scene->nameInput.active)){
                if(!(lp&(1L<<30))){
                    if(fromController)suppressPadConfirm=true;
                    heldKeys[VK_RETURN]=heldKeys[VK_SPACE]=padKeys[VK_RETURN]=false;
                    advance(true);
                }
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(!fromController&&wp<heldKeys.size()) heldKeys[wp]=true;
            const auto fm=story->fieldMenu.state.view();const bool equip=story->fieldMenu.equipmentEnabled&&fm.i32(0x10)==5;
            const bool memberKey=(wp=='Q'||wp=='E')&&(choosingFieldMember()||fm.i32(0x10)==6||
                (story->fieldMenu.magicEnabled&&fm.i32(0x10)==4&&fm.i32(0x40)<=1)||
                (equip&&(fm.i32(0x40)==1||fm.i32(0x40)==10)));
            const bool sortKey=equip&&wp=='S';
            const bool automaticKey=equip&&story->fieldMenu.equipmentAutoEnabled&&(fm.i32(0x40)==1||fm.i32(0x40)==10)&&(wp=='O'||wp=='R');
            if(story->fieldMenu.active() && (wp==VK_UP || wp==VK_DOWN || wp==VK_LEFT || wp==VK_RIGHT || memberKey || sortKey || automaticKey)){advance();InvalidateRect(window,nullptr,FALSE);return 0;}
            if(story->fieldShopOpen()&&(wp==VK_UP||wp==VK_DOWN||wp==VK_LEFT||wp==VK_RIGHT)){
                advance();InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(story->chapterGateVisible()&&(wp==VK_UP||wp==VK_DOWN)){advance();InvalidateRect(window,nullptr,FALSE);return 0;}
            if(story->clearSave&&!story->clearSaveAwaitingResult()&&(wp==VK_UP||wp==VK_DOWN)){advance();InvalidateRect(window,nullptr,FALSE);return 0;}
            if(story->worldMap&&(wp==VK_UP||wp==VK_DOWN||wp==VK_LEFT||wp==VK_RIGHT||wp=='Q'||wp=='E')){advance();InvalidateRect(window,nullptr,FALSE);return 0;}
            if((scene->yesNo.active||scene->helpInput.active)&&(wp==VK_UP||wp==VK_DOWN||wp==VK_LEFT||wp==VK_RIGHT)){
                advance();InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp==VK_F2 && scene->nameInput.active) {StoryInput input;input.kind=StoryInput::Kind::restore;recordedInput(input);advance();InvalidateRect(window,nullptr,FALSE);return 0;}
            if(scene->nameInput.active && wp>=33 && wp<127 && wp!=VK_RETURN && wp!=VK_SPACE)return 0;
            if(wp=='B' && battleArtAssets && battleStop()) {battleArt=!battleArt;retainStopReport();}
            else if(wp=='N') {paused=true;advance();if(audio)audio->pause(true);}
            else if(!scene->nameInput.active && (wp==VK_OEM_PLUS || wp==VK_ADD || wp==VK_OEM_MINUS || wp==VK_SUBTRACT)) {
                audioVolume=std::clamp(audioVolume+((wp==VK_OEM_PLUS || wp==VK_ADD)?10:-10),0,100);if(audio)audio->setVolume(audioVolume);saveAudioOptions();
            }
            else if(wp==VK_RETURN || wp==VK_SPACE) advance(true);
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_DESTROY) {flushSeen();audio.reset();windowBuffer.reset();gameFrameBuffer.reset();PostQuitMessage(0);return 0;}
    } catch(const std::exception& e) {if(front.playing()){stopped=e.what();paused=true;retainStopReport();}else frontNotice=e.what();std::cerr<<e.what()<<'\n';}
    return DefWindowProcW(window,message,wp,lp);
}
struct MenuRatio {const char* suffix;const char* aspect;int width,height;};
static constexpr MenuRatio menuRatios[]{
    {"16x9","16:9",1920,1080},{"4x3","4:3",1280,960},{"5x4","5:4",1280,1024}};
void selectMenuRatio(const MenuRatio& ratio){
    display.debug=false;
    display.presentation.mode=PresentationMode::adaptive;
    display.presentation.uiLayout=UiLayoutMode::adaptive;
    display.presentation.uiScalePercent=100;
    parseAspect(ratio.aspect,display.presentation);
}
void captureMenuRatios(const std::filesystem::path& directory,const std::string& name){
    const auto previous=display.presentation;
    const bool debug=display.debug;
    const auto state=storyStateFingerprint(*story);
    for(const auto& ratio:menuRatios){
        selectMenuRatio(ratio);
        snapshot(directory/(name+"-"+ratio.suffix+".png"),ratio.width,ratio.height);
    }
    display.presentation=previous;display.debug=debug;
    if(storyStateFingerprint(*story)!=state||!stopped.empty())throw std::runtime_error("Aspect captures changed gameplay at "+name);
}
void frontendTest(HWND window,const std::filesystem::path& directory,const std::filesystem::path& alternateAssets) {
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    const auto key=[&](WPARAM code){SendMessageW(window,WM_KEYDOWN,code,0);SendMessageW(window,WM_KEYUP,code,0);};
    const auto tick=[&]{SendMessageW(window,WM_TIMER,1,0);};
    const auto click=[&](LPARAM point){SendMessageW(window,WM_LBUTTONUP,0,point);};
    const auto mouseAction=[&](LPARAM point){if(!mouseInputEnabled)click(point);click(point);};
    // Replay States (*.ffs) are regression evidence only (H3): no key or menu
    // writes them any more, so this test opens their lists directly.
    const auto openReplay=[&](FrontPage page){replayStates=true;openMenu(page);InvalidateRect(window,nullptr,FALSE);};
    const auto loadPoint=MAKELPARAM(580,268);
    const int initialRow=front.row;
    SendMessageW(window,WM_MOUSEMOVE,0,loadPoint);
    check(!mouseInputEnabled&&front.row==initialRow,"Mouse movement took focus at startup");
    click(loadPoint);
    check(mouseInputEnabled&&front.page==FrontPage::title&&front.row==initialRow,"First click must only enable mouse");
    handleController(window,XINPUT_GAMEPAD_DPAD_DOWN);handleController(window,0);
    const int controllerRow=front.row;
    SendMessageW(window,WM_MOUSEMOVE,0,MAKELPARAM(580,214));
    check(!mouseInputEnabled&&front.row==controllerRow,"Mouse movement overrode controller navigation");
    front.row=initialRow;
    display.file=directory/"display.cfg";
    key(VK_F8);key(VK_F9);key(VK_F11);
    PreviewDisplay displayPreferences;displayPreferences.file=display.file;displayPreferences.load();
    check(displayPreferences.expanded && !displayPreferences.debug && displayPreferences.fullscreen,"Display preferences did not persist independently");
    key(VK_F11);key(VK_F9);key(VK_F8);
    check(!story && front.page==FrontPage::title,"Interactive startup did not remain at title");
    {
        FieldStoryRuntime source(root);configureStory(source);
        source.scene.eventMode->next=0x10000;
        source.scene.mapChange->load=std::array<std::int32_t,6>{2011,0,1,1,0,0};
        StoryCaptureConfig cfg;cfg.directory=directory/"field-recovery";cfg.assets=root;cfg.nativeRecovery=true;
        StoryCapture capture(cfg);capture.startNativeSession();capture.succeeded(source,{});capture.flush();
        recoveryDirectory=cfg.directory;refreshRecovery();
        check(front.hasRecovery,"Title recognizes a committed native recovery");
        front.row=front.rows()-3;key(VK_RETURN);check(front.page==FrontPage::loading,"Title opens recovery directly");
        tick();check(nativeSession&&front.playing()&&story&&story->mapId==2011&&story->frame==source.frame+1,
            "Recovery loads its pending destination in one native step");
        snapshot(directory/"field-recovery.png",960,736);
        check(stopped.empty(),"Recovered Map 2011 drew successfully");
        const auto fieldState=storyStateFingerprint(*story);
        key(VK_F4);front.row=front.rows()-storyInspectorFromEnd;key(VK_RETURN);
        check(front.page==FrontPage::storyInspector&&storyInspection.location.find("Map 2011")!=std::string::npos,
            "F4 Story Inspector did not inspect the live recovered field");
        tick();snapshot(directory/"story-inspector.png",960,736);
        key(VK_ESCAPE);key(VK_ESCAPE);
        check(front.playing()&&storyStateFingerprint(*story)==fieldState,"Story Inspector changed the current game");
        audio.reset();story.reset();scene=nullptr;nativeSession=false;
        recoveryDirectory.clear();front={};refreshQuickSave();
    }
    check(saveLocationName(1005)=="Crystal Temple 5F"&&saveLocationName(2014)=="Crystal Temple 2F"&&
        saveLocationName(1)=="World Map","Save labels use the retail map headers and the unnamed world-map fallback");
    check(saveLocationName(1005,170)=="Crystal Temple 2F"&&saveLocationName(1005,32767)=="Crystal Temple 5F",
        "A saved banner ID takes precedence over the header when it names a location");
    for(int i=0;i<5;++i)tick();check(!story,"Title timer started a game");
    snapshot(directory/"title.png",960,736);snapshot(directory/"title-large.png",1280,1000);
    key(VK_DOWN);key(VK_DOWN);key(VK_RETURN);check(front.page==FrontPage::options,"Title Options did not open");
    key(VK_RIGHT);key(VK_DOWN);key(VK_LEFT);key(VK_DOWN);key(VK_RETURN);
    const auto preferences=loadAudioPreferences(audioSettingsFile);
    check(preferences.soundtrack==Soundtrack::chiptune && preferences.volume==40 && preferences.muted,"Title options did not persist");
    snapshot(directory/"options.png",960,736);
    front.row=5;key(VK_RETURN);check(front.page==FrontPage::windowColors,"Title Options did not open Window Colors");
    key(VK_RIGHT);check(windowColors.preset==WindowPreset::android,"Android window preset missing");
    snapshot(directory/"window-colors-android.png",960,736);
    handleController(window,XINPUT_GAMEPAD_DPAD_RIGHT);handleController(window,0);
    check(windowColors.preset==WindowPreset::mobile,"Controller did not select the Mobile window preset");
    snapshot(directory/"window-colors-mobile.png",960,736);
    key(VK_DOWN);key(VK_LEFT);key(VK_DOWN);key('E');
    check(windowColors.preset==WindowPreset::custom&&windowColorCorner==3&&windowColors.corners()[3]==0x111058&&
        windowColors.corners()[2]==0x101058,"Editing a corner changed the preset or a neighboring corner");
    mouseAction(MAKELPARAM(colorSliderX+colorSliderWidth,colorRowY+3*colorRowHeight+24));
    check(windowColors.corners()[3]==0x11ff58,"Mouse did not set the green slider's exact upper bound");
    snapshot(directory/"window-colors-custom.png",960,736);
    snapshot(directory/"window-colors-custom-wide.png",1280,720);
    snapshot(directory/"window-colors-custom-4x3.png",1280,960);
    snapshot(directory/"window-colors-custom-5x4.png",1280,1024);
    WindowColors restoredColors;restoredColors.file=windowColors.file;
    check(restoredColors.load()&&restoredColors.preset==WindowPreset::custom&&restoredColors.custom==windowColors.custom,
        "Window colors did not persist independently of the save");
    key(VK_SHIFT);check(front.page==FrontPage::options&&front.row==5,"Window Colors did not return to its Options row");
    front.row=6;key(VK_RETURN);check(front.page==FrontPage::gameplay&&gameplayOptions.gameSpeed==1,"Options did not open Gameplay at normal speed");
    key(VK_RIGHT);check(gameplayOptions.gameSpeed==2&&loadGameplayPreferences(gameplaySettingsFile).gameSpeed==2,"Game speed did not persist");
    snapshot(directory/"gameplay.png",960,736);
    key(VK_LEFT);check(gameplayOptions.gameSpeed==1,"Game speed did not return to normal");
    key(VK_DOWN);key(VK_RIGHT);check(gameplayOptions.resumeOnLaunch&&loadGameplayPreferences(gameplaySettingsFile).resumeOnLaunch,"Resume on launch did not persist");
    key(VK_LEFT);check(!gameplayOptions.resumeOnLaunch,"Resume on launch did not turn off");
    key(VK_DOWN);key(VK_LEFT);check(gameplayOptions.encounters==2&&loadGameplayPreferences(gameplaySettingsFile).encounters==2,"Encounters Off did not persist");
    key(VK_RIGHT);check(gameplayOptions.encounters==0,"Encounters did not return to Normal");
    key(VK_SHIFT);check(front.page==FrontPage::options&&front.row==6,"Gameplay did not return to its Options row");
    windowColors.preset=WindowPreset::seraph;saveWindowColors();
    const int optionsRow=front.row;
    const auto footerPoint=MAKELPARAM(560,frontRowsBottom()+10);
    check(!mouseInputEnabled,"Keyboard navigation did not disable the mouse");
    SendMessageW(window,WM_MOUSEMOVE,0,footerPoint);click(footerPoint);
    check(front.page==FrontPage::options&&front.row==optionsRow,"Options footer selected or activated a row");
    SendMessageW(window,WM_LBUTTONUP,0,MAKELPARAM(560,frontRowsBottom()-frontRowStep()/2));
    check(front.page==FrontPage::title,"Clicking the Options Back row did not return to the title");
    openControls(FrontPage::title);key(VK_DOWN);key(VK_RETURN);key('K');
    check(controls.logicalKey('K')==VK_DOWN&&controls.logicalKey(VK_DOWN)==0,"Rebound keyboard action");
    DesktopControls persisted;persisted.file=controls.file;
    check(persisted.load()&&persisted.keys==controls.keys,"Controls persisted outside the save");
    check(persisted.keys[dashControl]==VK_SHIFT&&persisted.pad[dashControl]==XINPUT_GAMEPAD_B&&
        persisted.keys[cancelControl]==VK_SHIFT&&persisted.pad[partyMenuControl]==XINPUT_GAMEPAD_X&&
        persisted.pad[shopModeControl]==XINPUT_GAMEPAD_Y,
        "Console defaults must share B between cancel and Dash and put the party menu on X");
    check(!persisted.bind(dashControl,XINPUT_GAMEPAD_Y,true),"Dash must check every action on the shared secondary button");
    {
        DesktopControls legacy;legacy.file=directory/"legacy-controls.cfg";
        auto old=controls;
        old.pad[partyMenuControl]=XINPUT_GAMEPAD_START;old.pad[sortControl]=XINPUT_GAMEPAD_Y;
        std::swap(old.pad[4],old.pad[7]); // Legacy player had assigned LB to Confirm.
        std::ofstream out(legacy.file);out<<"FFSERAPH_CONTROLS_1 1\n";
        for(int i=0;i<dashControl;++i)out<<old.keys[i]<<' '<<old.pad[i]<<'\n';
        out.close();
        const DesktopControls defaults;
        check(legacy.load()&&legacy.migrated&&legacy.keys==defaults.keys&&legacy.pad==defaults.pad,
            "Older bindings did not switch to the new console defaults");
    }
    bindingRow=dashControl;key(VK_RETURN);key('D');
    check(controls.logicalKey('D')==VK_SHIFT&&controls.logicalKey(VK_SHIFT)==VK_BACK,"Dash remaps separately on keyboard");
    key(VK_RIGHT);key(VK_RETURN);
    handleController(window,XINPUT_GAMEPAD_A);
    check(capturingBinding&&!frontNotice.empty()&&controls.pad[dashControl]==XINPUT_GAMEPAD_B,
        "Dash capture accepted a conflicting field button");
    handleController(window,XINPUT_GAMEPAD_RIGHT_SHOULDER);handleController(window,0);
    check(!capturingBinding&&persisted.load()&&persisted.keys[dashControl]=='D'&&
        persisted.pad[dashControl]==XINPUT_GAMEPAD_RIGHT_SHOULDER&&persisted.pad[8]==XINPUT_GAMEPAD_RIGHT_SHOULDER,
        "Dash controller preference did not persist independently of the menu action");
    bindingRow=confirmControl;key(VK_RETURN);
    handleController(window,XINPUT_GAMEPAD_X);
    handleController(window,XINPUT_GAMEPAD_X);
    check(!capturingBinding&&bindingRow==confirmControl&&actionPrompt(confirmControl)==L"X"&&
        actionPrompt(partyMenuControl)==L"A"&&actionPrompt(shopModeControl)==L"Y",
        "Holding a newly captured Confirm reactivated the menu or retained a stale prompt");
    handleController(window,0);
    handleController(window,XINPUT_GAMEPAD_X);
    check(capturingBinding,"Remapped Confirm did not rearm after release");
    handleController(window,0);key(VK_ESCAPE);
    key(VK_LEFT);bindingRow=controlCount-2;key(VK_RETURN);key('H');
    const bool previousFullscreen=display.fullscreen;
    key(VK_F11);check(display.fullscreen==previousFullscreen,"Old fullscreen key still dispatched after remap");
    key('H');check(display.fullscreen!=previousFullscreen,"Remapped fullscreen shortcut did not dispatch");
    key('H');check(display.fullscreen==previousFullscreen,"Remapped fullscreen shortcut could not restore the window");
    snapshot(directory/"controls.png",960,736);
    bindingRow=controlCount+1;key(VK_RETURN);check(controls.logicalKey(VK_DOWN)==VK_DOWN,"Controls restored defaults");
    key(VK_ESCAPE);check(front.page==FrontPage::title,"Controls returned to its caller");
    mouseAction(loadPoint);check(front.page==FrontPage::load,"Mouse Load Game did not open");
    key(VK_F3);key(VK_ESCAPE);check(front.page==FrontPage::load && front.back==FrontPage::title,"Nested Options lost Load Game's return page");
    key(VK_RETURN);check(!frontNotice.empty() && !story,"Empty slot started a game");snapshot(directory/"load-empty.png",960,736);key(VK_ESCAPE);
    key(VK_RETURN);check(story && front.playing() && story->frame==0,"New Game did not start the actual runtime");
    key(VK_SHIFT);check(!heldKeys[VK_SHIFT]&&story->frame==0,"Shift started dashing during a scripted scene");
    const auto openingState=storyStateFingerprint(*story);
    key('P');tick();key(VK_RETURN);
    check(gameplayPaused&&story->frame==0&&storyStateFingerprint(*story)==openingState,
        "Keyboard pause allowed time or confirmation to advance gameplay");
    handleController(window,XINPUT_GAMEPAD_START);
    check(!gameplayPaused,"Controller Start did not resume keyboard pause");
    handleController(window,XINPUT_GAMEPAD_START);
    check(!gameplayPaused,"Holding Start repeated its pause action");
    handleController(window,0);handleController(window,XINPUT_GAMEPAD_START);handleController(window,0);
    check(gameplayPaused&&story->frame==0,"Controller did not pause gameplay");
    key('P');check(!gameplayPaused,"Keyboard did not resume controller pause");
    handleController(window,XINPUT_GAMEPAD_LEFT_SHOULDER);
    check(!heldKeys[VK_SHIFT]&&!padKeys[VK_SHIFT]&&padKeys['Q']&&story->frame==0,
        "Default left bumper should select the previous member without dashing");
    handleController(window,0);
    check(!padKeys[VK_SHIFT]&&!padKeys['Q'],"Releasing left bumper left a stale held action");
    for(int i=0;i<533;++i)tick();const auto savedFrame=story->frame;const auto savedState=storyStateFingerprint(*story);
    {
        InvalidateRect(window,nullptr,FALSE);SendMessageW(window,WM_PAINT,0,0);
        check(presentedGameFrame&&presentedGameFrame->frame==savedFrame,"Issue capture needs the actual presented frame");
        const auto expected=directory/"issue-source.png";
        writePreviewPng(expected,gameFrameBuffer.width(),gameFrameBuffer.height(),[](HDC dc){gameFrameBuffer.copyTo(dc);});
        const auto beforeInputs=journal.ticks;
        key(VK_F4);InvalidateRect(window,nullptr,FALSE);SendMessageW(window,WM_PAINT,0,0);
        front.row=front.rows()-manualIssueFromEnd;key(VK_RETURN);
        check(frontNotice.find("Report saved:")==0,"Manual issue action did not write a local bundle");
        const auto bundle=std::filesystem::directory_iterator(manualIssuesPath())->path();
        check(Bytes::load(bundle/"screen.png").data==Bytes::load(expected).data,
            "Manual issue screenshot must match the displayed game and exclude Debug Tools");
        const auto details=Bytes::load(bundle/"diagnostic.txt");
        const std::string report(details.data.begin(),details.data.end());
        const auto inputs=Bytes::load(bundle/"recent-inputs.csv");
        check(report.find("Presented image frame="+std::to_string(savedFrame))!=std::string::npos&&
            report.find("State fingerprint="+std::to_string(savedState))!=std::string::npos&&
            std::count(inputs.data.begin(),inputs.data.end(),'\n')==241,"Manual issue report has missing frame or input evidence");
        key(VK_ESCAPE);
        check(front.playing()&&storyStateFingerprint(*story)==savedState&&journal.ticks==beforeInputs&&stopped.empty(),
            "Manual capture must preserve gameplay, input and stop state");
    }
    {
        StoryCaptureConfig cfg;cfg.directory=directory/"stop-history";cfg.assets=root;cfg.layout=layoutFingerprint();cfg.knownAssets=checkedAssets();
        cfg.legacyReplayStates=true; // Stop History must still read the historical .ffs bundles.
        StoryCapture capture(cfg);capture.startSession(*story,journal,storySeed);
        capture.stopped(*story,journal,"Frontend stop test",StoryStopKind::display,"sample diagnostic");capture.flush();
        recoveryDirectory=cfg.directory;
        key(VK_F4);front.row=front.rows()-stopHistoryFromEnd;key(VK_RETURN);
        check(front.page==FrontPage::stopHistory&&stopHistory.size()==1&&stopHistory.front().prefix==DebugStopBundle::Prefix::legacy,
            "Stop History should list the completed pre-stop replay");
        key(VK_DOWN);key(VK_RETURN);key(VK_RIGHT);
        check(stopHistory.size()==2&&stopHistory.at(selectedStop).pinned,"Stop History did not retain or display a pinned bundle");
        snapshot(directory/"stop-history.png",960,736);
        key(VK_UP);key(VK_RETURN);
        check(front.page==FrontPage::stopHistory&&confirmStopLoad&&storyStateFingerprint(*story)==savedState,
            "Recovery must wait for confirmation before replacing the game");
        key(VK_RETURN);
        for(int i=0;i<100&&front.page==FrontPage::loading;++i)tick();
        check(front.playing()&&paused&&storyStateFingerprint(*story)==savedState,
            "Pinned pre-stop replay did not publish the exact paused state");
        paused=false;updateAudioPause();recoveryDirectory.clear();
    }
    key(VK_F5);
    check((front.page==FrontPage::save&&!replayStates&&front.back==FrontPage::game)||(front.playing()&&!nativeSaveBlocker(*story).empty()),
        "F5 did not open the native Game Files");
    if(!front.playing()){key(VK_ESCAPE);check(front.playing(),"Native Save Back did not return to the game");}
    key(VK_F6);check(front.page==FrontPage::load&&!replayStates&&front.back==FrontPage::game,"F6 did not open the native Game Files");
    key(VK_ESCAPE);check(front.playing(),"Native Load Back did not return to the game");
    openReplay(FrontPage::save);check(front.page==FrontPage::save,"Replay State save list did not open");tick();check(story->frame==savedFrame,"Save menu advanced gameplay");
    key(VK_RETURN);check(saveSlots[0].valid,"Save Game did not write slot one");const auto original=Bytes::load(slotPath(0)).data;
    stopped="Test display error";bool rejected=false;try{saveSlot(0);}catch(const std::exception&){rejected=true;}stopped.clear();
    check(rejected && Bytes::load(slotPath(0)).data==original,"Display failure was written as a resumable game");
    key(VK_DOWN);key(VK_RETURN);key(VK_DOWN);key(VK_RETURN);
    check(saveSlots[1].valid && saveSlots[2].valid && Bytes::load(slotPath(0)).data==original,"Slots are not independent");
    const auto normalTwo=Bytes::load(slotPath(1)).data,normalThree=Bytes::load(slotPath(2)).data;
    key(VK_DOWN);key(VK_RETURN);
    check(saveSlots[3].valid&&slotPath(3).filename()=="slot-4-normal.ffs"&&slotPath(debugSaveSlot).filename()=="slot-4.ffs",
        "Normal Save 4 must use a distinct file from the existing Debug save");
    const auto normalFour=Bytes::load(slotPath(3)).data;
    for(int i=0;i<5;++i)key(VK_RIGHT);
    check(front.firstSaveRow()==25&&front.row==25,"Right should reveal slots 26 through 30");
    const auto lastSlotPoint=MAKELPARAM(saveListX+40,saveListY+4*saveRowStep+18);
    mouseAction(lastSlotPoint);
    check(front.row==29&&saveSlots[29].valid,"Clicking the last row did not save to slot 30");
    const auto normalThirty=Bytes::load(slotPath(29)).data;
    snapshot(directory/"save-slot-30.png",960,736);
    key(VK_RETURN);check(front.page==FrontPage::overwrite&&front.row==1,"Slot 30 overwrite should keep the existing file by default");
    key(VK_RETURN);check(front.page==FrontPage::save&&front.row==29&&Bytes::load(slotPath(29)).data==normalThirty,
        "Slot 30 overwrite cancel must restore the selected page and file");
    key(VK_DOWN);key(VK_RETURN);check(front.page==FrontPage::save&&!saveSlots[debugSaveSlot].exists&&!frontNotice.empty(),"Ordinary game replaced the reserved debug slot");
    const auto profile=story->debugProfile;story->debugProfile=1;bool debugRejected=false;
    try{saveSlot(0);}catch(const std::exception&){debugRejected=true;}story->debugProfile=profile;
    check(debugRejected&&Bytes::load(slotPath(0)).data==original&&Bytes::load(slotPath(1)).data==normalTwo&&Bytes::load(slotPath(2)).data==normalThree,"Debug save changed a normal player slot");
    key(VK_END);key(VK_RETURN);check(front.page==FrontPage::pause,"Save list Back row did not return to pause");key(VK_RETURN);openReplay(FrontPage::save);front.row=0;frontNotice.clear();
    snapshot(directory/"save.png",960,736);key(VK_RETURN);check(front.page==FrontPage::overwrite && front.row==1,"Overwrite did not default to keeping the save");
    key(VK_RETURN);check(Bytes::load(slotPath(0)).data==original,"Cancelling overwrite changed a save");
    key(VK_RETURN);key(VK_UP);key(VK_RETURN);check(readStoryCheckpoint(slotPath(0)).state==savedState,"Overwrite lost current state");
    key(VK_ESCAPE);key(VK_ESCAPE);check(front.playing(),"Save Back did not return through pause");
    for(int i=0;i<10;++i)tick();openReplay(FrontPage::load);
    key(VK_END);
    SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0);
    check(front.row==front.rows()-1,"Mouse wheel overrode keyboard navigation");
    click(lastSlotPoint);
    SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),0);
    check(front.row==25,"Mouse wheel did not return to the last numbered page");
    SendMessageW(window,WM_LBUTTONUP,0,lastSlotPoint);
    check(front.page==FrontPage::loading && replay,"Load Game did not start a candidate");
    const auto liveState=storyStateFingerprint(*story);auto* live=story.get();snapshot(directory/"loading.png",960,736);
    key(VK_ESCAPE);check(!replay && front.row==29 && story.get()==live && storyStateFingerprint(*story)==liveState,"Cancel lost the selected slot or replaced the current session");
    key(VK_RETURN);unsigned polls=0;while(front.page==FrontPage::loading && polls++<10000)tick();
    check(front.playing() && story->frame==savedFrame && storyStateFingerprint(*story)==savedState,"Load Game did not resume saved gameplay");
    snapshot(directory/"loaded.png",960,736);
    key(VK_F3);tick();check(story->frame==savedFrame,"In-game audio options advanced gameplay");key(VK_ESCAPE);
    key(VK_F10);for(int i=0;i<4;++i)key(VK_DOWN);key(VK_RETURN);check(front.page==FrontPage::title && front.hasGame,"Pause Title Screen lost Resume");
    tick();check(story->frame==savedFrame,"Title advanced retained game");
    mouseAction(MAKELPARAM(580,400));check(front.playing(),"Mouse Resume did not return to game");
    openReplay(FrontPage::load);
    {std::ofstream broken(slotPath(1));broken<<"damaged";}refreshSlots();front.row=1;key(VK_RETURN);
    check(front.page==FrontPage::load && storyStateFingerprint(*story)==savedState,"Broken save changed live game");
    front.row=0;{auto c=readStoryCheckpoint(slotPath(0));c.state^=1;writeStoryCheckpoint(slotPath(0),c);}key(VK_RETURN);
    polls=0;while(front.page==FrontPage::loading && polls++<10000)tick();
    check(front.page==FrontPage::load && !frontNotice.empty() && storyStateFingerprint(*story)==savedState,"Failed verification replaced current session");
    if(!debugTestCheckpoint.empty()) {
        // The earlier rejection probes deliberately damaged normal test slots.
        // Preserve their exact current bytes through the genuine debug workflow.
        const auto beforeOne=Bytes::load(slotPath(0)).data,beforeTwo=Bytes::load(slotPath(1)).data,beforeThree=Bytes::load(slotPath(2)).data;
        const auto unchanged=[&]{check(Bytes::load(slotPath(0)).data==beforeOne&&Bytes::load(slotPath(1)).data==beforeTwo&&Bytes::load(slotPath(2)).data==beforeThree&&
            Bytes::load(slotPath(3)).data==normalFour&&Bytes::load(slotPath(29)).data==normalThirty,"Debug workflow changed a normal slot");};
        const auto loaded=[&]{unsigned n=0;while(front.page==FrontPage::loading&&n++<10000)tick();check(front.playing()&&story,"Debug workflow load failed");};
        const auto debugParty=[&]{const auto ids=story->scene.partyMembers->ids();check(story->debugProfile==1&&ids[0]==0&&ids[1]==4&&std::all_of(ids.begin()+2,ids.end(),[](int id){return id==-1;}),"Genuine debug load lost the Sol/Nacht party or profile");};
        const auto openLoad=[&]{openReplay(FrontPage::load);check(front.page==FrontPage::load&&replayStates,"Debug workflow could not open Replay States");};
        std::filesystem::copy_file(debugTestCheckpoint,slotPath(debugSaveSlot),std::filesystem::copy_options::overwrite_existing);refreshSlots();front.row=debugSaveSlot;frontNotice.clear();
        check(saveSlots[debugSaveSlot].exists&&saveSlots[debugSaveSlot].valid&&saveSlots[debugSaveSlot].debug&&saveSlots[debugSaveSlot].label.find("Debug")!=std::string::npos,"Genuine fourth-slot debug metadata missing");snapshot(directory/"debug-load-slots.png",960,736);
        key(VK_RETURN);loaded();debugParty();const auto debugState=storyStateFingerprint(*story);snapshot(directory/"debug-loaded.png",960,736);unchanged();
        openReplay(FrontPage::save);front.row=0;key(VK_RETURN);check(front.page==FrontPage::save&&!frontNotice.empty(),"Genuine debug session offered a normal-slot overwrite");unchanged();
        front.row=debugSaveSlot;key(VK_RETURN);check(front.page==FrontPage::overwrite&&front.row==1,"Debug overwrite must initially keep the existing save");key(VK_UP);key(VK_RETURN);
        const auto written=readStoryCheckpoint(slotPath(debugSaveSlot));check(front.page==FrontPage::save&&saveSlots[debugSaveSlot].valid&&saveSlots[debugSaveSlot].debug&&written.state==debugState,"Genuine debug save did not persist its exact state");unchanged();
        key(VK_ESCAPE);key(VK_ESCAPE);openReplay(FrontPage::load);check(front.page==FrontPage::load,"Debug save Back lost Replay State navigation");front.row=debugSaveSlot;key(VK_RETURN);loaded();debugParty();check(storyStateFingerprint(*story)==debugState,"Genuine saved debug slot did not replay exactly");unchanged();
        check(fieldDashAvailable(),"Debug checkpoint must start in controllable field");
        SendMessageW(window,WM_KEYDOWN,VK_SHIFT,0);
        check(heldKeys[VK_SHIFT],"Holding Shift did not arm field dash");
        key(VK_ESCAPE);for(int i=0;i<15;++i)tick();
        check(story->fieldMenu.active(),"Esc did not open the field party menu");
        SendMessageW(window,WM_KEYDOWN,VK_SHIFT,1L<<30);
        check(story->fieldMenu.active(),"Holding Dash cancelled a newly opened party menu");
        SendMessageW(window,WM_KEYUP,VK_SHIFT,0);key(VK_SHIFT);
        for(int i=0;i<15;++i)tick();
        check(fieldDashAvailable(),"Shift did not close the field party menu");
        handleController(window,XINPUT_GAMEPAD_B);
        check(padKeys[VK_SHIFT]&&!padKeys[VK_BACK],"Holding B did not arm field dash");
        handleController(window,XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_X);
        for(int i=0;i<15;++i)tick();
        check(story->fieldMenu.active(),"X did not open the field party menu");
        handleController(window,0);handleController(window,XINPUT_GAMEPAD_B);handleController(window,0);
        for(int i=0;i<15;++i)tick();
        check(fieldDashAvailable(),"B did not close the field party menu");
        // Enable the map display on this disposable field fixture. The save on disk remains unchanged.
        story->map.optionDc33=true;
        story->resources.loadMiniMap(story->map,story->chipAttributes,fieldConstants);
        const auto mapState=storyStateFingerprint(*story);const auto mapTicks=journal.ticks;
        key(VK_TAB);check(!minimapShown,"Keyboard did not hide the minimap");
        handleController(window,XINPUT_GAMEPAD_BACK);handleController(window,0);
        check(minimapShown,"Controller did not show the minimap");
        key('M');check(desktopWorldMap.has_value(),"M did not open the world map");
        tick();key('E');check(desktopWorldMap->zoom[0]>1.f,"Keyboard map zoom did not dispatch");
        handleController(window,XINPUT_GAMEPAD_B);handleController(window,0);
        check(!desktopWorldMap,"B did not close the world map");
        key('M');check(desktopWorldMap.has_value(),"Could not reopen the world map for the mouse Back test");
        UpdateWindow(window);
        if(lastLayout){
            const auto& panel=lastLayout->panel;
            const MenuCanvas layout{{0,0,640,384},menuPanelBounds(&panel)};
            const auto anchor=panel.offset(UiAnchor::center);
            mouseAction(MAKELPARAM(int(panel.originX+(anchor[0]+layout.x(0x240))*panel.scale),
                int(panel.originY+(anchor[1]+layout.y(0x16c))*panel.scale)));
            check(!desktopWorldMap,"The World Map Back button did not close the overlay");
        }else key(VK_SHIFT);
        handleController(window,XINPUT_GAMEPAD_Y);handleController(window,0);
        check(desktopWorldMap.has_value(),"Y did not open the world map");
        handleController(window,XINPUT_GAMEPAD_DPAD_RIGHT);handleController(window,0);
        check(desktopWorldMap->tab==1,"Controller did not choose the Dungeon tab");
        key(VK_SHIFT);check(!desktopWorldMap&&journal.ticks==mapTicks&&storyStateFingerprint(*story)==mapState,
            "World map shortcuts changed gameplay or recorded input");
        key(VK_ESCAPE);for(int i=0;i<15;++i)tick();
        check(story->fieldMenu.active(),"Party menu did not open for the Config test");
        const auto focus=[&]{return story->fieldMenu.state.view().i32(0x20);};
        const auto mode=[&]{return story->fieldMenu.state.view().i32(0x10);};
        const auto member=[&]{return story->fieldMenu.state.view().i32(0x38);};
        if(focus()%2==0){key(VK_RIGHT);tick();}
        for(int i=0;i<5&&focus()!=5;++i){key(focus()>5?VK_UP:VK_DOWN);tick();}
        check(focus()==5,"Could not focus Status from the party menu");
        captureMenuRatios(directory,"party-menu");
        const auto savedControls=controls;
        check(controls.bind(confirmControl,'J',false)&&controls.bind(cancelControl,'K',false)&&controls.bind(nextMemberControl,'U',false),
            "Could not remap field menu keyboard controls");
        key('J');
        check(choosingFieldMember(),"Remapped Confirm did not open the member picker");
        const auto selectedMember=member();
        key('U');tick();
        check(member()!=selectedMember&&gameplayPromptText("{members}: member    {confirm}: select    {cancel}: back")==L"Q / U: member    J: select    K: back",
            "Field picker ignored remapped member selection or prompts");
        key('J');for(int i=0;i<5&&mode()!=6;++i)tick();
        check(mode()==6,"Remapped Confirm did not open Status");
        key(VK_RIGHT);tick();
        captureMenuRatios(directory,"party-status-equipment");
        key(VK_LEFT);tick();
        captureMenuRatios(directory,"party-status-attributes");
        SendMessageW(window,WM_KEYDOWN,'K',0);tick();
        SendMessageW(window,WM_KEYDOWN,'K',1L<<30);tick();
        SendMessageW(window,WM_KEYUP,'K',0);
        check(mode()==0&&focus()==5&&story->fieldMenu.active(),"Back repeated or lost the parent Status focus");
        controls=savedControls;
        key(VK_LEFT);tick();key(VK_UP);tick();
        check(focus()==2,"Could not focus party Items");
        key(VK_RETURN);tick();
        check(mode()==3,"Could not open party Items");
        captureMenuRatios(directory,"party-items");
        auto bag=story->banks.inventory->slots.at(story->banks.inventory->activeBag);
        const auto potion=std::find_if(bag.begin(),bag.end(),[&](int id){return id>0&&story->fieldMenu.items.at(id)[0]=="Potion";});
        check(potion!=bag.end(),"Debug inventory is missing its Potion");
        for(int step=0;story->fieldMenu.state.view().i32(0x28)!=potion-bag.begin()&&step<int(bag.size());++step){
            const int at=story->fieldMenu.state.view().i32(0x28),target=int(potion-bag.begin());
            key(at/2<target/2?VK_DOWN:at/2>target/2?VK_UP:at<target?VK_RIGHT:VK_LEFT);tick();
        }
        if(story->fieldMenu.state.view().i32(0x28)!=potion-bag.begin())
            throw std::runtime_error("Could not focus Potion at "+std::to_string(potion-bag.begin())+
                " from "+std::to_string(story->fieldMenu.state.view().i32(0x28)));
        key(VK_RETURN);tick();
        check(mode()==3&&story->fieldMenu.state.view().i32(0x40)==5,"Potion target cards did not open");
        const auto party=scene->partyMembers->ids();
        const auto targetCards=[&](bool magic,const char* name){
        const int firstTarget=story->fieldMenu.state.view().i32(0x30);
        int otherTarget=-1;
        for(int i=0;i<int(party.size());++i)
            if(party[i]>=0&&i%2!=firstTarget%2){otherTarget=i;break;}
        check(otherTarget>=0,"Debug party lacks a target in the other column");
        const auto storedPresentation=display.presentation;const bool storedDebug=display.debug;
        for(const auto& ratio:menuRatios){
            selectMenuRatio(ratio);
            snapshot(directory/(std::string(name)+"-"+ratio.suffix+".png"),ratio.width,ratio.height);
            const auto hover=[&](int slot){
                const auto r=fieldTargetCard(magic,slot);
                const auto& panel=lastLayout->panel;const auto anchor=panel.offset(UiAnchor::center);
                const MenuCanvas layout{{0,0,640,384},menuPanelBounds(&panel)};
                mouseInputEnabled=true;
                SendMessageW(window,WM_MOUSEMOVE,0,MAKELPARAM(int(panel.originX+(anchor[0]+layout.x(r[0]+r[2]/2))*panel.scale),
                    int(panel.originY+(anchor[1]+layout.y(r[1]+r[3]/2))*panel.scale)));
                check(story->fieldMenu.state.view().i32(0x30)==slot&&!(magic?story->fieldMenu.state.view().i32(0x2b4):story->fieldMenu.state.view().u8(0x2c4)),
                    "Cross-column pointer focus changed the target scope or missed the member");
            };
            hover(otherTarget);hover(firstTarget);
        }
        display.presentation=storedPresentation;display.debug=storedDebug;
        };
        targetCards(false,"party-item-targets");
        key(VK_SHIFT);tick();key(VK_SHIFT);tick();
        check(mode()==0&&focus()==2,"Back from Items lost the party command focus");
        key(VK_RIGHT);tick();key(VK_RETURN);tick();key(VK_RETURN);tick();
        check(mode()==4,"Could not open party Magic");
        const auto& fieldMenu=story->fieldMenu;
        const auto cureInList=[&]{
            return std::find_if(fieldMenu.magic.spells.begin(),fieldMenu.magic.spells.end(),[&](int id){return id>0&&fieldMenu.spells.at(id)[0]=="Cure";});
        };
        for(int i=0;i<int(fieldMenu.magic.commands.size())&&cureInList()==fieldMenu.magic.spells.end();++i){key(VK_DOWN);tick();}
        const auto cure=cureInList();
        check(cure!=fieldMenu.magic.spells.end(),"Debug caster did not offer Cure");
        captureMenuRatios(directory,"party-magic");
        const int cureRow=int(cure-fieldMenu.magic.spells.begin());
        key(VK_RETURN);tick();
        for(int i=0;i<int(fieldMenu.magic.spells.size())&&fieldMenu.magic.cursor!=cureRow;++i){
            const int cells=fieldMenu.magic.columns,at=fieldMenu.magic.cursor;
            key(at/cells<cureRow/cells?VK_DOWN:at/cells>cureRow/cells?VK_UP:at<cureRow?VK_RIGHT:VK_LEFT);tick();
        }
        check(fieldMenu.magic.cursor==cureRow,"Could not focus Cure");
        key(VK_RETURN);tick();
        check(fieldMenu.state.view().i32(0x40)==2,"Cure target cards did not open");
        targetCards(true,"party-magic-targets");
        key(VK_SHIFT);tick();key(VK_SHIFT);tick();key(VK_SHIFT);tick();
        check(mode()==0&&focus()==3,"Back from Magic lost the party command focus");
        if(focus()%2==0){key(VK_RIGHT);tick();}
        for(int i=0;i<5&&focus()!=7;++i){key(VK_DOWN);tick();}
        check(focus()==7,"Party menu did not focus Config");
        key(VK_RETURN);
        for(int i=0;i<15&&!fieldConfigActive();++i)tick();
        check(fieldConfigActive(),"Could not open the party's Config screen");
        const auto configState=storyStateFingerprint(*story);
        const auto configTicks=journal.ticks;
        key('E');check(front.page==FrontPage::partyConfig&&front.row==0,"E did not open the desktop Config tab");
        snapshot(directory/"field-config-desktop-16x9.png",1920,1080);
        snapshot(directory/"field-config-desktop-5x4.png",1280,1024);
        key(VK_DOWN);key(VK_RETURN);
        check(front.page==FrontPage::display,"Config Display did not open");
        key(VK_SHIFT);check(front.page==FrontPage::partyConfig&&front.row==1,"Display lost its Config focus");
        key(VK_DOWN);key(VK_RETURN);
        check(front.page==FrontPage::controls,"Config Controls did not open");
        handleController(window,XINPUT_GAMEPAD_B);handleController(window,0);
        check(front.page==FrontPage::partyConfig&&front.row==2&&actionPrompt(confirmControl)==L"A","Controller Back lost Config focus or prompts");
        key(VK_DOWN);key(VK_RETURN);
        check(front.page==FrontPage::windowColors,"Config did not open Window Colors");
        key(VK_RIGHT);tick();key(VK_SHIFT);
        check(front.page==FrontPage::partyConfig&&front.row==3,"Colors lost its Config focus");
        handleController(window,XINPUT_GAMEPAD_RIGHT_SHOULDER);handleController(window,0);
        check(front.playing()&&fieldConfigActive()&&storyStateFingerprint(*story)==configState&&journal.ticks==configTicks,
            "Window color settings changed gameplay or lost the Config page");
        snapshot(directory/"field-config-android-colors.png",960,736);
        handleController(window,XINPUT_GAMEPAD_LEFT_SHOULDER);handleController(window,0);
        check(front.page==FrontPage::partyConfig&&front.row==3,"LB lost the desktop Config selection");
        key(VK_DOWN);
        const auto soundtrack=effectiveSoundtrack();
        key(VK_RETURN);
        check(effectiveSoundtrack()!=soundtrack&&story->battlePersistent.configSoundtrack==int(effectiveSoundtrack()),
            "Desktop Config did not apply the soundtrack to the active game");
        key(VK_RETURN);
        check(effectiveSoundtrack()==soundtrack,"Desktop Config did not restore the soundtrack");
        RECT configClient{};GetClientRect(window,&configClient);
        const auto configSpace=frontMenuSpace(configClient.right,configClient.bottom);
        mouseAction(MAKELPARAM(int(configSpace.left()+configSpace.placement.x(600)*configSpace.scale),
            int(configSpace.top()+configSpace.placement.y(40)*configSpace.scale)));
        check(front.playing()&&fieldConfigActive(),"Config Game tab did not respond to a click");
        UpdateWindow(window);
        if(lastLayout){
            const auto menu=MenuCanvas{{0,0,640,384},menuPanelBounds(&lastLayout->panel)};
            const auto& panel=lastLayout->panel;
            const auto anchor=panel.offset(UiAnchor::center);
            mouseAction(MAKELPARAM(int(panel.originX+(anchor[0]+menu.x(configTabX+configTabWidth+40))*panel.scale),
                int(panel.originY+(anchor[1]+menu.y(configTabY+10))*panel.scale)));
            check(front.page==FrontPage::partyConfig,"Config Desktop tab did not respond to a click");
            key(VK_SHIFT);
        }
        key(VK_SHIFT);for(int i=0;i<15;++i)tick();key(VK_SHIFT);for(int i=0;i<15;++i)tick();
        check(fieldDashAvailable(),"Could not return from Config to the live field");
        const auto confirmKey=controls.keys[confirmControl];
        controls.keys[confirmControl]='J';key('J');
        check(actionPrompt(confirmControl)==L"J","Keyboard prompts ignored a custom binding");
        controls.keys[confirmControl]=confirmKey;
        // Retail Disembark widget on the disposable debug field. An added range
        // event makes the conflict deterministic without requiring a player save.
        auto& scriptButtons=*story->scene.scriptButtons;
        const auto savedButtons=scriptButtons;
        check(story->scene.apply({{267,119,0},0xa0,{0,1,0x1e4,436,6,96,40,1,1}}),"Could not install the retail vehicle widget");
        check(story->confirmScriptButton()==0,"Confirm did not detect the select widget");
        const auto player=story->actors->at(0);
        FieldEvent nearby{};
        nearby.header[0]=0x70;nearby.header[7]=1;nearby.header[8]=8;
        nearby.header[2]=std::uint8_t(player[FieldActor::x]);nearby.header[3]=std::uint8_t(player[FieldActor::y]);
        nearby.header[4]=1;nearby.header[5]=1;nearby.header[46]=std::uint8_t(player[FieldActor::layer]);
        story->local.push_back(nearby);
        check(story->fieldInteractionAvailable(),"Confirm did not see the available range event");
        const auto choiceFrame=story->frame;
        key(VK_RETURN);tick();
        check(fieldConfirmChoice&&story->frame==choiceFrame,"Opening the vehicle choice dispatched or ticked gameplay");
        snapshot(directory/"field-vehicle-choice.png",960,736);
        handleController(window,XINPUT_GAMEPAD_B);handleController(window,0);
        check(!fieldConfirmChoice&&story->frame==choiceFrame,"Controller Back did not dismiss the vehicle choice cleanly");
        handleController(window,XINPUT_GAMEPAD_A);handleController(window,0);
        handleController(window,XINPUT_GAMEPAD_DPAD_DOWN);handleController(window,0);
        check(fieldConfirmChoice&&fieldConfirmChoice->row==1,"Controller did not focus the vehicle choice");
        handleController(window,XINPUT_GAMEPAD_A);handleController(window,0);
        check(!fieldConfirmChoice&&story->frame==choiceFrame+1&&!scene->pushedScriptButton&&stopped.empty(),
            "Vehicle choice did not dispatch exactly one guarded tick");
        check(journal.inputs.back().keys&fieldScriptButtonOnlyInput,"Vehicle choice did not record its input route for replay");
        story->local.pop_back();
        const auto directFrame=story->frame;
        key(VK_RETURN);
        check(!fieldConfirmChoice&&story->frame==directFrame+1&&stopped.empty(),"Confirm did not directly use the sole vehicle action");
        scriptButtons=savedButtons;
        // The disposable merged roster covers all five active slots and three reserves.
        story->scene.partyTable->slots()={0,4,1,2,3,5,6,7};
        const auto roster=story->scene.partyMembers->ids();
        check(std::count_if(roster.begin(),roster.end(),[](int member){return member!=-1;})==8,
            "Reserve regression fixture did not populate the roster");
        // Formation 1 is an ordinary encounter in the debug checkpoint's retail bank.
        story->startDebugEncounter(1,0);
        for(int i=0;i<250&&(!inBattle()||story->battle.view().i32(0x6de8)!=2);++i)tick();
        check(inBattle()&&story->battle.view().i32(0x6de8)==2&&stopped.empty(),"Battle pause specimen did not reach main battle");
        const auto battleState=storyStateFingerprint(*story);
        handleController(window,XINPUT_GAMEPAD_START);handleController(window,0);
        tick();key(VK_DOWN);check(gameplayPaused&&storyStateFingerprint(*story)==battleState,"Battle pause advanced the scheduler");
        snapshot(directory/"battle-paused.png",960,736);
        handleController(window,XINPUT_GAMEPAD_A);
        check(!gameplayPaused&&storyStateFingerprint(*story)==battleState,"Resuming battle submitted a command");
        handleController(window,XINPUT_GAMEPAD_A);
        check(!padKeys[VK_RETURN],"Holding the resume button leaked a battle confirmation");
        handleController(window,0);
        for(int i=0;i<180&&!battleQuickAvailable()&&stopped.empty();++i)tick();
        check(battleQuickAvailable(),"Ordinary encounter did not reach phase 2");
        for(int i=0;i<240&&(!story->battleMenuPointable()||story->battle.view().i32(0x6e10)!=4)&&stopped.empty();++i)tick();
        check(story->battleMenuPointable(),"Live battle command selection did not open");
        captureMenuRatios(directory,"battle-commands");
        const auto commandRow=[&](const char* label){
            const auto& buttons=story->battleScene.subLists[0]->buttons;
            const auto it=std::find_if(buttons.begin(),buttons.end(),[&](const auto& button){return button&&button->text==label;});
            check(it!=buttons.end(),"Required retail battle command missing");
            return int(it-buttons.begin());
        };
        const int attackRow=commandRow("Attack"),itemRow=commandRow("Item"),spellRow=commandRow("White Magic");
        sendBattlePointer(0,attackRow,false);tick();
        key('M');check(battleQuickRow==0,"Auto/Run did not open over the command list");
        const auto quickInputs=journal.inputs.size();
        mouseInputEnabled=true;
        SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,WORD(-WHEEL_DELTA)),0);
        check(journal.inputs.size()==quickInputs&&story->battleControls.rows[0].cursor==attackRow,
            "Scrolling Auto/Run moved the hidden battle command list");
        SendMessageW(window,WM_RBUTTONUP,0,0);
        check(battleQuickRow<0&&story->battleControls.rows[0].cursor==attackRow,"Right-click Back lost battle command focus");
        check(controls.bind(confirmControl,XINPUT_GAMEPAD_LEFT_THUMB,true)&&controls.bind(cancelControl,XINPUT_GAMEPAD_RIGHT_THUMB,true),
            "Could not remap battle controller actions");
        handleController(window,XINPUT_GAMEPAD_LEFT_THUMB);
        check(story->battle.view().u8(0x7c4c)&&gameplayPromptText("{confirm}: select    {cancel}: back")==L"L3: select    R3: back",
            "Remapped controller Confirm or prompts failed in battle");
        handleController(window,XINPUT_GAMEPAD_LEFT_THUMB);tick();
        check(story->battle.view().u8(0x7c4c),"Holding Confirm also submitted the battle target");
        captureMenuRatios(directory,"battle-targets");
        handleController(window,0);
        handleController(window,XINPUT_GAMEPAD_RIGHT_THUMB);handleController(window,0);tick();
        check(!story->battle.view().u8(0x7c4c)&&story->battleControls.rows[0].cursor==attackRow,
            "Remapped Cancel did not restore the Attack command focus");
        sendBattlePointer(0,spellRow,false);tick();
        handleController(window,XINPUT_GAMEPAD_LEFT_THUMB);handleController(window,0);
        check(story->battle.view().i32(0x6e18)==2,"Battle Magic did not open");
        captureMenuRatios(directory,"battle-spells");
        handleController(window,XINPUT_GAMEPAD_RIGHT_THUMB);handleController(window,0);tick();
        check(story->battle.view().i32(0x6e18)==1&&story->battleControls.rows[0].cursor==spellRow,
            "Battle spell Back failed to restore command focus");
        sendBattlePointer(0,itemRow,false);tick();
        handleController(window,XINPUT_GAMEPAD_LEFT_THUMB);handleController(window,0);
        check(story->battle.view().i32(0x6e18)==3,"Remapped Confirm did not open battle Items");
        snapshot(directory/"battle-items-remapped.png",960,736);
        captureMenuRatios(directory,"battle-items");
        const auto itemList=drawnBattleList();
        check(itemList&&story->battleControls.rows[*itemList].values.front()==-2,"Battle Item equipment selector missing");
        tick();sendBattlePointer(int(*itemList),0,true);tick();
        check(story->battle.view().i32(0x6e18)==4||story->battle.view().i32(0x6e18)==5,"Battle Equip did not open");
        captureMenuRatios(directory,"battle-equipment");
        handleController(window,XINPUT_GAMEPAD_RIGHT_THUMB);handleController(window,0);tick();
        check(story->battle.view().i32(0x6e18)==3,"Battle Equip Back failed to restore Items");
        handleController(window,XINPUT_GAMEPAD_RIGHT_THUMB);handleController(window,0);tick();
        check(story->battle.view().i32(0x6e18)==1&&story->battleControls.rows[0].cursor==itemRow,
            "Remapped Cancel did not restore the Item command focus");
        const auto battlePresentation=display.presentation;const bool battleDebug=display.debug;
        for(const auto& ratio:menuRatios){
            handleController(window,XINPUT_GAMEPAD_LEFT_THUMB);handleController(window,0);
            check(story->battle.view().i32(0x6e18)==3,"Could not reopen battle Items to test the Back button");
            selectMenuRatio(ratio);
            snapshot(directory/(std::string("battle-back-")+ratio.suffix+".png"),ratio.width,ratio.height);
            const auto& overlay=lastLayout->overlay;
            const auto anchor=overlay.offset(battleHeadingAnchor());
            mouseAction(MAKELPARAM(int(overlay.originX+(anchor[0]+568)*overlay.scale),
                int(overlay.originY+(anchor[1]+28)*overlay.scale)));
            tick();
            check(story->battle.view().i32(0x6e18)==1&&story->battleControls.rows[0].cursor==itemRow,
                "Clicking the battle Back button lost the Item command focus");
            tick();
        }
        display.presentation=battlePresentation;display.debug=battleDebug;
        controls=savedControls;
        key('M');check(battleQuickRow==0,"M did not open the Auto/Run menu");
        snapshot(directory/"battle-quick-menu.png",960,736);
        captureMenuRatios(directory,"battle-auto-run");
        key(VK_RETURN);check(story->battle.autoOn()&&story->battleGame.controlMode==2,"Auto did not reach the retail toggle owner");
        const auto submitted=[&]{
            for(unsigned slot=0;slot<fieldFormationPartySize;++slot)if(story->battle.actor(slot).i32(0x474)==1)return true;
            return false;
        };
        for(int i=0;i<480&&!submitted()&&stopped.empty();++i)tick();
        check(submitted()&&stopped.empty(),"Auto did not submit its fallback Attack through the normal menu");
        handleController(window,XINPUT_GAMEPAD_Y);handleController(window,0);
        check(battleQuickRow==0,"Y did not open the Auto/Run menu");
        handleController(window,XINPUT_GAMEPAD_A);handleController(window,0);
        check(!story->battle.autoOn(),"Controller did not turn Auto off");
        // This disposable battle uses the same start flag as a retail no-escape event.
        auto battle=story->battle.view();const auto startFlags=battle.u32(0x7de8);
        battle.put32(0x7de8,startFlags|0x10U);
        key('M');key(VK_DOWN);key(VK_RETURN);
        for(int i=0;i<240&&!(battle.u32(0x7dec)&2U)&&stopped.empty();++i)tick();
        check(battleRunRequested&&(battle.u32(0x7dec)&2U)&&battle.i32(0x7e84)==0&&battle.i32(0x6dfc)==2&&
            battleTopMessageText(story->battle)==story->battleSystemMessage(0xff),"Retail no-escape restriction or message differs");
        snapshot(directory/"battle-run-blocked.png",960,736);
        key(VK_SHIFT);check(!battleRunRequested&&!(battle.u32(0x7dec)&3U)&&!battleTopMessageText(story->battle),
            "Cancelling Run did not release the native button or clear the message");
        battle.put32(0x7de8,startFlags);
        handleController(window,XINPUT_GAMEPAD_Y);handleController(window,0);
        handleController(window,XINPUT_GAMEPAD_DPAD_DOWN);handleController(window,0);
        handleController(window,XINPUT_GAMEPAD_A);handleController(window,0);
        for(int i=0;i<600&&inBattle()&&stopped.empty();++i)tick();
        check(!inBattle()&&stopped.empty()&&(battle.u32(0x7dec)&0x400U),"Run did not reach the original phase-5 escape and field return");
        openLoad();front.row=2;key(VK_RETURN);loaded();check(!story->debugProfile&&storyStateFingerprint(*story)==savedState,"Normal-slot load retained debug grants or profile");unchanged();
        openLoad();front.row=0;
        std::cout<<"FRONTEND_DEBUG: genuine Slot4 load, Sol/Nacht ownership, protected normal slots, save/reload and clean ordinary-session restore pass\n";
    }
    if(!legacyTestCheckpoint.empty()) {
        std::filesystem::copy_file(legacyTestCheckpoint,slotPath(0),std::filesystem::copy_options::overwrite_existing);refreshSlots();front.row=0;key(VK_RETURN);
        polls=0;while(front.page==FrontPage::loading && polls++<10000)tick();
        check(front.playing() && story->frame==533 && !story->retainedBoundary,"Real 0.1.97 desktop save did not load through the verified upgrade");
    }
    if(!alternateAssets.empty()) {
        const auto sourceRoot=root;
        const auto sourceHash=checkedAssets();
        const auto sourceSlot=slotPath(5);
        auto legacy=readStoryCheckpoint(slotPath(2));
        legacy.runtime="0.1.179";legacy.replayData.reset();writeStoryCheckpoint(sourceSlot,legacy);
        const auto sourceBytes=Bytes::load(sourceSlot).data;
        const auto selectAssets=[&](const std::filesystem::path& assets) {
            root=assets;assetFingerprint.reset();replayDataFingerprint.reset();gameDataIdentity.reset();
            fieldConstants=Bytes::load(root/"field_constant.dat");
        };
        const auto finishLoad=[&] {
            unsigned attempts=0;
            while(front.page==FrontPage::loading && attempts++<10000)tick();
            check(front.playing() && story->assetsRoot()==root && storyStateFingerprint(*story)==savedState,
                "Cross-launcher replay did not publish the same gameplay state using the selected assets");
        };
        selectAssets(alternateAssets);
        check(saveLocationName(2014)=="Crystal Temple 2F","Alternate launcher map-name lookup");
        const auto alternateHash=checkedAssets();
        check(alternateHash!=sourceHash,"Cross-launcher test requires different asset fingerprints");
        replayStates=true;openMenu(FrontPage::load);front.row=5;key(VK_RETURN);finishLoad();
        openReplay(FrontPage::save);front.row=6;key(VK_RETURN);
        const auto mobileSlot=slotPath(6);
        const auto mobileSave=readStoryCheckpoint(mobileSlot);
        check(mobileSave.assets==alternateHash && mobileSave.replayData==checkedReplayData() && mobileSave.state==savedState,
            "Save after switching launchers used the wrong assets or state");
        std::filesystem::copy_file(mobileSlot,quickSavePath());
        selectAssets(sourceRoot);
        front.open(FrontPage::title);refreshQuickSave();
        check(front.hasQuickSave && quickSaveValid,"Quick Save from the alternate launcher is unavailable");
        front.row=front.hasGame?4:3;key(VK_RETURN);finishLoad();
        auto damaged=mobileSave;damaged.state^=1;writeStoryCheckpoint(quickSavePath(),damaged);
        const auto* verified=story.get();
        front.open(FrontPage::title);refreshQuickSave();front.row=4;key(VK_RETURN);
        polls=0;while(front.page==FrontPage::loading && polls++<10000)tick();
        check(front.page==FrontPage::title && !frontNotice.empty() && story.get()==verified,
            "Failed cross-launcher verification replaced the active game");
        check(Bytes::load(sourceSlot).data==sourceBytes,"Cross-launcher load changed the source save");
        std::cout<<"FRONTEND_PORTABLE: Android numbered save to Mobile and Mobile Quick Save to Android pass\n";
    }
    const auto savedGame=Bytes::load(slotPath(0)).data;
    story->battleGame.current=1;
    check(showTitleAfterDefeat()&&!story&&!scene&&front.page==FrontPage::title&&!front.hasGame&&
        Bytes::load(slotPath(0)).data==savedGame,"Game Over must open the title without changing the numbered save");
    std::cout<<"FRONTEND: title idle, keyboard/mouse, New Game, 30 normal slots and separate Debug save, overwrite/cancel, disk load, failed/cancelled candidate, saved options, pause/resume and Game Over pass\n";
}
// Presentation matrix (CTest presentation_matrix_*): paints the current state
// under many display configurations and window sizes, writes the captures and
// verifies that (1) gameplay state, frame, journal and stop state are
// unchanged, (2) every physical scene pixel is the exact nearest-neighbour
// source pixel of the native/expanded scene raster (integer blocks, centring,
// crop boundaries, black unused regions) and (3) the UI does not change with
// the battle/field zoom.
void presentationMatrix(const std::filesystem::path& directory) {
    std::filesystem::create_directories(directory);
    const auto check=[](bool ok,const std::string& why){std::cout<<(ok?"PASS ":"FAIL ")<<why<<'\n';if(!ok)throw std::runtime_error("Presentation matrix: "+why);};
    if(!story)throw std::runtime_error("Presentation matrix needs a running game");
    const auto state=storyStateFingerprint(*story);const auto storyFrame=story->frame;const auto inputs=journal.inputs.size();const auto ticksBefore=journal.ticks;
    const auto stopBefore=stopped;const auto saved=display;const auto savedPresentation=display.presentation;
    const bool battle=story->battleGame.current==4&&battleArt&&battleArtAssets.has_value();
    const auto render=[&](int w,int h){
        auto bitmap=std::make_unique<Gdiplus::Bitmap>(w,h,PixelFormat32bppARGB);Gdiplus::Graphics g(bitmap.get());const auto dc=g.GetHDC();
        try{PreviewBuffer buffer;buffer.present(dc,w,h,draw);}catch(...){g.ReleaseHDC(dc);throw;}
        g.ReleaseHDC(dc);return bitmap;
    };
    const auto pixels=[](Gdiplus::Bitmap& b){
        std::vector<std::uint32_t> out(std::size_t(b.GetWidth())*b.GetHeight());Gdiplus::BitmapData data{};Gdiplus::Rect r(0,0,int(b.GetWidth()),int(b.GetHeight()));
        if(b.LockBits(&r,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)!=Gdiplus::Ok)throw std::runtime_error("Cannot read presentation capture");
        for(UINT y=0;y<b.GetHeight();++y)std::memcpy(out.data()+std::size_t(y)*b.GetWidth(),static_cast<const std::uint8_t*>(data.Scan0)+std::size_t(y)*data.Stride,b.GetWidth()*4);
        b.UnlockBits(&data);for(auto& p:out)p&=0xffffffU;return out;
    };
    const auto save=[&](Gdiplus::Bitmap& b,const std::string& name){
        UINT count=0,size=0;Gdiplus::GetImageEncodersSize(&count,&size);std::vector<std::uint8_t> data(size);
        auto codecs=reinterpret_cast<Gdiplus::ImageCodecInfo*>(data.data());Gdiplus::GetImageEncoders(count,size,codecs);
        for(UINT i=0;i<count;++i)if(wcscmp(codecs[i].MimeType,L"image/png")==0){b.Save((directory/(name+".png")).c_str(),&codecs[i].Clsid,nullptr);return;}
    };
    display.presentation=PresentationSettings{};display.expanded=true;display.debug=false;
    if(battle){display.presentation.battleZoom=BattleZoomMode::manual;display.presentation.battleScale=2;}
    for(const auto region:desktopParityRegions){
        const auto name="parity-"+std::to_string(region.width)+"x"+std::to_string(region.height);
        auto full=render(region.width,region.height);save(*full,name);
        presentationSceneOnly=true;
        auto only=render(region.width,region.height);
        presentationSceneOnly=false;save(*only,name+"-scene");
        std::ofstream geometry(directory/(name+".txt"));
        writeDesktopLayoutProbe(geometry,*lastLayout,battle,story->frame,story->mapId);
    }
    struct Config {std::string name;int w,h;std::vector<std::pair<std::string,std::string>> settings;bool expanded=true,debug=false;};
    const std::vector<Config> configs{
        {"original-640x384",640,384,{{"mode","original"}},false},
        {"original-1920x1080",1920,1080,{{"mode","original"}},false},
        {"4x3-1280x960",1280,960,{}},
        {"16x9-1280x720",1280,720,{}},
        {"16x9-1920x1080",1920,1080,{}},
        {"16x9-1920x1080-auto-fit",1920,1080,{{"battle_zoom","fit"}}},
        {"16x9-1920x1080-manual-4x",1920,1080,{{"battle_zoom","manual"},{"battle_scale","4"},{"field_zoom","manual"},{"field_scale","4"}}},
        {"16x9-1920x1080-fractional-2.5x",1920,1080,{{"battle_zoom","fractional"},{"battle_fraction","2.5"},{"field_zoom","fractional"},{"field_fraction","2.5"}}},
        {"16x9-1920x1080-ui-150",1920,1080,{{"ui_scale","150"}}},
        {"16x9-1920x1080-ui-original",1920,1080,{{"ui_layout","original"}}},
        {"4x3-viewport-on-1920x1080",1920,1080,{{"aspect","4:3"}}},
        {"5x3-viewport-on-1920x1080",1920,1080,{{"aspect","5:3"}}},
        {"16x9-2560x1440",2560,1440,{}},
        {"16x9-1920x1080-field-zoom-1x",1920,1080,{{"field_zoom","manual"},{"field_scale","1"}}},
        {"16x9-1920x1080-fixed-field",1920,1080,{},false},
        {"16x9-1920x1080-field-perspective",1920,1080,{{"field_perspective","1"}}},
        {"debug-panels-960x736",960,736,{},true,true},
    };
    unsigned images=0;
    for(const auto& c:configs) {
        display.presentation=PresentationSettings{};DisplayFileState s;s.presentation=display.presentation;
        for(const auto& [k,v]:c.settings)check(applyDisplaySetting(s,k,v),"setting "+k+"="+v);
        display.presentation=s.presentation;display.expanded=c.expanded;display.debug=c.debug;
        auto frameImage=render(c.w,c.h);save(*frameImage,c.name);++images;
        check(stopped==stopBefore,c.name+" paints without a display stop");
        if(display.presentation.mode==PresentationMode::original||c.debug)continue;
        // Scene-only pass: exact source mapping of every physical pixel.
        presentationSceneOnly=true;auto sceneImage=render(c.w,c.h);presentationSceneOnly=false;
        const auto got=pixels(*sceneImage);const auto& l=*lastLayout;const auto& t=battle?l.battle:l.field;
        auto native=renderGameScene(battle,battle?FieldRenderArea{}:FieldRenderArea{t.logical.x,t.logical.y,t.logical.width,t.logical.height});
        const PixelRect source=battle?PixelRect{0,0,native.width,native.height}:t.logical;
        bool exact=true,blackOutside=true;int checked=0;
        const bool solid=battle&&(story->battleEnd.completed||story->battle.view().i32(0x6de8)==0);
        for(int y=0;y<c.h;y+=3)for(int x=0;x<c.w;x+=3) {
            const auto p=got[std::size_t(y)*c.w+x];
            // Outside the scene clip, or inside it but beyond the source (Fit
            // letterbox, undersized Manual): unused space must stay black.
            if(!t.clip.contains(x,y)){if(!solid&&p!=0)blackOutside=false;continue;}
            const auto sc=t.toScene(x+0.5,y+0.5);const int sx=int(std::floor(sc[0]))-source.x,sy=int(std::floor(sc[1]))-source.y;
            if(sx<0||sy<0||sx>=native.width||sy>=native.height){if(!solid&&p!=0)blackOutside=false;continue;}
            const auto o=(std::size_t(sy)*native.width+sx)*4;
            const std::uint32_t expected=std::uint32_t(native.rgba[o+2])<<16|std::uint32_t(native.rgba[o+1])<<8|native.rgba[o];
            if(p!=expected)exact=false;++checked;
        }
        check(exact&&checked>0,c.name+" scene pixels are exact "+(t.integer?std::to_string(t.integerScale)+"x blocks":"pixel-centre nearest-neighbour samples")+" ("+std::to_string(checked)+" samples)");
        check(blackOutside,c.name+" unused presentation space is black");
        if(!battle&&display.expanded&&t.integer) {
            // Genuine expansion: the original frame keeps exactly the pixels of the native 640x384 render.
            auto frame=renderGameScene(false,{0,0,640,384});bool same=true;
            for(int y=0;y<384;y+=2)for(int x=0;x<640;x+=2){
                const auto a=(std::size_t(y-t.logical.y)*native.width+(x-t.logical.x))*4,b=(std::size_t(y)*640+x)*4;
                if(y<t.logical.y||x<t.logical.x||y>=t.logical.bottom()||x>=t.logical.right())continue;
                if(native.rgba[a]!=frame.rgba[b]||native.rgba[a+1]!=frame.rgba[b+1]||native.rgba[a+2]!=frame.rgba[b+2])same=false;
            }
            check(same,c.name+" expanded raster preserves the original frame's pixels");
        }
    }
    if(battle&&!story->battleEnd.completed&&story->battle.view().i32(0x6dfc)<3) {
        display.presentation=PresentationSettings{};display.expanded=true;display.debug=false;
        display.presentation.battleZoom=BattleZoomMode::manual;display.presentation.battleScale=2;
        std::vector<SceneBox> boxes;renderGameScene(true,{},&boxes);
        check(!boxes.empty(),"Classic 2x test measures actual combatants");
        for(const auto [w,h]:{std::pair{1920,1080},std::pair{1280,720},std::pair{1280,960},std::pair{1280,1024}}){
            const auto name="classic-2x-"+std::to_string(w)+"x"+std::to_string(h);
            auto image=render(w,h);save(*image,name);++images;
            const auto& layout=*lastLayout;const auto& t=layout.battle;
            check(t.integerScale==2&&layout.overlay.scale==t.scale&&stopped==stopBefore,name+" uses one integer grid");
            check(!presentationCroppedBoxes(t,boxes),name+" keeps every combatant inside the viewport");
            check(t.crop[0]==0&&t.crop[2]==0&&t.crop[1]+t.crop[3]==(h==720?48:0),name+" crop in physical pixels: "+
                std::to_string(t.crop[1])+" top, "+std::to_string(t.crop[3])+" bottom");
            if(drawnBattleList()==0){
                const auto& rows=story->battleControls.rows.at(0);
                const auto o=layout.overlay.offset(UiAnchor::bottom);
                const auto row=rows.cursor-firstClassicCommand(rows);
                const int x=int(layout.overlay.originX+(classicCommandPanel.x+12)*t.scale);
                const int y=int(layout.overlay.originY+(o[1]+classicCommandTop+row*classicCommandRowHeight+8)*t.scale);
                check(battleRowAt(x,y)==std::make_pair(0,rows.cursor),name+" drawn command row and mouse hit agree");
            }
        }
    }
    // UI independence: the same UI pixels under different scene zoom levels.
    if(battle&&!story->battleEnd.completed&&battlePartyHudVisible(story->battle)) {
        display.presentation=PresentationSettings{};display.expanded=true;display.debug=false;
        display.presentation.classicBattleLayout=false;
        std::vector<std::uint32_t> reference;PixelRect probe;
        for(int z:{1,2,3,4,6}){display.presentation.battleZoom=BattleZoomMode::manual;display.presentation.battleScale=z;
            auto b=render(1920,1080);const auto p=pixels(*b);const auto& u=lastLayout->overlay;const auto o=u.offset(UiAnchor::bottomRight);
            probe={int(u.originX+(o[0]+184)*u.scale),int(u.originY+(o[1]+300)*u.scale),int(430*u.scale),int(70*u.scale)};
            std::vector<std::uint32_t> region;for(int y=probe.y;y<probe.bottom();++y)for(int x=probe.x;x<probe.right();++x)region.push_back(p[std::size_t(y)*1920+x]);
            if(reference.empty())reference=region;else check(region==reference,"Battle HUD pixels identical at battle zoom "+std::to_string(z)+"x");
        }
        display.presentation.battleZoom=BattleZoomMode::autoCover;
        for(int percent:{50,100,150}){display.presentation.uiScalePercent=percent;render(1920,1080);
            check(lastLayout->battle.integerScale==3,"Battle Auto Cover stays 3x at UI "+std::to_string(percent)+"%");}
    }
    if(!battle) {
        display.presentation=PresentationSettings{};display.expanded=true;display.debug=false;
        std::vector<double> scales;for(int z:{1,2,4}){display.presentation.fieldZoom=FieldZoomMode::manual;display.presentation.fieldScale=z;render(1920,1080);scales.push_back(lastLayout->overlay.scale);}
        check(scales[0]==scales[1]&&scales[1]==scales[2],"UI scale is independent of field zoom");
    }
    display=saved;display.presentation=savedPresentation;
    check(storyStateFingerprint(*story)==state&&story->frame==storyFrame&&journal.inputs.size()==inputs&&journal.ticks==ticksBefore&&stopped==stopBefore,
        "Presentation changes never touch gameplay state, frame, journal or stop state");
    std::cout<<"PRESENTATION_MATRIX images="<<images<<" mode="<<(battle?"battle":"field")<<" state="<<state<<" unchanged\n";
}
#include "../tests/menu_system_frontend_smoke.h"
#include "../tests/row_menu_frontend_smoke.h"
#include "../tests/ability_menu_frontend_smoke.h"
#include "../tests/job_menu_frontend_smoke.h"

void checkNativeSaveData(const std::filesystem::path& assets,const std::filesystem::path& path) {
    const auto save=readNativeSave(path);
    const auto identity=storyGameDataIdentity(assets);const auto data=identity.replayFingerprint();
    std::cout<<std::hex<<std::setfill('0')
        <<"{\"fingerprint\":\""<<std::setw(16)<<data<<"\",\"expected\":\""<<std::setw(16)<<save.gameData
        <<"\",\"content\":\""<<std::setw(16)<<*identity.content<<"\",\"expectedContent\":\""<<std::setw(16)<<save.gameDataContent.value_or(0)
        <<"\",\"matches\":"<<(nativeSaveGameDataCompatible(save,identity)?"true":"false")
        <<",\"exact\":"<<(save.gameData==data?"true":"false")
        <<",\"suspended\":"<<(save.suspend?"true":"false")<<"}\n";
}
}
// Test diagnostics: an unhandled crash prints its exception code and module-relative return
// addresses (resolve them with the linker map, build/Release/ffseraph_narration.map), so a CTest
// "SegFault" carries a location instead of no output.
static LONG WINAPI seraphCrashReport(EXCEPTION_POINTERS* e) {
    const auto exe=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    std::fprintf(stderr,"CRASH code=%08lx exe_rva=%llx%s",static_cast<unsigned long>(e->ExceptionRecord->ExceptionCode),
        (unsigned long long)(reinterpret_cast<std::uintptr_t>(e->ExceptionRecord->ExceptionAddress)-exe),"\n");
    void* frames[64];const auto n=CaptureStackBackTrace(0,64,frames,nullptr);
    for(USHORT i=0;i<n;++i) {
        HMODULE m=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(frames[i]),&m);
        wchar_t name[MAX_PATH]{};if(m)GetModuleFileNameW(m,name,MAX_PATH);const wchar_t* base=wcsrchr(name,L'\\');
        std::fprintf(stderr,"  #%02u %ls+%llx%s",unsigned(i),base?base+1:name,(unsigned long long)(reinterpret_cast<std::uintptr_t>(frames[i])-reinterpret_cast<std::uintptr_t>(m)),"\n");
    }
    std::fflush(stderr);return EXCEPTION_CONTINUE_SEARCH;
}
int wmain(int argc,wchar_t** argv) {
    SetUnhandledExceptionFilter(seraphCrashReport);
    {
        // Device packages for the launcher (game_data_package.h).
        const std::vector<std::filesystem::path> args(argv+1,argv+argc);
        if(const auto code=runGameDataPackageCommand(args,checkpointRuntime))return *code;
    }
    if(argc==4&&std::wcscmp(argv[1],L"--check-native-save-data")==0) {
        try {
            checkNativeSaveData(argv[2],argv[3]);
            return 0;
        }catch(const std::exception& error){
            std::cerr<<error.what()<<'\n';
            return 1;
        }
    }
    if(argc<2) {std::cout<<"ffseraph_narration <asset-directory> [--snapshot output.png --tick N] [--snapshot-width N --snapshot-height N] [--confirm-tick N] [--key-tick N] [--right-tick N] [--battle-view 0|1] [--audio 0|1] [--soundtrack original|chiptune] [--show-audio-options 0|1] [--screen title|load|options]\n";return 0;}
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 1;
    int result=0;
    try {
        root=argv[1];std::optional<std::filesystem::path> output,frontendDirectory,captureDirectory,stateReport,debugSource,debugOutput;unsigned captureInterval=900;unsigned ticks=533;std::optional<unsigned> confirmTick;std::vector<unsigned> keyTicks,rightTicks,downTicks,upTicks,leftTicks,backTicks,menuTicks;std::optional<bool> requestedAudio;std::optional<Soundtrack> requestedSoundtrack;bool showAudioOptions=false,artworkCycle=false;std::string frontSnapshot;
        bool systemMenuSmoke=false,rowMenuSmoke=false,abilityMenuSmoke=false,jobMenuSmoke=false;std::filesystem::path menuTownSource,menuWorldSource,alternateTestAssets;int outputWidth=canvasWidth,outputHeight=canvasHeight;bool outputSize=false,benchmarkAdvance=false;unsigned benchmarkFrames=0;std::optional<std::filesystem::path> presentationMatrixDirectory;
        for(int i=2;i<argc;i+=2) {
            if(i+1>=argc) throw std::runtime_error("Preview option missing value");
            const std::wstring option=argv[i];
            if(option==L"--expanded-view" || option==L"--debug-panels"){
                const std::wstring value=argv[i+1];if(value!=L"0" && value!=L"1")throw std::runtime_error("Display flag must be 0 or 1");
                (option==L"--expanded-view"?display.expanded:display.debug)=value==L"1";continue;
            }
            {
                // Presentation settings for reproducible snapshots (never saved).
                static const std::vector<std::pair<std::wstring,std::string>> keys{{L"--presentation","mode"},{L"--aspect","aspect"},
                    {L"--battle-zoom","battle_zoom"},{L"--battle-scale","battle_scale"},{L"--battle-fraction","battle_fraction"},{L"--battle-safe","battle_safe"},
                    {L"--field-zoom","field_zoom"},{L"--field-scale","field_scale"},{L"--field-fraction","field_fraction"},{L"--ui-layout","ui_layout"},
                    {L"--ui-scale","ui_scale"},{L"--ui-fractional","ui_fractional"},{L"--safe-margin","safe_margin"},{L"--field-perspective","field_perspective"}};
                bool matched=false;
                for(const auto& [flag,key]:keys)if(option==flag){
                    DisplayFileState state;state.presentation=display.presentation;
                    if(!applyDisplaySetting(state,key,std::filesystem::path(argv[i+1]).string()))throw std::runtime_error("Invalid presentation option value");
                    display.presentation=state.presentation;matched=true;
                }
                if(matched)continue;
            }
            if(option==L"--presentation-matrix"){presentationMatrixDirectory=argv[i+1];continue;}
            if(option==L"--capture-directory"){captureDirectory=argv[i+1];continue;}
            if(option==L"--developer"){developerFlag=std::wstring(argv[i+1])==L"1";continue;}
            if(option==L"--debug-source"){debugSource=argv[i+1];continue;}
            if(option==L"--create-debug-save"){debugOutput=argv[i+1];continue;}
            if(option==L"--snapshot") {output=argv[i+1];continue;}
            if(option==L"--artwork-overlay"){artworkDirectory=argv[i+1];continue;}
            if(option==L"--artwork-options"){disabledArtwork=excludedArtwork(argv[i+1]);continue;}
            if(option==L"--state-report") {stateReport=argv[i+1];continue;}
            if(option==L"--frontend-test") {frontendDirectory=argv[i+1];continue;}
            if(option==L"--alternate-test-assets") {alternateTestAssets=argv[i+1];continue;}
            if(option==L"--system-menu-test") {frontendDirectory=argv[i+1];systemMenuSmoke=true;continue;}
            if(option==L"--row-menu-test") {frontendDirectory=argv[i+1];rowMenuSmoke=true;continue;}
            if(option==L"--ability-menu-test") {frontendDirectory=argv[i+1];abilityMenuSmoke=true;continue;}
            if(option==L"--job-menu-test") {frontendDirectory=argv[i+1];jobMenuSmoke=true;continue;}
            if(option==L"--menu-town-source") {menuTownSource=argv[i+1];continue;}
            if(option==L"--menu-world-source") {menuWorldSource=argv[i+1];continue;}
            if(option==L"--test-checkpoint") {testCheckpoint=argv[i+1];continue;}
            if(option==L"--legacy-checkpoint") {legacyTestCheckpoint=argv[i+1];continue;}
            if(option==L"--debug-checkpoint") {debugTestCheckpoint=argv[i+1];continue;}
            if(option==L"--screen"){frontSnapshot=std::filesystem::path(argv[i+1]).string();continue;}
            if(option==L"--soundtrack") {const std::wstring value=argv[i+1];if(value!=L"original" && value!=L"chiptune")throw std::runtime_error("Unknown soundtrack");requestedSoundtrack=value==L"chiptune"?Soundtrack::chiptune:Soundtrack::original;continue;}
            std::size_t used=0;const std::wstring number=argv[i+1];const auto n=std::stoll(number,&used);
            if(used!=number.size() || n<0 || n>100000) throw std::runtime_error("Invalid preview tick");
            if(option==L"--benchmark-frames"){if(n<1 || n>1000)throw std::runtime_error("Benchmark frames must be 1..1000");benchmarkFrames=unsigned(n);}
            else if(option==L"--benchmark-advance"){if(n>1)throw std::runtime_error("Invalid benchmark advance flag");benchmarkAdvance=n!=0;}
            else if(option==L"--mobile-art"){if(n>1)throw std::runtime_error("Invalid artwork selection");useMobileArtwork=n!=0;}
            else if(option==L"--artwork-cycle"){if(n>1)throw std::runtime_error("Invalid artwork test option");artworkCycle=n!=0;}
            else if(option==L"--capture-interval"){if(n<1)throw std::runtime_error("Capture interval must be positive");captureInterval=unsigned(n);}
            else if(option==L"--tick") ticks=unsigned(n);else if(option==L"--confirm-tick") confirmTick=unsigned(n);else if(option==L"--key-tick") keyTicks.push_back(unsigned(n));
            else if(option==L"--right-tick") rightTicks.push_back(unsigned(n));
            else if(option==L"--down-tick") downTicks.push_back(unsigned(n));
            else if(option==L"--up-tick") upTicks.push_back(unsigned(n));
            else if(option==L"--left-tick") leftTicks.push_back(unsigned(n));
            else if(option==L"--menu-tick") menuTicks.push_back(unsigned(n));
            else if(option==L"--back-tick") backTicks.push_back(unsigned(n));
            else if(option==L"--snapshot-width" || option==L"--snapshot-height") {
                if(n<1 || n>4096)throw std::runtime_error("Snapshot dimensions must be 1..4096");
                (option==L"--snapshot-width"?outputWidth:outputHeight)=int(n);outputSize=true;
            }
            else if(option==L"--battle-view") {if(n>1) throw std::runtime_error("Battle view must be 0 or 1");startBattleArt=n!=0;}
            else if(option==L"--audio") {if(n>1)throw std::runtime_error("Audio option must be 0 or 1");requestedAudio=n!=0;}
            else if(option==L"--show-audio-options") {if(n>1)throw std::runtime_error("Audio options must be 0 or 1");showAudioOptions=n!=0;}
            else throw std::runtime_error("Unknown preview option");
        }
        // Tests, snapshots and tools always run in Developer mode.
        if(output||frontendDirectory||presentationMatrixDirectory||stateReport||debugOutput||debugSource||captureDirectory)developerFlag=true;
        if(artworkDirectory&&useMobileArtwork)try {acceptArtwork(ArtworkOverlay(*artworkDirectory,disabledArtwork));}
        catch(const std::exception& error){rejectArtwork(error);}
        if(artworkCycle&&(!output||!artworkDirectory))throw std::runtime_error("Artwork cycle test requires a snapshot and overlay");
        layoutFont=std::make_unique<Gdiplus::Font>(L"Segoe UI",16.0f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        if(layoutFont->GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("Windows replay font unavailable");
        const auto module=GetModuleHandleW(nullptr);const auto resource=FindResourceW(module,MAKEINTRESOURCEW(101),MAKEINTRESOURCEW(10));
        if(!resource)throw std::runtime_error("Embedded pixel font unavailable");
        const auto data=LoadResource(module,resource);pixelFonts=std::make_unique<Gdiplus::PrivateFontCollection>();
        if(pixelFonts->AddMemoryFont(LockResource(data),int(SizeofResource(module,resource)))!=Gdiplus::Ok)throw std::runtime_error("Cannot load pixel font");
        pixelFamily=std::make_unique<Gdiplus::FontFamily>();int families=0;pixelFonts->GetFamilies(1,pixelFamily.get(),&families);
        if(families!=1)throw std::runtime_error("Pixel font family unavailable");
        font=std::make_unique<Gdiplus::Font>(pixelFamily.get(),12,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        measuringImage=std::make_unique<Gdiplus::Bitmap>(1,1,PixelFormat32bppARGB);measuring=std::make_unique<Gdiplus::Graphics>(measuringImage.get());
        format=std::make_unique<Gdiplus::StringFormat>(Gdiplus::StringFormat::GenericTypographic());
        format->SetFormatFlags(format->GetFormatFlags()|Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
        if(!output && !frontendDirectory) {
            // Player defaults when no display file exists yet (docs/PRESENTATION_DEFAULTS.md):
            // borderless fullscreen, expanded field, no debug panels.
            display.debug=false;display.expanded=true;display.fullscreen=true;
            display.interactive();
            wchar_t executable[32768];const auto count=GetModuleFileNameW(nullptr,executable,32768);
            if(count && count<32768) {audioSettingsFile=std::filesystem::path(executable).parent_path()/"opening-audio.cfg";saveDirectory=std::filesystem::path(executable).parent_path()/"saves";
            const auto preferences=loadAudioPreferences(audioSettingsFile);audioMuted=preferences.muted;audioVolume=preferences.volume;audioSoundtrack=preferences.soundtrack;
            controls.file=audioSettingsFile.parent_path()/"controls.cfg";
            windowColors.file=audioSettingsFile.parent_path()/"window-colors.cfg";
            gameplaySettingsFile=audioSettingsFile.parent_path()/"gameplay.cfg";gameplayOptions=loadGameplayPreferences(gameplaySettingsFile);
            fastForward.file=audioSettingsFile.parent_path()/"seen-text.txt";if(!fastForward.load())frontNotice="Seen-scene records could not be read; starting fresh.";
            // A device package (game_data_package.h): check the copy before play.
            if(std::filesystem::exists(root.parent_path()/gameDataManifestName)){
                const auto check=verifyGameDataPackage(root.parent_path());
                for(const auto& problem:check.problems)std::cerr<<"Game data: "<<problem<<'\n';
                if(!check.ok)frontNotice="Game data: "+check.problems.front()+(check.problems.size()>1?
                    " ("+std::to_string(check.problems.size())+" problems; see the log)":"");
            }
            if(!windowColors.load())std::cerr<<"Window color preferences could not be read. Using defaults.\n";
            if(!controls.load())std::cerr<<"Control preferences could not be read. Using defaults.\n";
            else if(controls.migrated&&!controls.save())std::cerr<<"New control defaults could not be persisted.\n";
            }
        }
        if(frontendDirectory){
            *frontendDirectory/="run-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
            std::filesystem::create_directories(*frontendDirectory);audioSettingsFile=*frontendDirectory/"audio.cfg";saveDirectory=*frontendDirectory/"saves";testDiagnosticDirectory=*frontendDirectory;
            controls.file=*frontendDirectory/"controls.cfg";
            windowColors.file=*frontendDirectory/"window-colors.cfg";
            gameplaySettingsFile=*frontendDirectory/"gameplay.cfg";
        }
        if(requestedSoundtrack)audioSoundtrack=*requestedSoundtrack;
        audioEnabled=requestedAudio.value_or(!output.has_value() && !frontendDirectory);
        fieldConstants=Bytes::load(root/"field_constant.dat");
        if(debugOutput){
            if(!debugSource)throw std::runtime_error("Debug creation needs an explicit verified source save");
            if(std::filesystem::exists(*debugOutput))throw std::runtime_error("Debug creation will not replace an existing save");
            const auto source=readStoryCheckpoint(*debugSource);StoryReplay load(source,checkedAssets(),layoutFingerprint(),root,configureStory);while(!load.step()){}const auto verifiedSource=load.checkpoint();auto candidate=load.take();auto inputs=verifiedSource.journal;
            for(int i=0;i<30&&!candidate->canOpenFieldMenu();++i){StoryInput a;inputs.append(a);applyStoryInput(*candidate,a);}
            StoryInput prepare;prepare.kind=StoryInput::Kind::debugProfileSolNacht;inputs.append(prepare);applyStoryInput(*candidate,prepare);
            StoryCheckpoint c;c.assets=checkedAssets();c.layout=layoutFingerprint();c.seed=verifiedSource.seed;c.frame=candidate->frame;c.map=candidate->mapId;c.generation=candidate->mapGeneration;c.state=storyStateFingerprint(*candidate);c.journal=std::move(inputs);
            c.savedAt=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            StoryReplay verify(c,c.assets,c.layout,root,configureStory);while(!verify.step()){}auto verified=verify.take();if(!verified->debugProfile||storyStateFingerprint(*verified)!=c.state)throw std::runtime_error("Debug preparation did not reproduce");
            writeStoryCheckpoint(*debugOutput,c);std::cout<<"DEBUG_SAVE Sol0 Nacht4 level30 frame="<<c.frame<<" map="<<c.map<<" generation="<<c.generation<<" layout="<<c.layout<<" state="<<c.state<<'\n';
            titleLogo.reset();format.reset();measuring.reset();measuringImage.reset();font.reset();layoutFont.reset();pixelFamily.reset();pixelFonts.reset();presentationCache.reset();Gdiplus::GdiplusShutdown(token);return 0;
        }
        if(!output && !frontendDirectory && !captureDirectory){wchar_t executable[32768];const auto n=GetModuleFileNameW(nullptr,executable,32768);
            if(n && n<32768)captureDirectory=std::filesystem::path(executable).parent_path()/"reports"/"automatic-stops";}
        if(captureDirectory)try{StoryCaptureConfig config;config.directory=*captureDirectory;config.assets=root;config.layout=testCheckpoint.empty()?layoutFingerprint():readStoryCheckpoint(testCheckpoint).layout;config.interval=captureInterval;config.portable=true;config.nativeRecovery=true;
            recoveryDirectory=*captureDirectory;
            automaticCapture=std::make_unique<StoryCapture>(std::move(config));}catch(const std::exception& e){std::cerr<<"Automatic capture: "<<e.what()<<'\n';}
        if(output && frontSnapshot.empty())reset();else {front.open(FrontPage::title);refreshSlots();refreshQuickSave();refreshRecovery();}
        if(!output && !frontendDirectory && gameplayOptions.resumeOnLaunch)resumeLatest();
        if(!testCheckpoint.empty()) {
            if(!output || !frontSnapshot.empty())throw std::runtime_error("Test checkpoint requires a gameplay snapshot");
            if(testCheckpoint.extension()==L".ffsave") {
                auto load=desktopSuspendReplay(storySuspendFromNativeSave(readNativeSave(testCheckpoint)));
                while(!load->step()){}
                story=load->take();nativeSession=true;
                if(automaticCapture)automaticCapture->startNativeSession();
            } else {
                const auto c=readStoryCheckpoint(testCheckpoint);if(c.layout!=storyFixedWidth10Layout && c.layout!=layoutFingerprint())throw std::runtime_error("Snapshot checkpoint needs compatible desktop or fixed-width10 text layout");
                const bool desktopLayout=c.layout==layoutFingerprint();
                const auto replayLayout=desktopLayout?configureStory:configureStoryFixedWidth10;
                StoryReplay load(c,storyAssetFingerprint(root),c.layout,root,replayLayout,checkedReplayData());while(!load.step()){}
                const auto restored=load.checkpoint();story=load.take();if(!automaticCapture && !desktopLayout)configureStory(*story);
                journal=restored.journal;storySeed=restored.seed;stopped=restored.boundary;paused=!stopped.empty();
                if(automaticCapture)automaticCapture->startSession(*story,journal,storySeed);
            }
            scene=&story->scene;frame=story->frame;
            if(!showTitleAfterDefeat())prepareBattleArt();
        }
        if(output) {
            for(unsigned i=0;story && i<ticks && stopped.empty();++i) {
                if(std::find(menuTicks.begin(),menuTicks.end(),i)!=menuTicks.end()){StoryInput a;a.kind=StoryInput::Kind::fieldMenuJob;a.amount=int(effectiveSoundtrack());recordedInput(a);}
                heldKeys[VK_RIGHT]=std::find(rightTicks.begin(),rightTicks.end(),i)!=rightTicks.end();
                heldKeys[VK_DOWN]=std::find(downTicks.begin(),downTicks.end(),i)!=downTicks.end();
                heldKeys[VK_UP]=std::find(upTicks.begin(),upTicks.end(),i)!=upTicks.end();
                heldKeys[VK_LEFT]=std::find(leftTicks.begin(),leftTicks.end(),i)!=leftTicks.end();
                heldKeys[VK_BACK]=std::find(backTicks.begin(),backTicks.end(),i)!=backTicks.end();
                advance((confirmTick && i==*confirmTick) || std::find(keyTicks.begin(),keyTicks.end(),i)!=keyTicks.end());
            }
            if(!frontSnapshot.empty()) {
                if(frontSnapshot=="title")front.open(FrontPage::title);
                else if(frontSnapshot=="load")front.open(FrontPage::load);
                else if(frontSnapshot=="options")front.open(FrontPage::options);
                else throw std::runtime_error("Unknown title snapshot screen");
            }
            audioOptionsOpen=showAudioOptions;
            if(benchmarkFrames){
                if(benchmarkAdvance&&(!story||!stopped.empty()))throw std::runtime_error("An advancing benchmark needs a playable scene");
                Gdiplus::Bitmap target(outputWidth,outputHeight,PixelFormat32bppARGB);Gdiplus::Graphics graphics(&target);const auto dc=graphics.GetHDC();
                PreviewBuffer buffer;buffer.present(dc,outputWidth,outputHeight,draw);
                using Clock=std::chrono::steady_clock;
                const auto millis=[](Clock::duration value){return std::chrono::duration<double,std::milli>(value).count();};
                std::vector<double> paint,step,frameTime;
                paint.reserve(benchmarkFrames);step.reserve(benchmarkFrames);frameTime.reserve(benchmarkFrames);
                double paintSum=0;
                for(unsigned i=0;i<benchmarkFrames;++i){
                    const auto start=Clock::now();
                    if(benchmarkAdvance)advance();
                    const auto afterStep=Clock::now();
                    buffer.present(dc,outputWidth,outputHeight,draw);
                    const auto finish=Clock::now();
                    paint.push_back(millis(finish-afterStep));paintSum+=paint.back();
                    step.push_back(millis(afterStep-start));frameTime.push_back(millis(finish-start));
                    if(!stopped.empty()&&benchmarkAdvance)break;
                }
                graphics.ReleaseHDC(dc);
                if(!stopped.empty()&&benchmarkAdvance)throw std::runtime_error("Advancing benchmark stopped: "+stopped);
                const auto percentile=[](std::vector<double>& samples,unsigned percent){
                    const auto at=(samples.size()*percent+99)/100-1;
                    std::nth_element(samples.begin(),samples.begin()+at,samples.end());
                    return samples[at];
                };
                std::cout<<"PAINT_BENCHMARK frames="<<benchmarkFrames<<" ms_per_frame="<<paintSum/paint.size()
                    <<" paint_p95_ms="<<percentile(paint,95)<<" tick_p95_ms="<<percentile(step,95)
                    <<" frame_p95_ms="<<percentile(frameTime,95)<<" frame_p99_ms="<<percentile(frameTime,99)
                    <<" advance="<<benchmarkAdvance<<" expanded="<<display.expanded<<" debug="<<display.debug<<" size="<<outputWidth<<'x'<<outputHeight
                    <<" presentation="<<presentationModeName(display.presentation.mode)<<" battle="<<battleZoomName(display.presentation.battleZoom)<<" field="<<fieldZoomName(display.presentation.fieldZoom)<<" ui_allocations="<<presentationCache.allocations<<'\n';
                if(story)std::cout<<"BENCHMARK_STATE frame="<<story->frame<<" state="<<storyStateFingerprint(*story)<<" RNG="<<story->randomDraws<<'\n';
            }
            snapshot(*output,outputWidth,outputHeight);
            if(artworkCycle){
                if(!story)throw std::runtime_error("Artwork cycle test requires a game scene");
                const auto before=storyStateFingerprint(*story);const auto inputs=journal.ticks;
                auto alternate=*output;alternate.replace_extension(".alternate.png");
                auto restored=*output;restored.replace_extension(".restored.png");
                toggleArtwork();
                if(pendingArtwork.valid()){pendingArtwork.wait();pollArtwork();}
                if(!mobileArtwork)throw std::runtime_error("Artwork cycle could not load its overlay");
                artworkNoticeUntil={};snapshot(alternate,outputWidth,outputHeight);
                toggleArtwork();artworkNoticeUntil={};snapshot(restored,outputWidth,outputHeight);
                if(before!=storyStateFingerprint(*story)||inputs!=journal.ticks||!stopped.empty())
                    throw std::runtime_error("Live artwork changed story state or introduced a stop");
                std::cout<<"ARTWORK_CYCLE state="<<before<<" inputs="<<inputs<<'\n';
            }
            if(presentationMatrixDirectory)presentationMatrix(*presentationMatrixDirectory);
            if(stateReport){std::ofstream out(*stateReport);if(!out)throw std::runtime_error("Cannot write snapshot state report");writeStopReport(out);}
            if(story){
            std::cout<<"frame="<<frame<<" map="<<story->mapId<<" generation="<<story->mapGeneration<<" awaiting_input="<<(scene->sentences.awaitingInput() || scene->message.active() || scene->nameInput.active)<<" awaiting_key="<<story->loop->awaitingKey()<<" sentence_enabled="<<scene->sentences.enabled()<<" message_mode="<<scene->message.words[FieldMessage::mode]<<" name_menu="<<scene->nameInput.active<<'\n';
            if(!stopped.empty()) std::cout<<"STOP: "<<stopped<<'\n';
            }else std::cout<<"Title screen: "<<frontSnapshot<<" (no game started)\n";
        } else {
            if(stateReport)throw std::runtime_error("State report requires a developer snapshot");
            if(confirmTick || !keyTicks.empty() || !rightTicks.empty() || !downTicks.empty() || !upTicks.empty() || !leftTicks.empty() || !backTicks.empty() || !menuTicks.empty()) throw std::runtime_error("Input ticks are snapshot/test inputs; interactive mode uses key presses");
            if(outputSize || benchmarkFrames || presentationMatrixDirectory)throw std::runtime_error("Snapshot dimensions/benchmark/presentation matrix require --snapshot");
            const auto instance=GetModuleHandleW(nullptr);WNDCLASSW type{};type.lpfnWndProc=windowProc;type.hInstance=instance;
            type.lpszClassName=L"FFSeraphNarration";type.hCursor=LoadCursor(nullptr,IDC_ARROW);
            if(!RegisterClassW(&type)) throw std::runtime_error("Window registration failed");
            RECT rect{0,0,canvasWidth,canvasHeight};AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
            auto window=CreateWindowW(type.lpszClassName,previewWindowTitle.c_str(),WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
            if(!window) throw std::runtime_error("Window creation failed");
            if(frontendDirectory){if(jobMenuSmoke)jobMenuTest(window,*frontendDirectory,menuTownSource,menuWorldSource);else if(abilityMenuSmoke)abilityMenuTest(window,*frontendDirectory,menuTownSource,menuWorldSource);else if(rowMenuSmoke)rowMenuTest(window,*frontendDirectory,menuTownSource,menuWorldSource);else if(systemMenuSmoke)systemMenuTest(window,*frontendDirectory,menuTownSource,menuWorldSource,alternateTestAssets);else frontendTest(window,*frontendDirectory,alternateTestAssets);DestroyWindow(window);}
            else {
                display.applyWindowSize(window);ShowWindow(window,SW_SHOW);display.applyFullscreen(window);UpdateWindow(window);
                runPreviewLoop([&]{SendMessageW(window,WM_TIMER,1,0);});
            }
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';result=1;}
    if(pendingArtwork.valid())pendingArtwork.wait();
    automaticCapture.reset();audio.reset();debugReturn.reset();parkedScenario.reset();titleLogo.reset();format.reset();measuring.reset();measuringImage.reset();font.reset();layoutFont.reset();pixelFamily.reset();pixelFonts.reset();presentationCache.reset();Gdiplus::GdiplusShutdown(token);return result;
}
