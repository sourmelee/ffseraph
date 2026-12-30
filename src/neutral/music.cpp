#include "music.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <stdexcept>

namespace seraph::neutral {
AudioClip readWav(const std::filesystem::path& path){
    const auto b=Bytes::load(path);
    const auto& d=b.data;
    const auto name=path.filename().u8string();
    const auto wrong=[&](const char* what){return std::runtime_error(name+" "+what);};
    const auto le16=[&](std::size_t at){return unsigned(d[at])|unsigned(d[at+1])<<8;};
    if(d.size()<12||std::memcmp(d.data(),"RIFF",4)!=0||std::memcmp(d.data()+8,"WAVE",4)!=0)throw wrong("is not a WAV file.");
    AudioClip clip;
    for(std::size_t p=12;p+8<=d.size();){
        const std::size_t size=b.le32(p+4),at=p+8;
        if(std::memcmp(d.data()+p,"fmt ",4)==0&&size>=16&&at+16<=d.size()){
            if(le16(at)!=1||le16(at+14)!=16)throw wrong("does not hold plain samples of 16 bits.");
            clip.channels=le16(at+2);clip.rate=b.le32(at+4);
            if((clip.channels!=1&&clip.channels!=2)||clip.rate<8000||clip.rate>192000)throw wrong("has channels or a rate that is not played.");
        }else if(std::memcmp(d.data()+p,"data",4)==0){
            if(!clip.channels)break;
            const auto frames=std::min(size,d.size()-at)/(2*clip.channels);
            clip.samples.resize(frames*clip.channels);
            for(std::size_t i=0;i<clip.samples.size();++i)clip.samples[i]=std::int16_t(le16(at+2*i));
            if(!frames)break;
            return clip;
        }
        if(size>d.size())break;
        p=at+size+(size&1);
    }
    throw wrong("has no samples.");
}

Music::Music(const std::filesystem::path& folder,const Tables& tables,unsigned rate):folder_(folder),songs_(tables),map_(songs_),main_(std::make_shared<Deck>(rate)),heard_(main_),rate_(rate){}
Music::~Music(){
    for(auto* deck:{main_.get(),over_.get()})if(deck&&deck->unwanted)deck->unwanted->store(true);
}

// On its own thread: a song is read and looked through before it is wanted at once.
Music::Read Music::read(const std::filesystem::path& path,Song song,Recording recording,std::shared_ptr<std::atomic<bool>> unwanted){
    try{
        AudioClip clip;
        if(path.extension()==".ogg"){
            const auto stream=openVorbisStreamFile(path,*unwanted);
            if(!stream)return {};
            clip=*stream; // shares the bytes of the file
        }else clip=readWav(path);
        const auto frames=clip.frames();
        if(const auto round=roundOf(song,recording,frames)){
            // What the file itself says of a loop holds where the table says nothing.
            if(recording.first<0||recording.last<=recording.first){if(!clip.loop)clip.loop=AudioLoop{0,unsigned(frames)};}
            else clip.loop=AudioLoop{unsigned(round->first),unsigned(round->last-round->first+1)};
        }else clip.loop=AudioLoop{0,unsigned(lastOf(recording,frames)+1)};
        return {std::make_shared<AudioClip>(std::move(clip)),{}};
    }catch(const std::exception& e){return {{},e.what()};}
}
void Music::ask(Deck& deck,int number){
    if(deck.unwanted)deck.unwanted->store(true);
    if(deck.coming.valid())old_.push_back(std::move(deck.coming));
    deck.number=number;
    // The one before falls silent at once, not when the next was read.
    if(deck.mixer.playing(deck.voice)){
        if(deck.fading>0)deck.mixer.stop(deck.voice^1u);
        deck.voice^=1u;deck.fading=fadeTime;
    }
    const auto* song=songs_.find(number);
    if(!song||!song->heard())return;
    const auto& recording=older_&&!song->older.file.empty()?song->older:song->now;
    deck.unwanted=std::make_shared<std::atomic<bool>>(false);
    deck.coming=std::async(std::launch::async,read,folder_/"music"/std::filesystem::u8path(recording.file),*song,recording,deck.unwanted);
}
void Music::take(Deck& deck){
    auto got=deck.coming.get();
    said_=got.why.empty()?std::string():"A song cannot be heard: "+got.why;
    if(!got.clip)return;
    const auto* song=songs_.find(deck.number);
    try{
        deck.mixer.gain(deck.voice,1);
        deck.mixer.play(deck.voice,got.clip,song&&song->repeats);
    }catch(const std::exception& e){said_=std::string("A song cannot be heard: ")+e.what();}
}
void Music::run(Deck& deck,double milliseconds){
    if(deck.fading>0){
        deck.fading=std::max(0.0,deck.fading-milliseconds);
        if(deck.fading>0)deck.mixer.gain(deck.voice^1u,float(deck.fading/fadeTime));
        else deck.mixer.stop(deck.voice^1u);
    }
    if(deck.coming.valid()&&deck.coming.wait_for(std::chrono::seconds(0))==std::future_status::ready)take(deck);
}
void Music::tick(double milliseconds){
    run(over_?*over_:*main_,milliseconds); // what stands still does not fade either
    old_.erase(std::remove_if(old_.begin(),old_.end(),[](auto& f){return f.wait_for(std::chrono::seconds(0))==std::future_status::ready;}),old_.end());
}
void Music::settle(){for(auto* deck:{main_.get(),over_.get()})if(deck&&deck->coming.valid()){deck->coming.wait();take(*deck);}}

void Music::begin(int mapRow){
    back();
    map_.begin(mapRow);
    ask(*main_,map_.number());
}
void Music::arrive(int mapRow){if(map_.arrive(mapRow))ask(*main_,map_.number());}
void Music::over(int number){
    auto deck=std::make_shared<Deck>(rate_);
    deck->mixer.master(loudness_);
    if(over_&&over_->unwanted)over_->unwanted->store(true);
    if(over_&&over_->coming.valid())old_.push_back(std::move(over_->coming));
    over_=std::move(deck);
    ask(*over_,number);
    const std::lock_guard lock(mutex_);
    heard_=over_;
}
void Music::back(bool anew){
    if(!over_)return;
    if(over_->unwanted)over_->unwanted->store(true);
    if(over_->coming.valid())old_.push_back(std::move(over_->coming));
    if(anew)ask(*main_,map_.number());
    {
        const std::lock_guard lock(mutex_);
        heard_=main_;
    }
    over_.reset();
}
bool Music::finished() const {return over_&&!over_->coming.valid()&&!over_->mixer.playing(over_->voice);}
int Music::playing() const {
    if(!over_)return map_.number();
    const auto* song=songs_.find(over_->number);
    return song&&song->heard()?over_->number:Songs::silence;
}
void Music::loudness(float value){
    value=std::clamp(value,0.0F,1.0F);
    if(value==loudness_)return;
    loudness_=value;
    main_->mixer.master(value);
    if(over_)over_->mixer.master(value);
}
void Music::older(bool value){
    if(value==older_)return;
    older_=value;
    if(main_->number!=Songs::silence)ask(*main_,main_->number);
    if(over_)ask(*over_,over_->number);
}
void Music::mix(std::int16_t* stereo,std::size_t frames){
    std::shared_ptr<Deck> deck;
    {const std::lock_guard lock(mutex_);deck=heard_;}
    deck->mixer.mix(stereo,frames);
}
}
