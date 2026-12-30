#pragma once
// The songs of a module and which of them plays (docs/MODULES.md, "Songs on
// the maps"): the tables `songs` and `maps`, read by the columns every game's
// builder writes (FFSentinel docs/modules/format.md). No sound here: music.h
// makes it.
//
// The rule is FFSentinel's tools/module_songs.py, which walks the same routes:
// both must play the same song, begun as often, after every way.
#include "core/tables.h"
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace seraph::neutral {
// One recording of a song: a file of music/, and what of it comes round.
struct Recording {
    std::string file;                 // NAME.ogg or NAME.wav; empty: there is none that can be played
    std::int64_t first=-1,last=-1;    // samples; -1: the whole file
};
struct Song {
    int number=0;                     // what maps and scripts call it by; below -1: they have no number for it, and this one is the program's own
    std::string name;                 // its title; may be empty
    Recording now,older;              // older: the game's own earlier recording, when it has two
    bool repeats=true;                // false: it is played once
    bool heard() const {return !now.file.empty();}
};

class Songs {
public:
    static constexpr int silence=-1;  // nothing plays
    static constexpr int nothing=-1;  // what a map says that says nothing: what plays goes on
    static constexpr int asBefore=-2; // what the story says of a map's song that it leaves to the table `maps`
    struct Said {int song=asBefore,battle=asBefore,won=asBefore,lost=asBefore;};
    Songs()=default;
    // Throws with a sentence when a column or a row is not what the format says. A module without the table has none.
    explicit Songs(const Tables&);
    const std::vector<Song>& all() const {return songs_;} // in the order of the table
    const Song* find(int number) const;
    int of(int mapRow) const;         // the number the map says; `nothing` for a row that is none
    int ofBattle(int mapRow,int battleRow) const; // laid over the map's as a battle begins there: the battle's own, else the map's for battles; `nothing`: the map's goes on
    int ofVictory(int mapRow) const;  // laid over it when the battle is won; `nothing`: what plays goes on
    int ofDefeat(int mapRow) const;   // heard when the game is over; `nothing`: silence
    // The story has other songs for this map (scenes.h, MapChange); for one map at a time.
    void says(int mapRow,const Said& said) {told_=mapRow;said_=said;}
    bool any() const;                 // one of them can be heard
    bool twoRecordings() const;       // one of them has an older recording
private:
    std::vector<Song> songs_;
    std::map<int,std::size_t> numbers_;
    int told_=-1;                     // the map said_ is about
    Said said_;
    int at(const std::vector<int>& rows,int row,int told) const;
    std::vector<int> maps_,fought_,won_,lost_,battles_; // rows of maps: song, battle_song, won_song, lost_song; rows of battles: song
};

// Which song plays, by the rule. `begun` counts how often one was begun.
class Playing {
public:
    // Songs must outlive it.
    explicit Playing(const Songs& songs):songs_(&songs){}
    // One has come to a map. True: another song plays now, from its beginning, or none.
    bool arrive(int mapRow);
    // A game begins, or goes on: as if one had come to the map from a place without a song.
    void begin(int mapRow){number_=Songs::silence;arrive(mapRow);}
    int number() const {return number_;}
    int begun() const {return begun_;}
private:
    const Songs* songs_;
    int number_=Songs::silence,begun_=0;
};

// What of a recording of `frames` samples comes round: its first and its last sample; nothing when it is played once.
// `end` is the last sample that is heard of one that is played once.
struct Round {std::uint64_t first=0,last=0;};
std::optional<Round> roundOf(const Song&,const Recording&,std::uint64_t frames);
std::uint64_t lastOf(const Recording&,std::uint64_t frames);
}
