// The shared software mixer (audio_mixer.h) that every audio output uses.
// No device and no game data: the mixer's samples are checked directly.
//   seraph_audio_mixer_tests <fixtures-dir>
#include "audio_mixer.h"
#include <atomic>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace seraph;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
std::shared_ptr<AudioClip> clip(unsigned rate,unsigned channels,std::vector<std::int16_t> samples,std::optional<AudioLoop> loop={}){
    auto c=std::make_shared<AudioClip>();c->rate=rate;c->channels=channels;c->samples=std::move(samples);c->loop=loop;return c;
}
std::vector<std::int16_t> mix(AudioMixer& mixer,std::size_t frames){
    std::vector<std::int16_t> out(2*frames,std::int16_t(-1));mixer.mix(out.data(),frames);return out;
}
std::vector<std::int16_t> ramp(std::size_t frames,int step=1){
    std::vector<std::int16_t> s;for(std::size_t i=0;i<frames;++i){s.push_back(std::int16_t(i*step));s.push_back(std::int16_t(-int(i)*step));}return s;
}
}

int main(int argc,char** argv){
    try{
        check(argc==2,"Expected the fixtures directory");
        // 1. A clip at the output rate passes through unchanged.
        {
            AudioMixer m;m.play(0,clip(48000,2,ramp(500)),false);
            const auto out=mix(m,400);
            for(std::size_t i=0;i<400;++i)check(out[2*i]==std::int16_t(i)&&out[2*i+1]==std::int16_t(-int(i)),"Passthrough frame "+std::to_string(i));
            check(m.framesPlayed(0)==400&&m.playing(0),"Passthrough clock");
            const auto rest=mix(m,200);
            check(rest[198]==499&&rest[200]==0&&!m.playing(0)&&m.framesPlayed(0)==500,"A one-shot clip ends with silence after its last frame");
        }
        // 2. Mono plays on both sides.
        {
            AudioMixer m;m.play(1,clip(48000,1,{100,200,300}),false);
            const auto out=mix(m,3);
            check(out==std::vector<std::int16_t>{100,100,200,200,300,300},"Mono is duplicated");
        }
        // 3. Loop tags: the intro plays once, then the interval repeats; the tail never plays.
        {
            AudioMixer m;m.play(0,clip(48000,2,ramp(100),AudioLoop{16,64}),true);
            const auto out=mix(m,300);
            for(std::size_t i=0;i<300;++i){const auto expect=i<80?i:16+(i-80)%64;check(out[2*i]==std::int16_t(expect),"Loop frame "+std::to_string(i));}
            check(m.framesPlayed(0)==300,"Loop passes count as played frames");
            AudioMixer once;once.play(0,clip(48000,2,ramp(100),AudioLoop{16,64}),false);
            const auto single=mix(once,100);
            check(single[2*79]==79&&single[2*80]==0&&!once.playing(0),"A one-shot clip with loop tags stops at the loop end");
        }
        // 4. Other rates are linearly interpolated, continuing across the loop seam.
        {
            AudioMixer m;m.play(0,clip(24000,1,{0,100,200,300}),false);
            const auto out=mix(m,8);
            check(out==std::vector<std::int16_t>{0,0,50,50,100,100,150,150,200,200,250,250,300,300,300,300},"Linear interpolation at half rate");
            AudioMixer looped;looped.play(0,clip(24000,1,{1000,0,400,800},AudioLoop{1,3}),true);
            const auto seam=mix(looped,10);
            // Source frames 0,1,2,3,1,... ; the half-way sample after frame 3 leans to frame 1, not to silence.
            const std::vector<std::int16_t> left{1000,500,0,200,400,600,800,400,0,200};
            for(std::size_t i=0;i<left.size();++i)check(seam[2*i]==left[i],"Seam sample "+std::to_string(i));
            AudioMixer fast;fast.play(0,clip(96000,1,{0,10,20,30,40,50}),false);
            check(mix(fast,3)==std::vector<std::int16_t>{0,0,20,20,40,40},"Downsampling steps two frames per output frame");
        }
        // 5. Voices sum with their gains and the master gain, then clamp.
        {
            AudioMixer m;m.play(0,clip(48000,1,{20000,1000}),false);m.play(1,clip(48000,1,{20000,1000}),false);
            m.gain(1,0.5f);
            const auto out=mix(m,2);
            check(out[0]==30000&&out[2]==1500,"Gains add");
            m.play(0,clip(48000,1,{30000}),false);m.play(1,clip(48000,1,{30000}),false);
            check(mix(m,1)[0]==32767,"The sum clamps");
            m.master(0.5f);m.play(0,clip(48000,1,{1000}),false);m.stop(1);
            check(mix(m,1)[0]==500,"Master gain scales and a stopped voice is silent");
            check(m.playing(1)==false,"Stop ends the voice");
            m.play(1,clip(48000,1,{1000}),false);
            check(mix(m,1)[0]==250,"A voice keeps its gain across play()");
        }
        // 6. Invalid clips are refused before they reach the audio thread.
        {
            AudioMixer m;bool refused=false;
            try{m.play(0,clip(48000,2,ramp(10),AudioLoop{8,4}),true);}catch(const Unsupported&){refused=true;}
            check(refused&&!m.playing(0),"A loop beyond the clip is refused");
            refused=false;try{m.play(0,clip(48000,3,std::vector<std::int16_t>(9)),false);}catch(const Unsupported&){refused=true;}
            check(refused,"Three channels are refused");
        }
        // 7. A streamed clip mixes exactly like its full decode, loops included.
        for(const auto* name:{"audio_stream_synthetic.ogg","audio_stream_mono.ogg"}){
            const std::filesystem::path file=std::filesystem::path(argv[1])/name;
            const std::atomic<bool> cancelled{false};
            const auto full=decodeVorbisFile(file,cancelled);const auto stream=openVorbisStreamFile(file,cancelled);
            AudioMixer a,b;a.play(0,full,true);b.play(0,stream,true);
            const auto frames=std::size_t(full->frames())*48000/full->rate*2+4800;
            check(mix(a,frames)==mix(b,frames),std::string(name)+": streamed and decoded mixes differ");
            check(a.framesPlayed(0)==b.framesPlayed(0)&&a.framesPlayed(0)>full->frames(),std::string(name)+": loop clock");
        }
        std::cout<<"audio_mixer_tests passed\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"audio_mixer_tests failed: "<<error.what()<<'\n';
        return 1;
    }
}
