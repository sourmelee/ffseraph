#include "audio_test_output.h"
#include "audio_settings.h"
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
using namespace seraph;
using namespace std::chrono_literals;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class Predicate> void until(Predicate ready) {
    const auto end=std::chrono::steady_clock::now()+10s;
    while(!ready()){if(std::chrono::steady_clock::now()>end)throw std::runtime_error("Audio worker did not finish bounded test work");std::this_thread::sleep_for(1ms);}
}
std::shared_ptr<const AudioClip> pcm(unsigned samples=32) {auto clip=std::make_shared<AudioClip>();clip->rate=44100;clip->channels=1;clip->samples.assign(samples,123);return clip;}
struct ManualMusic:MusicLoader {
    std::filesystem::path wanted;std::map<std::filesystem::path,MusicLoadResult> results;
    void request(const std::filesystem::path& path) override{wanted=path;}
    void prefetch(const std::filesystem::path&) override{}
    MusicLoadResult poll(const std::filesystem::path& path) override{const auto it=results.find(path);return it==results.end()?MusicLoadResult{}:it->second;}
    void cancel() override{wanted.clear();}
    MusicCacheStats stats() const override{return {};}
    void ready(const std::filesystem::path& path){results[path]={MusicLoadState::ready,pcm(),{}};}
};
void ownership(const std::filesystem::path& root) {
    auto sink=std::make_unique<TestAudioOutput>();auto* output=sink.get();auto loader=std::make_unique<ManualMusic>();auto* worker=loader.get();AudioRuntime audio(root,std::move(sink),std::move(loader));
    AudioCatalog catalog(root);FieldSceneServices scene(Bytes::load(root/"field_constant.dat"));scene.bgmFade.emplace();
    const auto normal=catalog.path(0,1),chip=catalog.path(0,1,Soundtrack::chiptune);
    scene.reserveBgm(1,false);audio.synchronize(scene);require(audio.loading() && !output->playing(0),"Pending decode was reported as playback");
    worker->ready(normal);require(audio.pump(&scene) && output->playing(0) && audio.channels()[0].file==normal && scene.playingBgm==1,"Ready PCM/status not handed off on caller thread");
    auto initialStarts=audio.channels()[0].starts;scene.reserveBgm(1,false);audio.synchronize(scene);require(audio.channels()[0].starts==initialStarts,"Between-frame handoff caused a false same-track restart");
    scene.bgmFade->set(0,24);audio.synchronize(scene);const auto elapsed=scene.bgmFade->elapsed;const auto gain=audio.channels()[0].gain;
    audio.setSoundtrack(Soundtrack::chiptune);require(audio.loading() && output->playing(0) && audio.channels()[0].file==normal,"Soundtrack load interrupted current music");
    audio.setMuted(true);audio.setVolume(70);require(output->masterVolume==0,"Controls blocked behind music load");
    worker->ready(chip);audio.pump();require(audio.channels()[0].file==chip && audio.channels()[0].gain==gain && scene.bgmFade->elapsed==elapsed,"Soundtrack pump changed gain/fade clock");
    auto starts=audio.channels()[0].starts;audio.setSoundtrack(Soundtrack::original);audio.setSoundtrack(Soundtrack::chiptune);audio.pump();
    require(audio.channels()[0].starts==starts && !audio.loading(),"Reversing a pending switch restarted the selected active track");
    scene.reserveBgm(27,false);audio.synchronize(scene);const auto fallback=catalog.path(0,27);worker->ready(fallback);audio.pump();starts=audio.channels()[0].starts;
    audio.setSoundtrack(Soundtrack::original);audio.pump();require(audio.channels()[0].starts==starts && audio.channels()[0].file==fallback,"Missing variant fallback restarted identical PCM");
    scene.reserveBgm(31,false);audio.synchronize(scene);const auto stale=worker->wanted;scene.reserveBgm(0,false);audio.synchronize(scene);worker->ready(stale);audio.pump();
    require(!output->playing(0) && !audio.loading(),"Stale decode restarted music after stop");
    scene.reserveBgm(18,false);audio.synchronize(scene);const auto old=worker->wanted;scene.reserveBgm(21,false);audio.synchronize(scene);const auto latest=worker->wanted;
    worker->ready(old);require(!audio.pump() && audio.loading(),"Superseded request played stale PCM");worker->ready(latest);audio.pump();require(audio.channels()[0].id==21,"Latest music request did not win");
    scene.reserveBgm(32,false);audio.synchronize(scene);scene.bgmFade->set(0,1);audio.synchronize(scene);worker->ready(worker->wanted);audio.pump();
    require(audio.loading() && audio.channels()[0].id==21,"Completed load bypassed a deferred fade stop");audio.synchronize(scene);require(!audio.loading() && !output->playing(0),"Fade stop failed to cancel pending music");
    scene.reserveBgm(1,false);audio.synchronize(scene);audio.pump();scene.reserveBgm(33,false);audio.synchronize(scene);
    worker->results[worker->wanted]={MusicLoadState::failed,{},"decoder failure"};audio.pump();require(audio.warning()=="decoder failure" && output->playing(0) && audio.channels()[0].id==1,"Load failure discarded current playback or was hidden");
    std::cout<<"Pending music: old playback, latest request, stop/fade cancellation, variant fallback and error ownership pass\n";
}
void background() {
    const auto main=std::this_thread::get_id();std::atomic<bool> entered{false},decodedOffThread{false};
    auto loader=createBackgroundMusicLoader(128,[&](const auto& path,const auto& cancelled){
        decodedOffThread.store(std::this_thread::get_id()!=main);
        if(path=="slow"){entered.store(true);while(!cancelled.load())std::this_thread::sleep_for(1ms);}
        return pcm(); // Deliberately return stale data after cancellation; the worker must discard it.
    });
    loader->request("slow");until([&]{return entered.load();});require(loader->poll("slow").state==MusicLoadState::waiting,"Worker blocked the requesting thread");
    loader->request("latest");MusicLoadResult ready;until([&]{ready=loader->poll("latest");return ready.state==MusicLoadState::ready;});
    require(decodedOffThread.load() && loader->poll("slow").state==MusicLoadState::waiting && loader->stats().cancelled==1,"Worker thread/cancel ownership");
    auto held=ready.clip;loader->request("other");until([&]{return loader->poll("other").state==MusicLoadState::ready;});loader->request("latest");
    require(loader->poll("latest").state==MusicLoadState::ready && loader->stats().hits>0,"Warm cache did not return ready PCM");
    loader->prefetch("third");until([&]{return loader->poll("third").state==MusicLoadState::ready;});
    require(loader->stats().bytes<=128 && loader->stats().entries==2 && loader->poll("other").state==MusicLoadState::waiting && held->samples.front()==123,"LRU budget or retained PCM lifetime");
    entered.store(false);loader->request("slow");until([&]{return entered.load();});const auto before=std::chrono::steady_clock::now();loader.reset();
    require(std::chrono::steady_clock::now()-before<2s,"Closing waited for an entire music decode");
    auto oversized=createBackgroundMusicLoader(128,[](const auto&,const auto&){auto clip=std::make_shared<AudioClip>();clip->rate=44100;clip->channels=1;clip->samples.assign(32,123);clip->samples.reserve(256);return clip;});oversized->request("large");until([&]{ready=oversized->poll("large");return ready.state==MusicLoadState::ready;});
    require(oversized->stats().bytes==0 && ready.clip->samples.size()==32,"Oversized handoff bypassed cache budget");
    std::cout<<"Worker cancellation, nonblocking caller, bounded cache, prefetch and shutdown pass\n";
}
void variantsAndDecoder(const std::filesystem::path& root) {
    AudioCatalog catalog(root);unsigned normal=0,alternate=0;
    for(int id=1;id<=45;++id)if(std::filesystem::exists(catalog.path(0,id))) {
        ++normal;const auto file=catalog.path(0,id,Soundtrack::chiptune);
        if(file!=catalog.path(0,id))++alternate;else require(id==27 || id==43,"Unexpected missing Chiptune fallback");
    }
    require(normal==44 && alternate==42 && catalog.path(2,19,Soundtrack::chiptune)==catalog.path(2,19),"Original/Chiptune/effect inventory");
    std::atomic<bool> cancel{false};
    for(int id:{1,31})for(auto style:{Soundtrack::original,Soundtrack::chiptune}) {
        const auto data=Bytes::load(catalog.path(0,id,style));const auto original=decodeVorbis(data);const auto chunked=decodeVorbisCancellable(data,cancel);
        require(chunked && chunked->rate==original.rate && chunked->channels==original.channels && chunked->samples==original.samples,"Cancellable decoder changed PCM output");
    }
    cancel.store(true);require(!decodeVorbisCancellable(Bytes::load(catalog.path(0,1)),cancel),"Cancelled decode returned PCM");
    std::cout<<"44 Original / 42 Chiptune tracks, two original fallbacks, four exact PCM comparisons pass\n";
}
void settings(const std::filesystem::path& build) {
    const auto file=build/"audio-preferences-test.cfg";std::error_code ignored;std::filesystem::remove(file,ignored);
    auto p=loadAudioPreferences(file);require(p.volume==50 && !p.muted && p.soundtrack==Soundtrack::original,"Missing preferences default");
    saveAudioPreferences(file,{70,true,Soundtrack::chiptune});p=loadAudioPreferences(file);require(p.volume==70 && p.muted && p.soundtrack==Soundtrack::chiptune,"Preferences round trip");
    saveAudioPreferences(file,{30,false,Soundtrack::original});p=loadAudioPreferences(file);require(p.volume==30 && !p.muted && p.soundtrack==Soundtrack::original,"Atomic preferences replacement");
    {std::ofstream out(file);out<<"FFSERAPH_AUDIO_OPTIONS 1\nvolume 999\nmuted 0\nsoundtrack chiptune\n";}
    p=loadAudioPreferences(file);require(p.volume==50 && p.soundtrack==Soundtrack::original,"Invalid preferences were accepted");
    {std::ofstream out(file);out<<"FFSERAPH_AUDIO_OPTIONS 2\nvolume 10\nmuted 1\nsoundtrack chiptune\n";}
    require(loadAudioPreferences(file).volume==50,"Unknown settings version was accepted");std::filesystem::remove(file);
    std::cout<<"Saved preferences replacement, validation and defaults pass\n";
}
#ifdef _WIN32
void device(const std::filesystem::path& root) {
    auto sink=createWindowsAudioOutput();auto* output=sink.get();AudioRuntime audio(root,std::move(sink));audio.setVolume(20);
    FieldSceneServices scene(Bytes::load(root/"field_constant.dat"));scene.bgmFade.emplace();scene.reserveBgm(1,false);
    const auto start=std::chrono::steady_clock::now();audio.synchronize(scene);const auto returned=std::chrono::steady_clock::now();
    until([&]{audio.pump();return !audio.loading();});require(audio.warning().empty() && audio.channels()[0].file.filename()=="snd0_1.ogg","Cold background music playback");
    std::this_thread::sleep_for(80ms);require(output->framesPlayed(0)>0,"Background PCM did not reach Windows output");
    audio.setSoundtrack(Soundtrack::chiptune);require(output->playing(0) && audio.channels()[0].file.filename()=="snd0_1.ogg","Loading a variant stopped current Windows output");
    until([&]{audio.pump();return !audio.loading();});require(audio.warning().empty() && audio.channels()[0].file.filename()=="sndc0_1.ogg","Chiptune PCM handoff");
    audio.setMuted(true);std::this_thread::sleep_for(80ms);require(output->framesPlayed(0)>0,"Chiptune source failed to process PCM");
    audio.setSoundtrack(Soundtrack::original);audio.pump();require(!audio.loading() && audio.channels()[0].file.filename()=="snd0_1.ogg" && audio.cacheStats().hits>0,"Warm Original cache handoff");
    scene.reserveBgm(0,false);audio.synchronize(scene);require(!output->playing(0) && !audio.loading(),"Background Windows source stop");
    std::cout<<"WINDOWS_ASYNC cold_submit_us="<<std::chrono::duration_cast<std::chrono::microseconds>(returned-start).count()<<" original_and_chiptune=processed cache_hits="<<audio.cacheStats().hits<<" cache_bytes="<<audio.cacheStats().bytes<<'\n';
}
#endif
int main(int argc,char** argv){try{require(argc==3 || argc==4,"Expected retail assets and test output directory");
#ifdef _WIN32
    if(argc==4){require(std::string(argv[3])=="--device","Unknown loading test option");device(argv[1]);return 0;}
#endif
    ownership(argv[1]);background();variantsAndDecoder(argv[1]);settings(argv[2]);return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
