#include "story_capture.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
using namespace seraph;
namespace {
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
std::string read(const std::filesystem::path& p){std::ifstream in(p,std::ios::binary);return {(std::istreambuf_iterator<char>(in)),{}};}
std::map<std::string,std::string> files(const std::filesystem::path& dir){std::map<std::string,std::string> out;for(const auto& e:std::filesystem::directory_iterator(dir))if(e.is_regular_file())out[e.path().filename().string()]=read(e.path());return out;}
struct Meta {std::string kind;std::uint64_t sequence=0;int complete=0;};
Meta metadata(const std::filesystem::path& p){std::ifstream in(p);std::string magic;Meta m;in>>magic>>m.kind>>m.sequence>>m.complete;check(magic=="FFSERAPH_AUTO_CAPTURE_V1","Capture metadata magic");return m;}
}
int main(int argc,char** argv){try{
    check(argc==4,"Expected assets, temporary root and fixtures");const std::filesystem::path root=argv[1],fixtures=argv[3];
    const auto dir=std::filesystem::path(argv[2])/("capture-contracts-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directories(dir);
    const auto assets=storyAssetFingerprint(root);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    auto configure=[&](FieldStoryRuntime& s){auto* owner=&s;const auto width=[](const std::string& text){return int(text.size())*10;};s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,&messages,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,&messages,width](int bank,int id,int w){check(bank==0,"Capture message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};};
    auto restore=[&](const StoryCheckpoint& c){StoryReplay replay(c,assets,10,root,configure);while(!replay.step()){}return replay.take();};
    const auto old=readStoryCheckpoint(fixtures/"pc_checkpoint_0_1_109_menu.ffs");check(old.runtime=="0.1.109","Exact109 source checkpoint");auto s=restore(old);StoryJournal journal=old.journal;
    check(storyStateFingerprint(*s)==old.state&&s->fieldMenu.active(),"109 active-menu replay must remain unchanged");
    auto config=[&](const char* name,unsigned interval=1){StoryCaptureConfig c;c.directory=dir/name;c.assets=root;c.layout=10;c.knownAssets=assets;c.interval=interval;return c;};
    auto c=config("bounded");std::uint64_t before=0;std::filesystem::path report;
    {
        StoryCapture capture(c);capture.startSession(*s,journal,old.seed);
        auto tick=[&]{StoryInput a;capture.attempting(a);journal.append(a);check(!applyStoryInput(*s,a).service,"Capture changed menu input");before=storyStateFingerprint(*s);capture.succeeded(*s,journal);capture.flush();check(storyStateFingerprint(*s)==before,"Rolling capture mutated runtime");};
        for(int i=0;i<8;++i)tick();
        std::uint64_t newest=0;for(unsigned i=1;i<=3;++i){const auto p=c.directory/("recent-0"+std::to_string(i));const auto m=metadata(p.string()+".meta");check(m.complete==1&&m.kind=="recent","Rolling capture commit marker");newest=std::max(newest,m.sequence);
            const auto cp=readStoryCheckpoint(p.string()+".ffs");check(cp.runtime==checkpointRuntime&&cp.seed==old.seed,"Rolling capture version/seed");auto replayed=restore(cp);check(storyStateFingerprint(*replayed)==cp.state,"Rolling checkpoint exact replay");}
        check(newest==8,"Three rolling slots must retain latest sequence");
        for(int i=0;i<9;++i){const auto reason="reported-display-stop-"+std::to_string(i);capture.stopped(*s,journal,reason,StoryStopKind::display,std::string(70000,'x'));capture.flush();
            const auto status=capture.status();check(status.warning.empty(),"Stop capture warning");report=status.lastReport;check(read(report).size()<=65536,"Diagnostic size bound");
            auto meta=report;meta.replace_extension(".meta");const auto saved=read(meta);capture.stopped(*s,journal,reason,StoryStopKind::display,"repeat paint");capture.flush();check(read(meta)==saved,"Repeated stop must not rotate evidence");}
        check(files(c.directory).size()<=28,"Capture files must be bounded");
        const auto unchanged=files(c.directory);{StoryCapture other(c);other.startSession(*s,journal,old.seed);other.stopped(*s,journal,"other writer",StoryStopKind::host,"other");other.flush();check(!other.status().warning.empty(),"Concurrent directory writer must be refused");}
        check(files(c.directory)==unchanged,"Refused concurrent writer changed evidence");
        check(storyStateFingerprint(*s)==before,"Stop capture changed live state");
    }
    {
        StoryCapture capture(c);capture.startSession(*s,journal,old.seed);capture.stopped(*s,journal,"new process session",StoryStopKind::display,"new report");capture.flush();
        auto p=capture.status().lastReport;p.replace_extension(".meta");check(metadata(p).sequence==18,"Retention sequence must survive restart");
        auto cp=p;cp.replace_filename(p.stem().string()+"-before.ffs");auto restored=restore(readStoryCheckpoint(cp));check(storyStateFingerprint(*restored)==before,"Display stop recovery prefix");
        check(files(c.directory).size()<=28,"Restart must not grow capture files");
    }
    {
        auto blocked=config("unowned");std::filesystem::create_directories(blocked.directory);{std::ofstream out(blocked.directory/"keep.txt");out<<"user-owned";}
        StoryCapture capture(blocked);capture.startSession(*s,journal,old.seed);capture.stopped(*s,journal,"cannot write",StoryStopKind::host,"host");capture.flush();
        check(!capture.status().warning.empty()&&files(blocked.directory)==std::map<std::string,std::string>{{"keep.txt","user-owned"}},"Unmarked user directory must stay intact");
        check(storyStateFingerprint(*s)==before,"Evidence failure changed gameplay");
    }
    {
        auto bad=config("inside-assets");bad.directory=root/"automatic-capture-must-not-be-created";bool rejected=false;
        try{StoryCapture capture(bad);}catch(const std::exception&){rejected=true;}check(rejected&&!std::filesystem::exists(bad.directory),"Capture must stay outside game assets");
    }
    {
        const auto source=readStoryCheckpoint(fixtures/"pc_checkpoint_0_1_108_field.ffs");auto live=restore(source);StoryJournal inputs=source.journal;auto cfg=config("actual-poison",900);
        StoryCapture capture(cfg);capture.startSession(*live,inputs,source.seed);StoryInput a;a.keys=0x40000;capture.attempting(a);inputs.append(a);std::string reason;
        try{applyStoryInput(*live,a);}catch(const Unsupported& e){reason=e.what();}
        check(reason=="Live walking poison damage is not integrated","Existing walking-poison boundary must remain exact");const auto failed=storyStateFingerprint(*live);
        capture.stopped(*live,inputs,reason,StoryStopKind::runtime,"actual retained boundary\n");capture.flush();check(capture.status().warning.empty(),"Actual stop capture failed");
        const auto current=readStoryCheckpoint(cfg.directory/"stop-01.ffs"),prior=readStoryCheckpoint(cfg.directory/"stop-01-before.ffs");
        check(prior.state==source.state&&prior.journal.ticks==source.journal.ticks&&current.state==failed,"Automatic pre-failure prefix and partial state");
        check(current.boundary==reason&&current.journal.ticks==prior.journal.ticks+1,"Exact failed input retained");
        auto loaded=restore(prior);std::string repeated;try{applyStoryInput(*loaded,a);}catch(const Unsupported& e){repeated=e.what();}
        check(repeated==reason&&storyStateFingerprint(*loaded)==failed,"Before checkpoint plus attempted input must reproduce partial failure");
        loaded=restore(current);check(loaded->retainedBoundary==reason&&storyStateFingerprint(*loaded)==failed,"Failed-state replay");
        const auto rng=loaded->randomDraws;try{loaded->tick();}catch(const Unsupported&){}check(storyStateFingerprint(*loaded)==failed&&loaded->randomDraws==rng,"Unsupported retry must stay frozen");
        const auto m=read(cfg.directory/"stop-01.meta");check(m.find("attempt 0 262144 0 0")!=std::string::npos,"Failed input must be described outside the prefix");
    }
    {
        FieldStoryRuntime custom(root,42);configure(custom);StoryJournal inputs;auto cfg=config("custom-seed");StoryCapture capture(cfg);capture.startSession(custom,inputs,42);
        StoryInput a;capture.attempting(a);inputs.append(a);applyStoryInput(custom,a);capture.succeeded(custom,inputs);capture.flush();const auto cp=readStoryCheckpoint(cfg.directory/"recent-01.ffs");
        check(cp.seed==42&&storyStateFingerprint(*restore(cp))==cp.state,"Automatic capture must preserve nondefault RNG seed");
    }
    std::cout<<"CAPTURE: bounded rolling/stops;deduplicated paints;restart;exclusive writer;64KiB diagnostics;unmarked/asset directory protection;read-only failures;exact109 menu replay;actual Poison prefix+failed input+partial checkpoint;frozen retry;custom seed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
