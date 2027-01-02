#pragma once
// Scenes on a module's maps (docs/MODULES.md, "Scenes"): what a story lets
// happen, from the tables `scenes`, `scene_steps` and `map_changes` in the
// columns every module shares (FFSentinel docs/modules/format.md). Nothing in
// it belongs to one game.
//
// The rule in words and its reference are FFSentinel's tools/module_scenes.py;
// both walk the same route (tests/fixtures/module_scenes_route.txt), and after
// every step of the game everybody stands on the same square, the same scene
// has come as far and has asked for the same.
#include "travel.h"
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace seraph::neutral {
struct SceneStep {
    enum class Does {say,walk,look,stand,leave,pose,all,wait,story,mark,clock,go,battle,join,part,song,sound,shake,flash,fade,view,give,stone,heal,over};
    Does does=Does::wait;
    int who=-1;                  // whoever leads the party, or a row of `people`
    int x=0,y=0,a=0,b=0;
    bool waits=false;
    std::vector<int> says;       // rows of `talk`
};
struct Scene {
    enum class Begins {come,step,asked,person,clock};
    int row=0,map=-1;            // of `scenes`; of `maps`, -1 any (the countdown)
    Begins begins=Begins::come;
    int x=0,y=0,wide=0,high=0,person=-1;
    When when;
    int once=-1;                 // the mark it sets as it begins, and does not begin again with
    std::vector<SceneStep> steps;
    bool holds(int px,int py) const {return px>=x&&py>=y&&px<x+wide&&py<y+high;}
};
// What a row of `map_changes` says of a map while it is there; -2: as the table `maps` has it.
struct MapChange {int map=0,song=-2,battleSong=-2,wonSong=-2,lostSong=-2;bool peace=false;When when;};

class Scenes {
public:
    Scenes()=default;
    // Throws with a sentence when columns or rows are not what the format says. A module without the tables has none.
    explicit Scenes(const Tables&);
    const std::vector<Scene>& all() const {return scenes_;}
    const MapChange* change(const Story&,int map) const; // the first that is there
private:
    std::vector<Scene> scenes_;
    std::vector<MapChange> changes_;
};

// A module's maps with everybody on them and its scenes, a step of the game at a time.
class StoryStage {
public:
    // The traveller and the story must outlive the stage, and the traveller asks the story from now on.
    StoryStage(const Module&,Traveller&,Story&);
    // One step of the game: the countdown, the scene, everybody. What the scene asks of others is in asked() until the next step.
    void tick(std::optional<unsigned> direction,bool dash=false);
    // The countdown alone, for steps in which nobody moves: in a battle, in the menu, while somebody speaks.
    void passes(){if(story_.clock>0)--story_.clock;}
    // The player asks whoever or whatever is there; a scene may begin.
    Traveller::Answer address();
    // A saved game goes on: no scene runs, and one has come to no map.
    void goOn();

    bool playing() const {return scene_!=nullptr;}
    bool over() const {return over_;}
    bool runOut() const {return story_.clock==0;}        // and nobody has been told yet
    const std::vector<SceneStep>& asked() const {return asked_;} // say and everything that others do, in its order
    const Scenes& scenes() const {return scenes_;}
    const MapChange* change() const {return scenes_.change(story_,traveller_.map());}
    // For the comparison with the reference.
    int row() const {return scene_?scene_->row:-1;}
    std::size_t at() const {return scene_?at_:0;}
    const std::string& log() const {return log_;}
private:
    using Begins=Scene::Begins;
    template<class F> const Scene* first(Begins,F more) const;
    const Scene* first(Begins begins) const;
    void begin(const Scene&);
    void triggers(bool arrived);
    void act();
    void note(const std::string&);
    Traveller& traveller_;
    Story& story_;
    Scenes scenes_;
    const Scene* scene_=nullptr;
    std::size_t at_=0;
    int rest_=0,came_=-1;                                // steps still to wait; the arrivals of the traveller scenes were asked for
    bool over_=false;
    Sent sent_;
    std::vector<SceneStep> asked_;
    std::string log_;
};

// What a scene asks of the rules (join, part, give, stone, heal) is done. False: it is something else, for whoever shows the game.
bool fulfil(Game&,const Rules&,const SceneStep&);

// What a scene does to the picture; it goes on beside the scene, a step of the game at a time.
class Effects {
public:
    void ask(const SceneStep&);                          // shake, flash, fade, view; nothing for the rest
    void tick();
    void clear(){*this={};}
    void came(){view_=View::party;}                      // to another map: the picture follows the party
    // The middle of the picture in dots of the map, when it does not follow the party.
    std::optional<std::array<int,2>> middle(int partyX,int partyY,int dots) const;
    std::array<int,2> trembles() const;                  // by so many dots
    struct Cover {std::uint8_t red=0,green=0,blue=0,alpha=0;};
    Cover flash() const;                                 // over the picture
    int dark() const;                                    // 0 to 255
private:
    int shaken_=0,far_=0,steps_=0;
    int flashed_=0,flashing_=0,colour_=0;
    int faded_=0,fading_=0;
    bool dark_=false;
    int viewed_=0,viewing_=0,x_=0,y_=0;
    enum class View {party,there} view_=View::party;
};
std::string clockWords(int steps);                       // "9:59" of so many steps of the game; the last second is shown until it is over
}
