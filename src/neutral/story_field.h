#pragma once
// The field of a module whose story is told by its own events: a map with
// everybody on it, one who walks, and the event machine this program shares
// with Final Fantasy Dimensions (docs/MODULES.md, "The story on the shared
// event machine").
//
// The machine and everything on the map (actors, walking, the motor, the
// camera, messages, effects) are the shared field's. Final Fantasy
// Dimensions' own core drives them with its FieldStoryRuntime; that core is
// sealed, and this is the neutral core's driver beside it, frame for frame
// the same (tools/neutral_story_check.cpp plays both). What differs is
// where things come from and go to: files through StoryFiles, the party
// through StoryPeople and the module's rules, songs through the module's
// table `songs`.
//
// What the story asks of whoever runs the game (a menu, a shop, a place to
// save) is `asks`: the field stands still until answered() is called.
//
// Not here yet: a battle. The story's own battles, and those one meets on
// the way, count as won at once; `fights` says how many there were.
#include "story_data.h"
#include "story_people.h"
#include "../field_actor_commands.h"
#include "../field_actors.h"
#include "../field_control.h"
#include "../field_modes.h"
#include "../field_motor.h"
#include "../field_runtime.h"
#include "../field_world_map.h"
#include "../portable_random.h"
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace seraph::neutral {
// How long a song of the module is, for a story that waits for one to end.
class StorySongs {
public:
    static constexpr int jingles=200;       // the songs of bank 1 stand in the table with so much more
    static int number(int bank,int id) {return id>0?id+(bank?jingles:0):0;}
    StorySongs(std::filesystem::path moduleFolder,const Tables&);
    void reserve(int bank,int id,unsigned frame,bool restart) {clock_.reserve(bank,id,frame,restart);}
    void fade(const FieldBgmFade& fade,unsigned frame) {clock_.fade(fade,frame);}
    bool playing(unsigned frame) const;
    const FieldMusicClock& clock() const {return clock_;}
private:
    std::filesystem::path folder_;
    struct Song {std::string file;bool repeats=true;};
    std::map<int,Song> songs_;
    FieldMusicClock clock_;
    mutable std::map<std::pair<int,int>,std::optional<unsigned>> lengths_;
};

// A picture that moves on the map: somebody, a shadow, what lies behind the tiles.
struct StoryAnimation {
    std::shared_ptr<const BattleAnimation> data;
    std::vector<int> textures;
    FieldActorAnimationState clock;
    void release() {data.reset();textures.clear();clock={};}
};
// The rectangle of the world that is drawn: the original's window, or more of it around.
struct StoryArea {int x=0,y=0,width=640,height=384;};

class StoryField {
public:
    // All must outlive it. The game is a new one of the module's rules; begin() or resume() says what becomes of it.
    StoryField(const Module&,const Rules&,Game&,std::uint32_t seed);
    ~StoryField();
    StoryField(const StoryField&)=delete;
    StoryField& operator=(const StoryField&)=delete;

    void begin(int chapter=0);          // a new game from the beginning of a chapter, with the party that chapter begins with
    std::vector<int> chapters() const;  // those that can be begun
    // The square a saved game goes on from. The banks are as they were saved (saved()).
    struct Spot {int map=-1,layer=0,x=0,y=0,facing=1;};
    void enter(const Spot&);            // comes to a map, as a loaded game does
    Spot spot() const;
    int chapter() const {return banks.story.value_or(0);}

    // One step of the game, a thirtieth of a second. `keys`: the shared field's own bits, held; `confirm`: pressed now.
    FieldDispatch tick(std::uint32_t keys,bool confirm);
    ImagePixels draw(StoryArea={}) const;
    // What lies over the whole window: a colour that fades, a flash.
    std::vector<std::uint32_t> fades() const;

    // What the story, or its field, waits for.
    enum class Asks {nothing,menu,shop,save,lineUp,name,help,worldMap,chapterEnd,theEnd};
    Asks asks() const {return asks_;}
    const FieldShopDefinition& shop() const {return shop_;}
    std::string shopTitle();
    void answered(bool kept=false);     // the menu, the shop or the page is closed. `kept`: the game was saved
    void openMenu();                    // the player wants the menu; only where mayOpenMenu()
    bool mayOpenMenu() const;
    void gameChanged() {people.show();} // somebody else has changed the game: a menu, a shop

    // What was fought: a formation of the story's own (or one that was met), counted as won at once.
    struct Fight {int formation=-1,backdrop=-1;bool told=false;};
    const std::vector<Fight>& fights() const {return fights_;}

    // For whoever has a loudspeaker, asked once after every step: what begins now, as the shared field has reserved it.
    struct Heard {
        std::optional<int> song;        // of the table `songs`; 0: silence
        bool anew=false;                // from its beginning also when it is the one that plays
        float loud=1;                   // a fade of the story, 0 to 1
        std::array<std::optional<int>,2> sounds; // of two voices: a sound of the story, -1 the one that plays ends
    };
    Heard heard();

    // Everything the shared field reads and writes, by the names the shared code gives it.
    FieldBanks banks;
    FieldSceneServices scene;
    StoryPeople people;
    FieldResources resources;
    std::unique_ptr<FieldActors> actors;
    std::unique_ptr<FieldEventLoop> loop;
    FieldTileMap map;
    std::vector<FieldEvent> local;
    std::array<std::vector<FieldChip>,2> chipAttributes;
    std::array<StoryAnimation,64> characterAnimations;
    std::array<StoryAnimation,65> shadows;
    std::array<std::unique_ptr<StoryAnimation>,3> farAnimations;
    std::unique_ptr<StoryAnimation> background;
    std::vector<FieldScrollLayer> scroll;
    struct Work {
        std::array<std::uint32_t,22> selection{};
        std::array<int,18> select{};
        std::array<int,16> shake{};
        std::array<int,12> farWork{};
        std::array<int,8> background{};
        bool messageSkipMode=false,mapNameEnabled=false,headerMapNameEnabled=false;
        int mapNameId=0,miniMapMode=0,nextMiniMapMode=0;
    } work;
    FieldModeWork modeWork;
    StorySongs songs;
    FieldControlState playerControl;
    FieldNames names;
    std::vector<std::string> mapNames;
    BattleEncounter battle;
    FieldBattleGame game;
    std::uint32_t mapAge=0;
    unsigned frame=0,mapGeneration=0,randomDraws=0;
    int mapId=-1,controlMember=-1,lookActorSlot=-1;
    std::optional<FieldWorldMap> worldMap;

    // What the banks hold beyond a map, for a saved game: whole pages, whichever the chapter has open.
    struct Saved {
        int chapter=0;
        std::vector<std::uint32_t> flags;
        std::vector<std::int32_t> variables;
        std::optional<std::array<std::int32_t,4>> dungeon;
        std::uint32_t entered=0,appFlags=0;
        std::array<int,5> remembers{10,10,10,10,10};
        std::vector<StoryPeople::Look> looks;
        std::vector<std::string> names;
        int song=-1;
        Spot spot;
    };
    Saved saved() const;
    void resume(const Saved&);          // goes on from there: the game itself is as it was loaded already
    // The same as bytes, for Game::tale. Reading throws a sentence for the player when they are not of this form.
    static std::vector<std::uint8_t> bytes(const Saved&);
    static Saved fromBytes(const std::vector<std::uint8_t>&);
    const std::string& systemMessage(int id) const {return systemWords_.at(std::size_t(id));}
    std::string storyText(const std::string&);
    std::string said(int message);      // a message of the chapter
    // How wide letters are, so that a message fits the window it is shown in: for a line of so many of the original's dots. Without it every letter has ten.
    std::function<SentenceMeasure(int width)> messageLetters;
    std::string mapName() const;        // empty when the place shows none
    const Bytes& constants() const {return constants_;}
private:
    const Module& module_;
    const Rules& rules_;
    Game& game_;
    StoryFiles files_;
    Bytes constants_,characterData_,resourceData_,types_,mapBytes_;
    std::vector<ScenarioStart> chapters_;
    int loadedChapter_=-1,commonChapter_=-1;
    std::vector<MapPackEntry> index_;
    std::vector<FieldEvent> common_;
    StoryMessages words_;
    std::vector<std::string> systemWords_,itemNames_;
    std::vector<std::shared_ptr<const BattleAnimation>> resourceParents_;
    PortableMt19937 random_;
    std::unique_ptr<FieldActorCommands> actorCommands_;
    std::uint32_t previousKeys_=0;
    FieldScriptKeys scriptKeys_;
    unsigned observers_=0;
    bool loading_=false;
    Asks asks_=Asks::nothing;
    FieldShopDefinition shop_;
    std::vector<Fight> fights_;
    int songNow_=-1;
    float loud_=1;
    bool fallsSilent_=false;
    int breaking_=-1;                   // the effect that breaks the picture up before a battle
    bool breaks_=false;
    std::map<std::uint32_t,int> effectImages_; // numbers under which the shared resources keep the pictures of effects

    int random(int bound);
    void meetMachine();                 // gives the shared machine what it asks for
    std::shared_ptr<FieldEffects> effects() const;
    Bytes readMap(int id) const;
    void loadChapter(int chapter,int destination);
    void loadCommon();
    FieldMessageContent layout(int bank,int id,int width);
    std::string itemName(int);
    void releaseProcess();
    void initInit();
    void loadMap(const std::array<std::int32_t,6>&);
    void initScroll();
    void bindCharacter(unsigned);
    void setControlMember(int position);
    int controlPosition() const;
    void loadShadow();
    std::shared_ptr<const BattleAnimation> resourceParent(unsigned entry);
    void loadFar(int entry,int palette);
    void loadBackground(int entry,int palette,int speedX,int speedY);
    std::vector<int> bindFieldResourceImages(const BattleAnimation&,int palette);
    void transition();
    void moveActors(bool dash);
    void moveAutomatic(unsigned slot);
    void movePlayer(unsigned slot,bool dash);
    FieldEventSelection playerSelection() const;
    void finishPlayerInput(bool selectPressed);
    void moveView();
    void fight();
    FieldDispatch step(std::uint32_t keys,bool confirm);
    friend struct StoryDrawing;
};
}
