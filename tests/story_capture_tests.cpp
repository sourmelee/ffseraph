#include "story_capture.h"
#include "debug_stop_history.h"
#include "native_save.h"
#include "field_story_render.h"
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
    StoryJournal upgraded;auto restore=[&](const StoryCheckpoint& c){StoryReplay replay(c,assets,10,root,configure);while(!replay.step()){}upgraded=replay.checkpoint().journal;return replay.take();};
    const auto old=readStoryCheckpoint(fixtures/"pc_checkpoint_0_1_109_menu.ffs");check(old.runtime=="0.1.109","Exact109 source checkpoint");auto s=restore(old);StoryJournal journal=upgraded;
    check(storyStateFingerprint(*s)==old.state&&s->fieldMenu.active(),"109 active-menu replay must remain unchanged");
    auto config=[&](const char* name,unsigned interval=1){StoryCaptureConfig c;c.directory=dir/name;c.assets=root;c.layout=10;c.knownAssets=assets;c.interval=interval;
        c.legacyReplayStates=true; // These cases cover the historical .ffs writer; frontends leave it off (H3).
        return c;};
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
            auto meta=report;meta.replace_extension(".meta");const auto saved=read(meta),log=read(c.directory/"stop-history.log");
            check(log.find(reason)!=std::string::npos&&log.find("bundle="+report.stem().string())!=std::string::npos,"Stop log links the committed bundle");
            capture.stopped(*s,journal,reason,StoryStopKind::display,"repeat paint");capture.flush();
            check(read(meta)==saved&&read(c.directory/"stop-history.log")==log,"Repeated stop must not rotate or log evidence");}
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
        const auto log=read(c.directory/"stop-history.log");
        check(log.find("reported-display-stop-0")!=std::string::npos&&log.find("new process session")!=std::string::npos,"Stop history survives rotation and restart");
    }
    {
        auto bounded=config("bounded-log");
        StoryCapture capture(bounded);capture.startSession(*s,journal,old.seed);
        for(int i=0;i<36;++i){
            capture.stopped(*s,journal,"entry-"+std::to_string(i)+"\n"+std::string(2020,'x'),StoryStopKind::display,"");
            capture.flush();
        }
        const auto log=read(bounded.directory/"stop-history.log");
        check(!log.empty()&&log.size()<=65536&&log.back()=='\n'&&log.find("entry-0 ")==std::string::npos&&log.find("entry-35 ")!=std::string::npos,"Log rolls off complete old entries");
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
        const auto source=readStoryCheckpoint(fixtures/"pc_checkpoint_0_1_108_field.ffs");auto live=restore(source);StoryJournal inputs=upgraded;auto cfg=config("actual-poison",900);
        StoryCapture capture(cfg);capture.startSession(*live,inputs,source.seed);StoryInput a;a.keys=0x40000;capture.attempting(a);inputs.append(a);
        check(!applyStoryInput(*live,a).service&&!live->retainedBoundary,"Implemented walking Poison must complete its real step");
        const auto after=storyStateFingerprint(*live);capture.succeeded(*live,inputs);
        // The original poison stop is frozen in115 evidence. This current display
        // capture now verifies the successfully completed damage tick and its prefix.
        capture.stopped(*live,inputs,"walking-poison-completed",StoryStopKind::display,"actual Poison HP update\n");capture.flush();check(capture.status().warning.empty(),"Actual Poison capture failed");
        const auto prior=readStoryCheckpoint(cfg.directory/"stop-01-before.ffs");check(prior.state==after&&prior.journal.ticks==inputs.ticks,"Capture prefix must include the completed damage tick");
        auto loaded=restore(prior);check(!loaded->retainedBoundary&&storyStateFingerprint(*loaded)==after,"Completed Poison damage capture must replay");
        check(read(cfg.directory/"stop-01.meta").find("walking-poison-completed")!=std::string::npos,"Poison capture retains its display diagnostic");
    }
    {
        // H3: with the default configuration a New Game session writes no .ffs at all;
        // stops keep their diagnostic, metadata and log.
        const auto source=readStoryCheckpoint(fixtures/"pc_checkpoint_0_1_108_field.ffs");auto live=restore(source);StoryJournal inputs=upgraded;
        auto cfg=config("ffsave-only",1);cfg.legacyReplayStates=false;
        StoryCapture capture(cfg);capture.startSession(*live,inputs,source.seed);
        for(int i=0;i<4;++i){StoryInput a;capture.attempting(a);inputs.append(a);applyStoryInput(*live,a);capture.succeeded(*live,inputs);}
        capture.stopped(*live,inputs,"ffsave-only stop",StoryStopKind::display,"diagnostic");capture.flush();
        check(capture.status().warning.empty(),"Default capture failed");
        for(const auto& file:files(cfg.directory)){const auto& name=file.first;check(name.size()<4||name.compare(name.size()-4,4,".ffs")!=0,"Default capture wrote a legacy Replay State");}
        check(read(cfg.directory/"stop-history.log").find("ffsave-only stop")!=std::string::npos&&read(cfg.directory/"stop-01.txt")=="diagnostic",
            "Default capture lost its stop diagnostic");
    }
    {
        FieldStoryRuntime custom(root,42);configure(custom);StoryJournal inputs;auto cfg=config("custom-seed");StoryCapture capture(cfg);capture.startSession(custom,inputs,42);
        StoryInput a;capture.attempting(a);inputs.append(a);applyStoryInput(custom,a);capture.succeeded(custom,inputs);capture.flush();const auto cp=readStoryCheckpoint(cfg.directory/"recent-01.ffs");
        check(cp.seed==42&&storyStateFingerprint(*restore(cp))==cp.state,"Automatic capture must preserve nondefault RNG seed");
    }
    {
        FieldStoryRuntime live(root);live.setFieldTextLayout([](const auto& t){return int(t.size())*10;});
        auto cfg=config("native-map-entry");cfg.nativeRecovery=true;
        StoryCapture capture(cfg);capture.startNativeSession();
        // Isolate the original post-Watchbeast request from Map 2010's battle.
        // The ordinary post-victory story uses this same Map 2011 entry.
        live.banks.setFlag(0,5,true);live.banks.setVariable(0,90,17);
        live.scene.eventMode->next=0x10000;
        live.scene.mapChange->load=std::array<int,6>{2011,0,1,1,0,0};
        capture.succeeded(live,{});capture.flush();
        const auto data=storyReplayDataFingerprint(root);
        const auto path=latestNativeRecovery(cfg.directory,data);
        check(path.has_value()&&!latestNativeRecovery(cfg.directory,data^1),"Recovery is selected only for matching data");
        const auto saved=readNativeSave(*path);
        check(saved.mapEntry&&saved.mapEntry->request==*live.scene.mapChange->load,"Recovery stores the pending destination");
        const auto content=storyGameDataContent(root);
        check(saved.gameDataContent==content,"Recovery stores the content identity (GDID)");
        check(latestNativeRecovery(cfg.directory,GameDataIdentity(data^1,content))==path&&
            !latestNativeRecovery(cfg.directory,GameDataIdentity(data^1,content^1)),
            "Recovery follows repackaged game data by content, not by folder fingerprint");
        auto loaded=loadNativeSave(saved,root,[](auto& s){s.setFieldTextLayout([](const auto& t){return int(t.size())*10;});},data);
        check(live.tick().outcome==FieldOutcome::transition&&loaded->mapId==2011&&live.mapId==2011,"Both transitions load Map 2011");
        check(nativeRuntimeFingerprint(*loaded)==nativeRuntimeFingerprint(live)&&loaded->mapGeneration==live.mapGeneration&&
            loaded->banks.flag(0,5)&&loaded->banks.variable(0,90)==17,"Native recovery preserved location, RNG, banks and persistent owners");
        const auto constants=Bytes::load(root/"field_constant.dat");
        const auto image=renderFieldStory(*loaded,constants);
        check(!image.layers.empty()&&loaded->background->clock.sequence==0&&loaded->background->data&&
            image.pixels.rgba==renderFieldStory(live,constants).pixels.rgba,"Map 2011 draws its background identically after recovery");
        capture.stopped(*loaded,{},"native session diagnostic",StoryStopKind::display,"test");
        capture.flush();
        check(read(cfg.directory/"stop-history.log").find("native session diagnostic")!=std::string::npos&&
            !std::filesystem::exists(cfg.directory/"stop-01-before.ffs"),"Native stops retain a log without a bogus journal");
        check(latestNativeRecovery(cfg.directory,data)==path,"The stop leaves its recovery available");
    }
    {
        const auto source=readStoryCheckpoint(fixtures/"pc_checkpoint_0_1_108_field.ffs");
        auto live=restore(source);
        for(int i=0;i<180&&!nativeSaveBlocker(*live).empty();++i)live->tick();
        const auto data=storyReplayDataFingerprint(root);
        auto cfg=config("native-idle");cfg.nativeRecovery=true;cfg.interval=1;
        StoryCapture capture(cfg);capture.startNativeSession();
        check(live->canOpenFieldMenu(),"Idle recovery needs a controllable field");
        capture.succeeded(*live,{});
        check(!latestNativeRecovery(cfg.directory,data),"First tick alone should not write an idle recovery");
        live->tick();capture.succeeded(*live,{});capture.flush();
        const auto recovery=latestNativeRecovery(cfg.directory,data);
        check(recovery.has_value(),"Idle recovery is available with no input journal");
        const auto saved=readNativeSave(*recovery);
        check(saved.fieldResume&&!saved.mapEntry&&!saved.suspend&&saved.frames==live->frame&&
            nativePersistentFingerprint(saved)==nativeRuntimeFingerprint(*live),"Idle recovery captures the live persistent state");
        auto first=loadNativeSave(saved,root,configure,data);
        auto second=loadNativeSave(saved,root,configure,data);
        for(const auto& entry:saved.fieldResume->actors) {
            const auto slot=entry.actor[FieldActor::slot];
            auto restored=first->actors->at(slot);
            restored[FieldActor::image]=-1; // The texture registry can assign a different slot.
            check(restored.words==entry.actor.words&&first->actors->commands(slot)==entry.commands,
                "Idle recovery preserves actor state and queues");
        }
        check(first->scene.eventMode->current==0x10002&&first->scene.nextFrameTriggers.size()==1&&
            first->scene.nextFrameTriggers.front().type==0x1f,"Idle recovery enters the retail resume mode");
        auto mismatched=saved;
        mismatched.fieldResume->actors.front().actor[FieldActor::id]=65535;
        bool mismatchRejected=false;
        try{loadNativeSave(decodeNativeSave(encodeNativeSave(mismatched)),root,configure,data);}
        catch(const Unsupported&){mismatchRejected=true;}
        check(mismatchRejected,"A field resume actor from another map must be rejected");
        for(int tick=0;tick<30;++tick){first->tick();second->tick();}
        check(storyStateFingerprint(*first)==storyStateFingerprint(*second),"Idle recovery resumes deterministically");
    }
    {
        const auto source=readStoryCheckpoint(fixtures/"pc_checkpoint_0_1_108_field.ffs");
        auto live=restore(source);
        for(int i=0;i<180&&!nativeSaveBlocker(*live).empty();++i)live->tick();
        const auto data=storyReplayDataFingerprint(root);
        StorySuspend recording;recording.layout=10;
        recording.anchor=captureNativeSave(*live,NativeSaveKind::normal,data,assets,0);
        live=loadStorySuspendAnchor(recording,root,configure,data);
        auto cfg=config("native-before");
        cfg.stopSlots=1;
        StoryCapture capture(cfg);capture.startNativeSession(*live,recording);
        StoryInput input;
        for(int i=0;i<3;++i){
            capture.attempting(input);
            check(!applyStoryInput(*live,input).service,"Native prefix reached a pending service");
            recording.journal.append(input);capture.succeeded(*live,recording.journal);
        }
        const auto completed=storyStateFingerprint(*live);
        input.keys=0x40000;capture.attempting(input);
        capture.stopped(*live,recording.journal,"native before attempted input",StoryStopKind::runtime,"sample");
        capture.flush();
        const auto meta=read(cfg.directory/"stop-01.meta");
        const auto path=cfg.directory/"stop-01-before.ffsave";
        check(meta.find("native-before 1")!=std::string::npos&&meta.find("attempt 0 262144 0")!=std::string::npos,
            "Native stop must record the attempted input separately");
        const auto pins=dir/"pinned";
        const auto stops=debugStopHistory(cfg.directory,pins);
        check(stops.size()==1&&stops.front().prefix==DebugStopBundle::Prefix::native&&
            readDebugStopDiagnostic(stops.front())=="sample","Stop History must read the committed native prefix and diagnostic");
        auto saved=std::get<StorySuspend>(readDebugStopPrefix(stops.front()));
        pinDebugStop(stops.front(),pins);
        check(saved.state==completed&&saved.journal.ticks==3,"Native stop must encode only completed inputs");
        StorySuspendReplay replay(std::move(saved),root,configure,data,10);
        while(!replay.step()){}
        check(storyStateFingerprint(*replay.take())==completed&&storyStateFingerprint(*live)==completed,
            "Native stop must reproduce its safe prefix without changing the running game");
        capture.startNativeSession();
        capture.stopped(*live,{},"native capture without anchor",StoryStopKind::host,"sample");
        capture.flush();
        check(!std::filesystem::exists(path)&&!std::filesystem::exists(cfg.directory/"stop-01-before.ffs"),
            "Rotating an unanchored stop must clear stale before files");
        const auto after=debugStopHistory(cfg.directory,pins);
        check(after.size()==2&&after[0].prefix==DebugStopBundle::Prefix::none&&after[1].pinned&&
            std::get<StorySuspend>(readDebugStopPrefix(after[1])).state==completed,
            "Pinned native prefix must survive rotation and a diagnostic-only stop stays diagnostic-only");
        bool replaced=false;try{readDebugStopPrefix(stops.front());}catch(const std::exception&){replaced=true;}
        check(replaced,"An old selection must not open a newly rotated slot");
    }
    std::cout<<"CAPTURE: bounded rolling/stops;deduplicated paints;restart;exclusive writer;64KiB diagnostics;unmarked/asset directory protection;read-only failures;exact109 menu replay;actual completed Poison damage/prefix replay;archived115 failure retained;custom seed;no .ffs by default\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
