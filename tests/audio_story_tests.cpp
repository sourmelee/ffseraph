#include "audio_test_output.h"
#include "field_story.h"
#include "help_story_evidence.h"
#include <iostream>
#include <set>
using namespace seraph;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void text(FieldStoryRuntime& s,const StoryMessages& messages) {
    const auto measure=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=measure;
    s.scene.sentenceLayout=[&s,&messages,measure](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,measure);};
    s.scene.messageLayout=[&s,&messages,measure](int bank,int id,int w){require(bank==0,"Actual message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,measure),fieldNameText(m.speaker,s.names)};};
}
void run(const std::filesystem::path& root,bool counter,Soundtrack soundtrack) {
    FieldStoryRuntime silent(root),audible(root);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);text(silent,messages);text(audible,messages);
    auto output=std::make_unique<TestAudioOutput>();auto* sink=output.get();AudioRuntime audio(root,std::move(output));
    audio.setSoundtrack(soundtrack);
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    const std::set<unsigned> menu=counter?std::set<unsigned>{4488,4510,4686,4708,4862,4884}:std::set<unsigned>{4500,4504,4508,4512};
    std::string stop;std::set<int> music,effects;std::set<std::string> files;unsigned fadeTicks=0;
    for(unsigned i=0;i<12000;++i) {
        const unsigned frame=silent.frame;const bool cancel=!counter && frame==4504;
        const unsigned ready=counter?7866U:8226U;const bool walk=frame>=ready && frame<ready+24;if(frame==ready)require(worldMapInputReady(silent) && !silent.loop->rootCount(),"Audio route must complete Map1 roots before the ordinary direction press");
        const bool confirm=!walk && !cancel && (opening.count(frame) || menu.count(frame) || (silent.battleSceneEnd.completed && frame>=(counter?5040U:5306U) && frame%120==0));
        const auto keys=walk?0x40000U:cancel?0x400000U:confirm?0x100000U:0U;
        std::string a,b;try{silent.tick(keys,confirm);}catch(const Unsupported& e){a=e.what();}
        try{audible.tick(keys,confirm);}catch(const Unsupported& e){b=e.what();}
        require(a==b,"Audio changed the actual unsupported boundary");
        require(silent.frame==audible.frame && silent.mapId==audible.mapId && silent.mapGeneration==audible.mapGeneration && silent.battle.words==audible.battle.words && silent.randomDraws==audible.randomDraws && silent.battlePersistent.random.used()==audible.battlePersistent.random.used(),"Audio changed gameplay clocks, battle or RNG");
        require(silent.scene.partyMembers->ids()==audible.scene.partyMembers->ids() && silent.lifecycle.size()==audible.lifecycle.size(),"Audio changed party/lifecycle");
        for(const auto& [id,m]:silent.battlePersistent.members)require(m.words==audible.battlePersistent.members.at(id).words,"Audio changed member records");
        for(unsigned n=0;n<64;++n)require(silent.actors->at(n).words==audible.actors->at(n).words,"Audio changed field actor state");
        if(!a.empty()){stop=a;break;}
        if(audible.scene.soundReservation && audible.scene.soundReservation->pending && audible.scene.soundReservation->id>0)music.insert(audible.scene.soundReservation->id);
        for(const auto* r:{&audible.scene.soundEffectReservation,&audible.scene.secondarySoundEffectReservation})if(*r && (*r)->pending && (*r)->id>0)effects.insert((*r)->id);
        if(audible.scene.bgmFade && audible.scene.bgmFade->mode!=-1)++fadeTicks;
        audio.synchronize(audible.scene);
        if(audio.channels()[0].id>0)files.insert(audio.channels()[0].file.filename().string());
        require(audio.warning().empty(),"Background music decode failed in actual story");
        if(audible.frame==ready+26)break;
    }
    require(stop.empty() && audible.frame==(counter?7892U:8252U) && audible.mapId==1 && audible.mapGeneration==12,"Audio corridor must complete four real steps after the unchanged input-ready checkpoint");
    require(audible.actors->at(0)[FieldActor::x]==70 && audible.actors->at(0)[FieldActor::y]==84,"Both soundtracks must preserve four real player steps");
    require(music.count(1) && music.count(31) && effects.count(1) && effects.count(66) && effects.count(19) && fadeTicks>0,"Live audio requests did not include original opening, encounter, battle/menu/effect and fade");
    require(audio.channels()[0].starts>=3 && audio.channels()[1].starts>0 && audio.channels()[2].starts>0 && !sink->submissions.empty(),"Actual PCM did not reach all three output channels");
    require(!files.empty(),"No decoded music reached the output");for(const auto& file:files)require(file.rfind(soundtrack==Soundtrack::chiptune?"sndc0_":"snd0_",0)==0,"Story selected the wrong soundtrack variant");
    std::cout<<(soundtrack==Soundtrack::chiptune?"Chiptune ":"Original ")<<(counter?"Counter":"Established")<<" frame="<<audible.frame<<" map="<<audible.mapId<<" generation="<<audible.mapGeneration<<" audio_submissions="<<sink->submissions.size()<<" fade_updates="<<fadeTicks<<" music=";
    for(int id:music)std::cout<<id<<',';std::cout<<" effects=";for(int id:effects)std::cout<<id<<',';std::cout<<"\n";
}
int main(int argc,char** argv){try{require(argc==2 || (argc==3 && std::string(argv[2])=="chiptune"),"Expected original assets and optional chiptune selection");const auto style=argc==3?Soundtrack::chiptune:Soundtrack::original;run(argv[1],true,style);run(argv[1],false,style);std::cout<<"Both audio/silent story schedules agree, zero gameplay differences\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
