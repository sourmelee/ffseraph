// Fast-forward of scenes already seen (scene_fast_forward.h).
// Asset-free: the seen-text file. With game data: the opening scene of a New
// Game is watched once, then fast-forwarded to the same player-control state.
#include "scene_fast_forward.h"
#include "story_save.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
void configure(FieldStoryRuntime& s,const fs::path& root) {
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int,int id,int w){const auto& m=messages->records.at(id);
        return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
const char* name(SceneFastForward::Stop stop) {
    switch(stop){case SceneFastForward::Stop::ended:return "ended";case SceneFastForward::Stop::newText:return "new text";
    case SceneFastForward::Stop::choice:return "choice";case SceneFastForward::Stop::battle:return "battle";default:return "none";}
}
struct Run {std::uint32_t frame=0;SceneFastForward::Stop stop=SceneFastForward::Stop::none;bool naming=false;};
// Plays a New Game's opening scene up to its first decision (the hero's name).
// watch: a player who presses confirm on alternate frames whenever text waits.
// Otherwise fast-forward starts as soon as the scene runs and drives the input.
Run play(const fs::path& root,SceneFastForward& skip,bool watch) {
    FieldStoryRuntime s(root);configure(s,root);
    Run run;int phase=0;bool started=false;
    for(int frame=0;frame<20000;++frame) {
        if(!watch&&!started&&SceneFastForward::sceneRunning(s)){
            started=true;
            if(!skip.start(s)){run.stop=SceneFastForward::Stop::newText;break;}
        }
        const bool before=skip.active();
        const auto step=skip.advance(s);
        if(before&&!skip.active()){run.stop=step.stop;break;}
        if(watch&&SceneFastForward::decisionOpen(s)){run.stop=SceneFastForward::Stop::choice;break;}
        StoryInput in;
        if(watch) {
            if((SceneFastForward::shownText(s)||(s.loop&&s.loop->awaitingKey()))&&(phase++&1)==0){in.confirm=true;in.keys=0x100000U;}
        }else if(step.confirm){in.confirm=true;in.keys=0x100000U;}
        if(s.battleGame.current==3)in.keys|=fieldSafeDashMotorInput;
        check(!applyStoryInput(s,in).service,"the opening stopped on a pending service");
    }
    run.frame=s.frame;run.naming=s.scene.nameInput.active;
    return run;
}
}

int main(int argc,char** argv) {
    try {
        const auto work=fs::temp_directory_path()/("ffseraph-seen-"+std::to_string(std::random_device{}()));
        fs::create_directories(work);
        SceneFastForward a;a.file=work/"seen-text.txt";
        check(a.load()&&!a.dirty(),"a missing file is an empty record");
        // Write the exact test bytes. Windows text mode expands CRLF to CRCRLF.
        {std::ofstream(a.file,std::ios::binary)<<"FFSeraph seen text 1\n00000000000000ff\r\n\n";}
        check(a.load()&&a.seen(0xff),"seen text loads (CRLF and blank lines allowed)");
        {std::ofstream(a.file)<<"FFSeraph seen text 1\nnot-a-hash\n";}
        check(!a.load()&&!a.seen(0xff),"a damaged file is reported and ignored");
        {std::ofstream(a.file)<<"something else\n";}
        check(!a.load(),"a foreign file is reported");

        if(argc==2) {
            const fs::path root=argv[1];
            SceneFastForward seen;seen.file=work/"seen-text.txt";fs::remove(seen.file);
            const auto watched=play(root,seen,true);
            check(seen.dirty(),"watching the opening records its dialogue");
            seen.flush();
            SceneFastForward reloaded;reloaded.file=seen.file;check(reloaded.load(),"recorded dialogue reloads");
            const auto skipped=play(root,reloaded,false);
            check(watched.stop==SceneFastForward::Stop::choice&&watched.naming,"the watched opening did not reach the name entry");
            check(skipped.stop==SceneFastForward::Stop::choice&&skipped.naming,std::string("fast-forward did not run to the name entry: ")+
                name(skipped.stop)+" at frame "+std::to_string(skipped.frame)+" (watched to "+std::to_string(watched.frame)+")");
            SceneFastForward fresh;
            const auto first=play(root,fresh,false);
            check(first.stop==SceneFastForward::Stop::newText&&first.frame<watched.frame,"fast-forward ran through dialogue never seen");
            std::cout<<"opening: watched to the name entry at frame "<<watched.frame<<", fast-forward reached it at frame "<<skipped.frame<<'\n';
        }
        fs::remove_all(work);
        std::cout<<"scene fast-forward OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
