#pragma once
// A story played: the field that tells it (story_field.h) with the menu of
// the module around it. It says which page the story asks for, keeps what a
// saved game needs, and lays out what lies over the map (messages, answers,
// words in the picture, a name to be typed, the map of the world) in the
// menu's look and for every size of a screen. No window is in it.
#include "menu.h"
#include "songs.h"
#include "story_field.h"
#include "travel.h"
#include "../page_style.h"
#include <memory>
#include <string>
#include <vector>

namespace seraph::neutral {
class StoryPlay {
public:
    static bool tells(const Module& module) {return StoryFiles::in(module.tables);}
    // Module and menu must outlive it. A new game of the menu begins with the story's first chapter.
    StoryPlay(const Module&,Menu&,std::uint32_t chance,int chapter=0);
    // What the chapters are called that a new game can begin with (a cheat), each with its number.
    std::vector<std::pair<int,std::string>> chapters() const;
    const StoryField& field() const {return *field_;}
    StoryField& field() {return *field_;}

    // One step of the game. `keys` as the shared field has them (story_field.h).
    enum class Wants {nothing,menu,leave,battle};
    Wants step(std::uint32_t keys,bool confirm);
    bool openMenu();                     // the player wants it; false: not now
    void menuClosed();
    int countWon();                      // the battle the story asks for cannot be fought: it counts as won, and the story goes on. Its formation
    bool mayBeLeft() const {return field_->asks()==StoryField::Asks::nothing;}

    // For a saved game: what the story keeps goes into the game, and comes out of it again when one is loaded.
    void keep();
    void goOn();
    Whereabouts spot() const;            // the map by its name, for the list of saves
    std::string place() const;           // what the place is called

    // A name that is typed.
    bool typing() const {return field_->asks()==StoryField::Asks::name;}
    void type(const std::string&);
    void rubOut();
    void typed(bool kept);               // false: as it was before

    // The letters of the menu's look: what is said from now on is broken into lines by them.
    void letters(const PartyPageStyle&);
    // What lies over the map, one window after the other.
    // First what belongs to the picture and grows dark with it, then what stands over it.
    enum class Lies {inPicture,overIt};
    std::vector<FieldMenuPresentation> pages(const PartyPageStyle&,Lies) const;
    // The map of the world, while the story shows it; else the map with everybody on it.
    ImagePixels picture(StoryArea) const;
private:
    const Module& module_;
    Menu& menu_;
    Ways ways_;
    std::unique_ptr<StoryField> field_;
    std::uint32_t chance_;
    bool open_=false;                    // the menu's window
    void quiet();                        // keeps battles on the way from coming while the rules cannot fight them
    int shopRow() const;
    int mapRow() const;
    std::string placeOf(int map) const;
};
}
