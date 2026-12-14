// Opt-in gameplay assists (encounters, text speed): mechanics, recording and
// save marking. Asset-free; with a game-data folder it also checks the live
// runtime hooks. See docs/PORTABILITY_DECISIONS.md.
#include "field_story.h"
#include "native_save.h"
#include "story_save.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
// Frames FieldMessage needs to type "HELLO" in style 3 (one char per frame).
int typingFrames(int assist) {
    Bytes constants;constants.data.assign(0x80,0);constants.data[0x6c]=8;constants.data[0x6d]=8;constants.data[0x6e]=9;constants.data[0x70]=3;
    FieldMessage m;m.lines={"HELLO"};m.typingAssist=assist;
    m.words[FieldMessage::mode]=m.words[FieldMessage::next]=1;m.words[FieldMessage::style]=3;m.words[FieldMessage::count]=1;
    std::vector<FieldTrigger> queue;FieldMessageInput input;
    for(int frame=1;frame<=20;++frame) {
        m.advance(constants,input,queue);
        if(m.words[FieldMessage::next]==3)return frame;
    }
    return -1;
}
void configure(FieldStoryRuntime& s,const fs::path& root) {
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int,int id,int w){const auto& m=messages->records.at(id);
        return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
NativeSaveState minimalSave() {
    NativeSaveState s;s.engine="assist";s.gameData=1;s.map=805;s.leader="Sol";
    for(auto& g:s.groups){g.fill(-1);g[0]=0;}
    return s;
}
}

int main(int argc,char** argv) {
    try {
        // Text speed: original typing, double speed, whole line.
        check(typingFrames(0)==5,"original typing is one character per frame");
        check(typingFrames(1)==3,"Fast types twice as fast");
        check(typingFrames(2)==1,"Instant shows the line at once");

        // Encounters: GetReferenceMap(0) is the encount ratio common event 262 reads.
        FieldBanks banks(0);banks.map.emplace();banks.map->values[0]=40;banks.map->values[1]=3;
        check(fieldReference(banks,17,0,0,0)==40,"original ratio without an assist provider");
        banks.encounterRatioReference=[](std::int32_t ratio){return ratio/2;};
        check(fieldReference(banks,17,0,0,0)==20&&fieldReference(banks,17,0,0,1)==3,"the assist touches only the ratio");

        // Saves: ASST is required data, absent in original play.
        auto plain=minimalSave(),assisted=minimalSave();
        assisted.assists=std::array<std::int32_t,2>{2,1};
        const auto plainBytes=encodeNativeSave(plain),assistedBytes=encodeNativeSave(assisted);
        check(!decodeNativeSave(plainBytes).assists&&!decodeNativeSaveSummary(plainBytes).assisted,"original saves carry no assist mark");
        const auto decoded=decodeNativeSave(assistedBytes);
        check(decoded.assists&&(*decoded.assists)[0]==2&&(*decoded.assists)[1]==1&&decodeNativeSaveSummary(assistedBytes).assisted,
            "assist settings round trip and show on save cards");
        check(nativePersistentFingerprint(plain)!=nativePersistentFingerprint(assisted),"assisted state is part of the persistent fingerprint");
        bool refused=false;
        try{auto bad=minimalSave();bad.assists=std::array<std::int32_t,2>{3,0};encodeNativeSave(bad);}catch(const std::exception&){refused=true;}
        check(refused,"invalid assist values are never written");

        // Journals: assists are a recorded input; Replay States refuse them.
        StoryCheckpoint c;StoryInput a;a.kind=StoryInput::Kind::assists;a.amount=2|(1<<4);c.journal.append(a);
        refused=false;
        try{writeStoryCheckpoint(fs::temp_directory_path()/"ffseraph-assist-replay.ffs",c);}catch(const std::exception&){refused=true;}
        check(refused&&!fs::exists(fs::temp_directory_path()/"ffseraph-assist-replay.ffs"),"Replay States refuse assisted sessions");

        if(argc==3) {
            // The archived Counter route reaches common event 262's roll on Map 1
            // at frame 8028; its next tick starts formation 4 in original play.
            const fs::path root=argv[1];const auto old=readStoryCheckpoint(argv[2]);
            const auto resume=[&](int assist){
                StoryReplay replay(old,storyAssetFingerprint(root),10,root,[&](auto& s){configure(s,root);});
                while(!replay.step()){}
                auto s=replay.take();
                if(assist>=0){StoryInput in;in.kind=StoryInput::Kind::assists;in.amount=assist;applyStoryInput(*s,in);}
                const auto& last=old.journal.inputs.back();
                check(!s->tick(last.keys,last.confirm).service,"the roll tick completes");
                return s;
            };
            check(resume(-1)->battle.at(0x7dc4)==4,"original play rolls formation 4 here");
            check(resume(0)->battle.at(0x7dc4)==4,"Normal assists keep the original roll");
            check(resume(2)->battle.at(0x7dc4)!=4,"Encounters Off prevents the encounter");
        }
        if(argc>=2) {
            FieldStoryRuntime runtime(argv[1]);
            const auto before=storyStateFingerprint(runtime);
            check(!runtime.assists.used,"new games start original");
            StoryInput normal;normal.kind=StoryInput::Kind::assists;normal.amount=0;applyStoryInput(runtime,normal);
            check(!runtime.assists.used&&storyStateFingerprint(runtime)==before,"choosing Normal leaves original play untouched");
            applyStoryInput(runtime,a);
            check(runtime.assists.used&&runtime.assists.encounters==2&&runtime.assists.text==1,"the recorded input applies the assists");
            check(storyStateFingerprint(runtime)!=before,"assisted state is part of the story fingerprint");
            check(runtime.banks.encounterRatioReference(40)==0,"Off removes the encounter ratio");
            applyStoryInput(runtime,normal);
            check(runtime.assists.used&&runtime.banks.encounterRatioReference(40)==40,"back to Normal: original rate, session stays marked");
            StoryInput half;half.kind=StoryInput::Kind::assists;half.amount=1;applyStoryInput(runtime,half);
            check(runtime.banks.encounterRatioReference(40)==20&&runtime.banks.encounterRatioReference(1)==1,"Half halves the ratio, never to zero");
        }
        std::cout<<"assists OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
