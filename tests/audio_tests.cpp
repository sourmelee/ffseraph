#include "audio_test_output.h"
#include <algorithm>
#include <fstream>
#include <cstring>
#include <iostream>
#include <thread>
#include <chrono>
#include <cmath>
using namespace seraph;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void fades(const std::filesystem::path& file) {
    std::ifstream in(file);std::string header;std::getline(in,header);require(header=="SERAPH_AUDIO_FADE_ARM_V1","ARM sound-fade fixture header");
    int mode,elapsed,duration,volume,n=0;std::uint32_t outMode,outElapsed,ret,pending,kind,id;std::int64_t bits;
    while(in>>mode>>elapsed>>duration>>volume>>outMode>>outElapsed>>ret>>bits>>pending>>kind>>id) {
        FieldBgmFade state{mode,elapsed,duration};const auto step=advanceAudioFade(state,volume);
        require(std::uint32_t(state.mode)==outMode && std::uint32_t(state.elapsed)==outElapsed && state.duration==duration && step.complete==bool(ret),"ARM fade clock/return mismatch");
        require(step.stop==bool(pending) && kind==(step.stop?0xffffffffU:7) && id==(step.stop?0U:31),"ARM deferred stop state mismatch");
        require(step.gain.has_value()==(bits!=-1),"ARM fade volume call mismatch");
        if(step.gain){std::uint32_t actual;std::memcpy(&actual,&*step.gain,4);require(actual==std::uint32_t(bits),"ARM fade float volume bits mismatch");}++n;
    }
    require(n==512,"ARM sound-fade inventory");std::cout<<n<<" original sound-fade records pass\n";
}
void assets(const std::filesystem::path& root) {
    unsigned n=0;std::uint64_t frames=0;
    for(const auto& file:std::filesystem::directory_iterator(root))if(file.path().extension()==".ogg") {
        const auto clip=decodeVorbis(Bytes::load(file.path()));require(clip.frames()>0 && clip.channels>=1 && clip.channels<=2,"Retail audio format");frames+=clip.frames();++n;
    }
    require(n==261,"Original Ogg asset inventory");
    AudioCatalog catalog(root);require(catalog.path(0,31).filename()=="snd0_31.ogg" && catalog.path(2,19).filename()=="snd2_19.ogg","Original bank/ID path");
    require(catalog.loops(0,1) && !catalog.loops(0,2) && !catalog.loops(1,1) && catalog.loops(2,15) && !catalog.loops(2,1) && !catalog.loops(2,199),"Original loop flag table/sentinel behavior");
    const auto select=catalog.load(2,1);require(std::any_of(select->samples.begin(),select->samples.end(),[](auto v){return v!=0;}),"Menu effect decoded to silence");
    require(catalog.load(2,1)==select,"Effect buffer cache lifetime");
    const auto checkLoop=[&](int id,Soundtrack variant,unsigned start,unsigned end) {
        const auto bytes=Bytes::load(catalog.path(0,id,variant));
        const auto clip=decodeVorbis(bytes);
        const std::atomic<bool> cancelled{false};
        const auto background=decodeVorbisFile(catalog.path(0,id,variant),cancelled);
        for(const auto* decoded:{&clip,background.get()}) {
            require(decoded->loop && decoded->loop->start==start && decoded->loop->length==end-start,
                "Retail BGM loop does not match the original sample interval");
        }
    };
    checkLoop(1,Soundtrack::original,283196,5687782);
    checkLoop(1,Soundtrack::chiptune,1627932,6582178);
    checkLoop(31,Soundtrack::original,315619,1704762);
    checkLoop(31,Soundtrack::chiptune,536828,1926004);
    require(!select->loop,"Untagged menu effect gained a custom loop interval");
    bool failed=false;try{decodeVorbis(Bytes{{0,1,2,3,4,5}});}catch(const std::exception&){failed=true;}require(failed,"Malformed Ogg accepted");
    failed=false;try{catalog.load(0,999);}catch(const std::exception&){failed=true;}require(failed,"Missing audio guessed as decoded");
    std::cout<<n<<" original Ogg files decoded, "<<frames<<" PCM frames\n";
}
void playback(const std::filesystem::path& root) {
    auto output=std::make_unique<TestAudioOutput>();auto* device=output.get();AudioRuntime audio(root,std::move(output),createImmediateMusicLoader());
    const auto constants=Bytes::load(root/"field_constant.dat");FieldSceneServices scene(constants);scene.bgmFade.emplace();
    require(device->masterVolume==0.5f,"Conservative default master volume");scene.reserveBgm(1,false);audio.synchronize(scene);
    require(audio.channels()[0].starts==1 && device->voices[0].loop && scene.playingBgm==1 && !scene.soundReservation->pending,"Music source/reservation consumption");
    scene.reserveBgm(1,false);audio.synchronize(scene);require(audio.channels()[0].starts==1,"Same BGM restarted");
    scene.reserveBgm(1,true);audio.synchronize(scene);require(audio.channels()[0].starts==2,"Forced same BGM restart lost");
    scene.soundEffectReservation=FieldSoundEffectReservation{1,2,true,false};scene.secondarySoundEffectReservation=FieldSoundEffectReservation{19,2,true,false};audio.synchronize(scene);
    require(device->playing(0) && device->playing(1) && device->playing(2) && !scene.soundEffectReservation->pending && !scene.secondarySoundEffectReservation->pending,"Independent music/effect channels");
    const auto first=audio.channels()[1].starts;scene.soundEffectReservation=FieldSoundEffectReservation{1,2,true,false};audio.synchronize(scene);
    require(audio.channels()[1].starts==first+1,"Repeated identical menu effect was dropped");
    audio.synchronize(scene);require(audio.channels()[1].starts==first+1,"Consumed effect replayed");
    scene.bgmFade->set(0,3);audio.synchronize(scene);require(std::abs(audio.channels()[0].gain-2.0f/3)<0.00001f,"Fade must advance on sound update");
    audio.synchronize(scene);audio.synchronize(scene);require(scene.bgmFade->mode==-1 && device->playing(0),"Fade stop must remain deferred until next sound update");
    audio.synchronize(scene);require(!device->playing(0) && scene.playingBgm==0 && device->playing(1) && device->playing(2),"Fade stop affected effect channels");
    scene.reserveBgm(31,false);audio.synchronize(scene);scene.bgmFade->set(0,1);audio.synchronize(scene);
    scene.reserveBgm(1,false);audio.synchronize(scene);require(audio.channels()[0].id==1 && device->playing(0),"New music did not supersede deferred stop");
    scene.bgmFade->set(0,24);scene.reserveBgm(31,false);audio.synchronize(scene);require(scene.bgmFade->mode==-1 && audio.channels()[0].gain==1,"Starting music must cancel previous fade");
    audio.setMuted(true);require(device->masterVolume==0 && device->playing(0),"Mute stopped/restarted music");audio.setVolume(70);require(device->masterVolume==0,"Volume change unmuted audio");
    audio.setMuted(false);require(device->masterVolume==0.7f,"Unmute lost volume");audio.pause(true);require(device->paused,"Pause did not suspend output");audio.pause(false);
    scene.soundEffectReservation=FieldSoundEffectReservation{0,2,true,false};audio.synchronize(scene);require(!device->playing(1) && device->playing(2),"Primary effect stop affected secondary channel");
    const auto musicStarts=audio.channels()[0].starts;
    for(int id:{13,11}){scene.secondarySoundEffectReservation=FieldSoundEffectReservation{id,2,true,false};audio.synchronize(scene);
        require(device->playing(2)&&audio.channels()[2].id==id,"Original death/flee sound reservation");
        scene.stopSecondarySound();audio.synchronize(scene);
        require(!device->playing(2)&&device->playing(0)&&audio.channels()[0].starts==musicStarts&&!scene.secondarySoundEffectReservation->pending,"Disappearance stop must affect only its secondary sound channel");}
    scene.secondarySoundEffectReservation=FieldSoundEffectReservation{19,2,true,false};audio.synchronize(scene);
    audio.battlePauseCue();
    require(device->playing(0)&&audio.channels()[0].starts==musicStarts&&device->playing(1)&&
        audio.channels()[1].id==10&&!device->playing(2),"Battle pause cue changed the BGM or missed its sound channel");
    const auto old=audio.channels()[0];scene.reserveBgm(999,false);audio.synchronize(scene);
    require(!audio.warning().empty() && !audio.loading() && audio.channels()[0].id==old.id && device->playing(0),"Failed music decode discarded the current source or hid the failure");
}
#ifdef _WIN32
void device(const std::filesystem::path& root) {
    AudioCatalog catalog(root);auto output=createWindowsAudioOutput();output->master(0.25f);
    const std::array<std::shared_ptr<const AudioClip>,3> clips{catalog.load(0,1),catalog.load(2,1),catalog.load(2,19)};
    for(unsigned n=0;n<3;++n){output->play(n,clips[n],n==0);require(output->playing(n),"Windows source did not queue PCM");}
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    // XAudio2 resets SamplesPlayed when an END_OF_STREAM buffer finishes.
    for(unsigned n=0;n<3;++n){const auto frames=output->framesPlayed(n);const bool ended=!output->playing(n);
        require(frames>0 || (n!=0 && ended),"Windows source did not process PCM");
        std::cout<<"WINDOWS_AUDIO channel="<<n<<" clip_frames="<<clips[n]->frames()<<" frames_played="<<frames<<" completed="<<ended<<'\n';}
    output->pause(true);std::this_thread::sleep_for(std::chrono::milliseconds(50));const auto before=output->framesPlayed(0);
    std::this_thread::sleep_for(std::chrono::milliseconds(80));require(before==output->framesPlayed(0),"Paused Windows source continued advancing");
    output->master(0);output->pause(false);std::this_thread::sleep_for(std::chrono::milliseconds(80));require(output->framesPlayed(0)>before,"Muted/resumed source lost playback clock");
    auto shortLoop=std::make_shared<AudioClip>(*clips[1]);shortLoop->samples.resize(128*shortLoop->channels);
    output->play(0,shortLoop,true);
    std::this_thread::sleep_for(std::chrono::milliseconds(80));require(output->framesPlayed(0)>shortLoop->frames() && output->playing(0),"Windows loop did not wrap its PCM buffer");
    auto taggedLoop=std::make_shared<AudioClip>(*shortLoop);taggedLoop->loop=AudioLoop{16,64};
    output->play(0,taggedLoop,true);
    std::this_thread::sleep_for(std::chrono::milliseconds(80));require(output->framesPlayed(0)>taggedLoop->frames() && output->playing(0),"Windows loop did not wrap the tagged sample interval");
    for(unsigned n=0;n<3;++n){output->stop(n);require(!output->playing(n),"Windows source retained stopped buffers");}
    std::cout<<"Windows device playback/pause/mute/stop check passes\n";
}
#endif
int main(int argc,char** argv){try{
    if(argc==3&&std::string(argv[1])=="--imported"){
        const std::filesystem::path root=argv[2];
        auto output=std::make_unique<TestAudioOutput>();
        const auto* device=output.get();
        AudioRuntime audio(root,std::move(output),createImmediateMusicLoader());
        const auto constants=Bytes::load(root/"field_constant.dat");
        FieldSceneServices scene(constants);
        const struct {int id;Soundtrack mode;unsigned start,end;} cases[]{
            {1,Soundtrack::original,283196,5687782},
            {1,Soundtrack::chiptune,1627932,6582178},
            {31,Soundtrack::original,315619,1704762},
            {31,Soundtrack::chiptune,536828,1926004},
        };
        for(const auto& test:cases){
            audio.setSoundtrack(test.mode);
            scene.reserveBgm(test.id,true);audio.synchronize(scene);
            const auto& voice=device->voices[0];
            require(voice.clip&&voice.loop&&voice.clip->loop&&voice.clip->loop->start==test.start&&
                voice.clip->loop->start+voice.clip->loop->length==test.end,"Imported playback lost the retail sample interval");
        }
        std::cout<<"Four Original and Chiptune retail intervals reached the playback output\n";
        return 0;
    }
    require(argc==3 || argc==4,"Expected original assets and ARM fade fixture");
#ifdef _WIN32
    if(argc==4){require(std::string(argv[3])=="--device","Unknown audio test option");device(argv[1]);return 0;}
#endif
    fades(argv[2]);assets(argv[1]);playback(argv[1]);std::cout<<"Audio ownership/channel/mute/fade checks pass\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
