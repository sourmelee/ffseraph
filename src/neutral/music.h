#pragma once
// The songs of a module as sound (docs/MODULES.md, "Songs on the maps"): reads
// music/, mixes, fades and holds. No device here: whoever has one asks mix()
// for samples (music_sdl.h does), so the tests hear every sample without one.
//
// Anything of the game that wants a song of its own for a while, a battle or
// the few notes of a chest, lays it over the map's with over() and takes it
// away with back(). The map's song stands still meanwhile, to the sample.
#include "songs.h"
#include "../audio_mixer.h"
#include <atomic>
#include <filesystem>
#include <future>
#include <memory>
#include <mutex>
#include <string>

namespace seraph::neutral {
class Music {
public:
    static constexpr double fadeTime=250; // milliseconds the song before takes to fall silent
    // Throws as Songs does. `folder`: the module's.
    Music(const std::filesystem::path& folder,const Tables&,unsigned rate=48000);
    ~Music();
    Music(const Music&)=delete;
    Music& operator=(const Music&)=delete;

    const Songs& songs() const {return songs_;}
    void begin(int mapRow);           // a game begins or goes on here
    void arrive(int mapRow);          // one has come to this map
    void says(int mapRow,const Songs::Said& said) {songs_.says(mapRow,said);} // before begin or arrive
    void over(int number);            // this song, over the map's; a number that cannot be heard is silence
    void back(bool anew=false);       // the map's song again: where it stood, or from its beginning
    bool isOver() const {return over_!=nullptr;}
    bool finished() const;            // the song laid over the map's was played once and is over (or could not be heard)
    int playing() const;              // the number of the song one hears; Songs::silence for none
    int ofTheMap() const {return map_.number();} // the one the map asked for, heard or standing still
    int begun() const {return map_.begun();}

    void loudness(float);             // 0 to 1
    void older(bool);                 // the game's older recordings, where it has some; the song begins again
    bool older() const {return older_;}

    // Time passes: fades go on, songs that were read begin. Called often, from the thread that calls the others.
    void tick(double milliseconds);
    // Waits for the songs that are being read (for tests).
    void settle();
    // `frames` pairs of samples; from any thread.
    void mix(std::int16_t* stereo,std::size_t frames);
    // Why the last song is not heard; empty when there is nothing to say.
    const std::string& said() const {return said_;}
private:
    using Clip=std::shared_ptr<const AudioClip>;
    struct Read {Clip clip;std::string why;};
    // What plays at one time: a song, and the one before it as it fades.
    struct Deck {
        explicit Deck(unsigned rate):mixer(rate){}
        AudioMixer mixer;
        unsigned voice=0;             // of the two that take turns
        double fading=0;              // milliseconds left of the other one
        int number=Songs::silence;
        std::future<Read> coming;     // the file being read
        std::shared_ptr<std::atomic<bool>> unwanted;
    };
    void ask(Deck&,int number);
    void take(Deck&);                 // the file was read: it begins
    void run(Deck&,double milliseconds);
    static Read read(const std::filesystem::path&,Song,Recording,std::shared_ptr<std::atomic<bool>>);
    std::filesystem::path folder_;
    Songs songs_;
    Playing map_;
    std::shared_ptr<Deck> main_,over_;
    mutable std::mutex mutex_;        // guards heard_
    std::shared_ptr<Deck> heard_;     // the deck one hears; the other stands still
    std::vector<std::future<Read>> old_; // files nobody wants any more, until they are read
    unsigned rate_;
    float loudness_=1;
    bool older_=false;
    std::string said_;
};
// A WAV of plain 16-bit samples, one or two channels. Throws with a sentence.
AudioClip readWav(const std::filesystem::path&);
}
