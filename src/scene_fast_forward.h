#pragma once
// Fast-forward of scenes already seen (docs/PORTABILITY_DECISIONS.md).
//
// "Seen" is decided per piece of dialogue, not per event: a fingerprint of
// the speaker and laid-out lines of each field message or sentence the player
// has had on screen, kept in one file per profile. One event can show
// different text later in the story, so this stops at anything new.
//
// While active the frontend runs `speed` simulation steps per displayed frame
// and uses the confirm this class returns. Those are ordinary recorded
// inputs: nothing about the game's rules changes, so no Assisted mark. It
// stops at new dialogue, every choice or text entry, menus, shops, saving,
// battles and when the scene ends.
#include "field_story.h"
#include <cstdint>
#include <filesystem>
#include <set>

namespace seraph {
class SceneFastForward {
public:
    static constexpr int speed=8;
    enum class Stop {none,ended,newText,choice,battle};
    struct Step {bool confirm=false;Stop stop=Stop::none;};

    std::filesystem::path file; // Empty: seen text is kept for this session only.
    bool load();   // Missing file is an empty set; false when the file is damaged.
    void flush();  // Writes pending seen text; throws when the file cannot be written.

    // A field scene is running: a synchronous event owns the field.
    static bool sceneRunning(const FieldStoryRuntime&);
    // Something the player must decide is open (choice, name entry, menu, shop, save).
    static bool decisionOpen(const FieldStoryRuntime&);
    // Fingerprint of the dialogue on screen, if any.
    static std::optional<std::uint64_t> shownText(const FieldStoryRuntime&);

    bool seen(std::uint64_t text) const {return seen_.count(text)!=0;}
    // The fast-forward control may start now.
    bool available(const FieldStoryRuntime&) const;
    bool start(const FieldStoryRuntime&);
    void stop() {active_=false;}
    bool active() const {return active_;}
    // Once per simulation step, before the input is built. When fast-forward
    // is active, says whether to press confirm or stop; afterwards (or when
    // inactive) records the dialogue on screen as seen.
    Step advance(const FieldStoryRuntime&);
    bool dirty() const {return dirty_;}
private:
    std::set<std::uint64_t> seen_;
    bool active_=false,dirty_=false;
    int phase_=0,idle_=0; // idle_: steps with no scene and no text (map changes inside a scene).
};
}
