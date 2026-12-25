#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#elif SERAPH_HAVE_FLOCK
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#include "story_capture.h"
#if defined(__3DS__) || defined(__SWITCH__) || defined(__vita__) || defined(__PS4__) || defined(__WIIU__) || defined(__PS3__) || defined(__XSDK__)
#include "device_layout.h"
#endif
#include "file_replace.h"
#include "game_card.h"
#include "native_save.h"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <set>
#include <string_view>
#include <thread>

namespace seraph {
namespace {
#if !defined(_WIN32) && !SERAPH_HAVE_FLOCK
// Consoles run one process and their C libraries have no flock(): the
// directory lock is an in-process registry, which still refuses a second
// writer in the same game.
std::mutex lockedMutex;
std::set<std::filesystem::path> lockedDirectories;
#endif
constexpr std::size_t diagnosticLimit=65536;
constexpr std::size_t stopLogLimit=65536;
constexpr const char* stopLogName="stop-history.log";
constexpr const char* magic="FFSERAPH_AUTO_CAPTURE_V1";
void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
bool fixedDeviceCapture(const StoryCaptureConfig& config) {
#if defined(__3DS__) || defined(__SWITCH__) || defined(__vita__) || defined(__PS4__) || defined(__WIIU__) || defined(__PS3__) || defined(__XSDK__)
    // These SDKs accept absolute paths that std::filesystem treats as relative
    // (sdmc:, ux0:) or that their realpath cannot resolve. The standard export and
    // reports use distinct directory trees.
    for(const auto& base:platformBases())
        if(config.assets==deviceLayoutAt(base).data&&config.directory==base/"reports"/"automatic-stops")return true;
    return false;
#else
    (void)config;
    return false;
#endif
}
struct Mark {StoryCheckpoint checkpoint;std::size_t records=0;StoryInput last;};
Mark mark(const FieldStoryRuntime& s,const StoryJournal& j,std::uint32_t seed,std::uint64_t layout){
    Mark m;auto& c=m.checkpoint;c.layout=layout;c.seed=seed;c.state=storyStateFingerprint(s);
    c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;
    c.savedAt=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    c.journal.ticks=j.ticks;m.records=j.inputs.size();if(m.records)m.last=j.inputs.back();return m;
}
StoryCheckpoint prefix(const Mark& m,const StoryJournal& j){
    require(j.inputs.size()>=m.records,"Automatic capture journal lost its completed prefix");
    auto c=m.checkpoint;c.journal.inputs.assign(j.inputs.begin(),j.inputs.begin()+m.records);
    if(m.records){auto& last=c.journal.inputs.back();const auto& old=m.last;
        require(last.kind==old.kind&&last.keys==old.keys&&last.confirm==old.confirm&&last.amount==old.amount&&last.text==old.text&&last.repeat>=old.repeat,
            "Automatic capture journal changed its completed prefix");last.repeat=old.repeat;
    }
    return c;
}
struct Job {
    bool stop=false,recovery=false;
    StoryCheckpoint location;
    std::optional<StoryCheckpoint> current,before;
    std::optional<StorySuspend> nativeBefore;
    std::optional<StoryInput> attempted;
    std::optional<NativeSaveState> native;
    StoryStopKind kind=StoryStopKind::host;
    std::string reason,diagnostic;
};
std::string slotName(const char* kind,unsigned slot){std::ostringstream s;s<<kind<<'-'<<std::setw(2)<<std::setfill('0')<<slot;return s.str();}
class Files {
    std::filesystem::path root_;
    StoryCaptureConfig config_;
    std::uint64_t sequence_=0;
    unsigned recent_=0,stop_=0;
#ifdef _WIN32
    HANDLE lock_=INVALID_HANDLE_VALUE;
#elif SERAPH_HAVE_FLOCK
    int lock_=-1;
#else
    bool lock_=false;
#endif
    void check(const std::filesystem::path& p)const {
        require(p.parent_path()==root_,"Automatic capture target escaped its managed directory");
        const auto type=std::filesystem::symlink_status(p);
        require(!std::filesystem::is_symlink(type),"Automatic capture refuses linked files");
        require(!std::filesystem::exists(type)||std::filesystem::is_regular_file(type),"Automatic capture refuses non-file targets");
    }
    void remove(const std::string& name){const auto p=root_/name;check(p);std::filesystem::remove(p);}
    void textFile(const std::string& name,const std::string& text){
        const auto p=root_/name;check(p);
        replaceFileContents(p,text,{},"Automatic report");
    }
    void checkpoint(const std::string& name,const StoryCheckpoint& c){check(root_/name);writeStoryCheckpoint(root_/name,c);}
    void logStop(const Job& job,std::uint64_t assets,std::uint64_t id,const std::string& bundle) {
        const auto path=root_/stopLogName;
        check(path);
        std::string log(stopLogLimit,'\0');
        std::ifstream previous(path,std::ios::binary);
        previous.read(log.data(),log.size());
        log.resize(std::size_t(previous.gcount()));
        previous.close();
        if(!log.empty()&&log.back()!='\n')log.clear();

        auto reason=job.reason;
        std::replace_if(reason.begin(),reason.end(),[](unsigned char c){return c<32||c==127;},' ');
        const auto& c=job.location;
        std::ostringstream entry;
        entry<<c.savedAt<<" #"<<id<<" FFSeraph "<<checkpointRuntime<<" frame="<<c.frame
            <<" map="<<c.map<<" generation="<<c.generation<<" assets="<<assets
            <<" kind="<<int(job.kind)<<" bundle="<<bundle<<" "<<reason<<'\n';
        log+=entry.str();
        if(log.size()>stopLogLimit)log.erase(0,log.find('\n',log.size()-stopLogLimit)+1);
        textFile(stopLogName,log);
    }
public:
    explicit Files(const StoryCaptureConfig& c):config_(c){
        const auto fixed=fixedDeviceCapture(c);
        const auto requested=fixed?c.directory:std::filesystem::absolute(c.directory).lexically_normal();
        require(!std::filesystem::is_symlink(std::filesystem::symlink_status(requested)),"Automatic capture refuses a linked directory");
        std::filesystem::create_directories(requested);
        root_=fixed?requested:std::filesystem::weakly_canonical(requested);
        const auto owner=root_/"owner.txt";check(owner);const bool owned=std::filesystem::exists(owner);
        if(!owned)require(std::filesystem::is_empty(root_),"Automatic capture refuses an unmarked nonempty directory");
        else{std::ifstream in(owner);std::string tag;unsigned r=0,s=0;in>>tag>>r>>s;
            require(tag==magic&&r==c.recentSlots&&s==c.stopSlots,"Automatic capture directory ownership/configuration differs");}
        const auto lockPath=root_/"writer.lock";check(lockPath);
#ifdef _WIN32
        lock_=CreateFileW(lockPath.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        require(lock_!=INVALID_HANDLE_VALUE,"Another writer owns the automatic capture directory");
#elif SERAPH_HAVE_FLOCK
        lock_=::open(lockPath.c_str(),O_CREAT|O_RDWR,0600);
        if(lock_<0||flock(lock_,LOCK_EX|LOCK_NB)!=0){if(lock_>=0)::close(lock_);lock_=-1;throw std::runtime_error("Another writer owns the automatic capture directory");}
#else
        {
            std::lock_guard<std::mutex> guard(lockedMutex);
            require(lockedDirectories.insert(root_).second,"Another writer owns the automatic capture directory");
            lock_=true;
        }
        if(!std::filesystem::exists(lockPath)){std::ofstream touch(lockPath,std::ios::binary);}
#endif
        try{
            if(!owned){for(const auto& e:std::filesystem::directory_iterator(root_))require(e.path().filename()=="writer.lock","Automatic capture directory changed before ownership");
                textFile("owner.txt",std::string(magic)+' '+std::to_string(c.recentSlots)+' '+std::to_string(c.stopSlots)+'\n');}
            std::vector<std::string> names{"owner.txt",stopLogName};
            for(const char* kind:{"recent","stop","recovery"})for(unsigned i=1;i<=(std::string_view(kind)=="recent"?c.recentSlots:std::string_view(kind)=="stop"?c.stopSlots:2);++i){
                const auto base=slotName(kind,i);for(const char* suffix:{".meta",".ffs","-before.ffs",".txt",".ffsave","-before.ffsave"})names.push_back(base+suffix);
                std::ifstream in(root_/(base+".meta"));std::string tag,type;std::uint64_t n=0;int complete=0;
                if(in>>tag>>type>>n>>complete){require(tag==magic&&type==kind&&(complete==0||complete==1),"Automatic capture metadata differs");
                    sequence_=std::max(sequence_,n);
                    if(std::string_view(kind)=="recent"&&n>recentNewest_){recentNewest_=n;recent_=i;}
                    if(kind[0]=='s'&&n>stopNewest_){stopNewest_=n;stop_=i;}
                    if(std::string_view(kind)=="recovery"&&n>recoveryNewest_){recoveryNewest_=n;recovery_=i;}}
            }
            // Only our exact fixed-name temporaries are removed, under the exclusive
            // writer lock. All paths resolve directly inside this owned directory.
            for(const auto& e:std::filesystem::directory_iterator(root_)){const auto name=e.path().filename().string();
                for(const auto& base:names){const auto head=base+".tmp";bool ours=name==head;
                    if(name.compare(0,head.size()+1,head+"-")==0){const auto tail=name.substr(head.size()+1);ours=!tail.empty()&&std::all_of(tail.begin(),tail.end(),[](unsigned char ch){return ch>='0'&&ch<='9';});}
                    if(ours){remove(name);break;}
                }
            }
        }catch(...){unlock();throw;}
    }
    std::uint64_t recentNewest_=0,stopNewest_=0,recoveryNewest_=0;
    unsigned recovery_=0;
    void unlock(){
#ifdef _WIN32
        if(lock_!=INVALID_HANDLE_VALUE){CloseHandle(lock_);lock_=INVALID_HANDLE_VALUE;}
#elif SERAPH_HAVE_FLOCK
        if(lock_>=0){flock(lock_,LOCK_UN);::close(lock_);lock_=-1;}
#else
        if(lock_){std::lock_guard<std::mutex> guard(lockedMutex);lockedDirectories.erase(root_);lock_=false;}
#endif
    }
    ~Files(){unlock();}
    std::filesystem::path write(Job& job,std::uint64_t assets,std::optional<std::uint64_t> replayData,
        std::optional<std::uint64_t> content={},const std::optional<NativeSaveGame>& game={}){
        require(sequence_!=UINT64_MAX,"Automatic capture sequence is exhausted");const auto id=++sequence_;
        const char* kind=job.recovery?"recovery":job.stop?"stop":"recent";
        auto& cursor=job.recovery?recovery_:job.stop?stop_:recent_;
        const auto count=job.recovery?2U:job.stop?config_.stopSlots:config_.recentSlots;cursor=cursor%count+1;
        const auto base=slotName(kind,cursor);const auto header=std::string(magic)+' '+kind+' '+std::to_string(id);
        textFile(base+".meta",header+" 0\n"); // Invalidate the old bundle before replacing any member.
        if(job.recovery) {
            require(replayData.has_value()&&job.native.has_value(),"Recovery is missing its game data identity");
            job.native->gameData=*replayData;job.native->gameDataContent=content;job.native->game=game;job.native->artwork=assets;
            const auto path=root_/(base+".ffsave");check(path);writeNativeSave(path,*job.native);
            textFile(base+".meta",header+" 1\n");
            return {};
        }
        for(auto* c:{&job.current,&job.before})if(*c){(*c)->assets=assets;(*c)->replayData=replayData;}
        if(job.current)checkpoint(base+".ffs",*job.current);else remove(base+".ffs");
        if(job.before)checkpoint(base+"-before.ffs",*job.before);else remove(base+"-before.ffs");
        if(job.stop){
            const auto name=base+"-before.ffsave";
            if(job.nativeBefore){check(root_/name);writeNativeStorySuspend(root_/name,*job.nativeBefore);}
            else remove(name);
        }
        if(job.stop)textFile(base+".txt",job.diagnostic);else remove(base+".txt");
        std::ostringstream metadata;metadata<<header<<" 1\n"<<"runtime "<<std::quoted(checkpointRuntime)<<"\nframe "<<job.location.frame<<"\nmap "<<job.location.map
            <<"\ngeneration "<<job.location.generation<<"\nseed "<<job.location.seed<<"\nassets "<<assets<<"\nlayout "<<job.location.layout
            <<"\nstate "<<job.location.state<<"\nkind "<<int(job.kind)<<"\nreason "<<std::quoted(job.reason)<<"\nreplay "<<bool(job.current)<<"\nbefore "<<bool(job.before)
            <<"\nnative-before "<<bool(job.nativeBefore)<<'\n';
        if(job.attempted){const auto& a=*job.attempted;metadata<<"attempt "<<int(a.kind)<<' '<<a.keys<<' '<<a.confirm<<' '<<a.amount<<' '<<std::quoted(a.text)<<'\n';}
        textFile(base+".meta",metadata.str());
        if(!job.stop)return {};
        logStop(job,assets,id,base);
        return root_/(base+".txt");
    }
};
}
struct StoryCapture::Impl {
    StoryCaptureConfig config;
    std::optional<Mark> safe;
    std::optional<StorySuspend> nativeAnchor;
    std::optional<StoryInput> attempted;
    std::uint32_t seed=0x53455241;
    unsigned rolledAt=0;
    std::optional<unsigned> recoveredAt;
    std::string lastStop;
    mutable std::mutex mutex;
    std::condition_variable wake,idle;
    // Jobs hold two native snapshots (about 44 KB). Keep them on the heap:
    // console threads can start with small stacks (32 KiB on the 3DS).
    std::deque<std::unique_ptr<Job>> queue;
    StoryCaptureStatus status;
    bool closing=false;
    bool replayable=true;
    std::thread writer;
    explicit Impl(StoryCaptureConfig c):config(std::move(c)){
        require(config.interval>0&&config.recentSlots>0&&config.recentSlots<=8&&config.stopSlots>0&&config.stopSlots<=8,"Invalid automatic capture bounds");
        require(!config.directory.empty()&&!config.assets.empty(),"Automatic capture paths are required");
        if(!fixedDeviceCapture(config)){
            const auto destination=std::filesystem::weakly_canonical(config.directory),assets=std::filesystem::weakly_canonical(config.assets);
            auto a=assets.begin(),d=destination.begin();for(;a!=assets.end()&&d!=destination.end()&&*a==*d;++a,++d){}
            require(a!=assets.end(),"Automatic capture must be outside the game assets");
        }
        writer=std::thread([this]{run();});
    }
    ~Impl(){{std::lock_guard<std::mutex> lock(mutex);closing=true;}wake.notify_one();writer.join();}
    void warning(const std::exception& e){bool changed=false;{std::lock_guard<std::mutex> lock(mutex);changed=status.warning!=e.what();status.warning=e.what();}
        if(changed)std::cerr<<"Automatic capture: "<<e.what()<<'\n';}
    void push(Job&& work){auto job=std::make_unique<Job>(std::move(work));std::lock_guard<std::mutex> lock(mutex);
        // Coalesce rolling writes, retaining the newest pending checkpoint. Stop
        // jobs independently retain the newest stopSlots requests; disk has the
        // same bound even during rapid New Game/load cycles.
        if(!job->stop){const auto old=std::find_if(queue.begin(),queue.end(),[&](const auto& j){return !j->stop&&j->recovery==job->recovery;});
            if(old!=queue.end()){queue.erase(old);++status.droppedRecent;}}
        else if(std::count_if(queue.begin(),queue.end(),[](const auto& j){return j->stop;})>=config.stopSlots)
            queue.erase(std::find_if(queue.begin(),queue.end(),[](const auto& j){return j->stop;}));
        queue.push_back(std::move(job));status.queued=unsigned(queue.size());wake.notify_one();
    }
    void run(){std::unique_ptr<Files> files;auto assets=config.knownAssets;auto replayData=config.knownReplay;auto content=config.knownContent;
        std::optional<NativeSaveGame> game;bool gameKnown=false;
        for(;;){std::unique_ptr<Job> next;{std::unique_lock<std::mutex> lock(mutex);wake.wait(lock,[this]{return closing||!queue.empty();});if(queue.empty())break;
                next=std::move(queue.front());queue.pop_front();status.queued=unsigned(queue.size());status.busy=true;}
            Job& job=*next;
            try{if(!files)files=std::make_unique<Files>(config);if(!assets)assets=storyAssetFingerprint(config.assets);
                if((config.portable||config.nativeRecovery) && !replayData)replayData=storyReplayDataFingerprint(config.assets);
                // Recovery saves also carry the content identity (GDID) so they
                // survive repackaging the same game data, like player saves.
                if(job.recovery && !content)content=storyGameDataContent(config.assets);
                if(job.recovery && !gameKnown){if(auto card=gameCardBeside(config.assets))game=std::move(card->game);gameKnown=true;}
                const auto report=files->write(job,*assets,job.recovery||config.portable?replayData:std::nullopt,
                    job.recovery?content:std::nullopt,game);
                std::lock_guard<std::mutex> lock(mutex);status.warning.clear();if(!report.empty())status.lastReport=report;
            }catch(const std::exception& e){warning(e);}
            {std::lock_guard<std::mutex> lock(mutex);status.busy=false;if(queue.empty())idle.notify_all();}
        }
    }
};
StoryCapture::StoryCapture(StoryCaptureConfig c):impl_(std::make_unique<Impl>(std::move(c))){}
StoryCapture::~StoryCapture()=default;
void StoryCapture::startSession(const FieldStoryRuntime& s,const StoryJournal& j,std::uint32_t seed){
    try{startNativeSession();impl_->replayable=true;impl_->seed=seed;impl_->rolledAt=s.frame;
        if(!s.retainedBoundary&&!s.pendingService)impl_->safe=mark(s,j,seed,impl_->config.layout);
    }catch(const std::exception& e){impl_->warning(e);}
}
void StoryCapture::startNativeSession(){
    impl_->replayable=false;impl_->nativeAnchor.reset();impl_->safe.reset();impl_->attempted.reset();impl_->lastStop.clear();
    impl_->recoveredAt.reset();
}
void StoryCapture::startNativeSession(const FieldStoryRuntime& s,const StorySuspend& recording){
    startNativeSession();
    try {
        if(s.retainedBoundary||s.pendingService)return;
        impl_->safe=mark(s,recording.journal,impl_->seed,recording.layout);
        impl_->nativeAnchor=StorySuspend{recording.anchor,recording.runtime,recording.formation,recording.background,{},recording.layout};
    }catch(const std::exception& e){impl_->safe.reset();impl_->warning(e);}
}
void StoryCapture::attempting(const StoryInput& a){try{impl_->attempted=a;}catch(const std::exception& e){impl_->warning(e);}}
void StoryCapture::succeeded(const FieldStoryRuntime& s,const StoryJournal& j){
    try{if(s.retainedBoundary||s.pendingService)return;impl_->attempted.reset();
        if(impl_->config.nativeRecovery&&!s.debugProfile){
            if(!impl_->recoveredAt||s.frame<*impl_->recoveredAt)impl_->recoveredAt=s.frame;
            const bool mapEntry=nativeMapEntryReady(s);
            const bool idleDue=s.frame-*impl_->recoveredAt>=impl_->config.interval&&
                s.canOpenFieldMenu()&&nativeSaveBlocker(s).empty();
            if(mapEntry||idleDue){
                const auto now=std::chrono::duration_cast<std::chrono::seconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                Job job;job.recovery=true;
                job.native=mapEntry?captureNativeMapEntry(s,std::uint64_t(now)):
                    captureNativeFieldResume(s,NativeSaveKind::normal,0,0,std::uint64_t(now));
                impl_->push(std::move(job));impl_->recoveredAt=s.frame;
            }
        }
        // Rolling Replay States are original-play evidence; assisted sessions
        // keep native recovery and stop logs only.
        if(s.assists.used)impl_->replayable=false;
        if(!impl_->replayable&&!impl_->nativeAnchor)return;
        impl_->safe=mark(s,j,impl_->seed,impl_->config.layout);
        if(impl_->replayable&&impl_->config.legacyReplayStates&&s.frame-impl_->rolledAt>=impl_->config.interval){Job job;job.location=impl_->safe->checkpoint;job.current=prefix(*impl_->safe,j);impl_->push(std::move(job));impl_->rolledAt=s.frame;}
    }catch(const std::exception& e){impl_->warning(e);}
}
void StoryCapture::stopped(const FieldStoryRuntime& s,const StoryJournal& j,const std::string& reason,StoryStopKind kind,const std::string& diagnostic){
    try{std::ostringstream key;key<<s.frame<<'/'<<s.mapId<<'/'<<s.mapGeneration<<'/'<<int(kind)<<'/'<<reason;if(key.str()==impl_->lastStop)return;
        Job job;job.stop=true;job.kind=kind;job.reason=reason.substr(0,2048);job.location=mark(s,j,impl_->seed,impl_->config.layout).checkpoint;job.attempted=impl_->attempted;
        const std::string truncated="\n[Automatic diagnostic truncated at64KiB]\n";
        job.diagnostic=diagnostic.size()>diagnosticLimit?diagnostic.substr(0,diagnosticLimit-truncated.size())+truncated:diagnostic;
        if(impl_->safe) {
            auto previous=prefix(*impl_->safe,j);
            if(impl_->nativeAnchor){
                job.nativeBefore=impl_->nativeAnchor;
                auto& save=*job.nativeBefore;
                save.frame=previous.frame;save.map=previous.map;save.state=previous.state;
                save.journal=std::move(previous.journal);
            }else if(impl_->config.legacyReplayStates)job.before=std::move(previous);
        }
        if(impl_->replayable&&impl_->config.legacyReplayStates&&kind==StoryStopKind::runtime&&!s.pendingService&&s.retainedBoundary&&*s.retainedBoundary==reason&&reason.size()<=2048){job.current=job.location;job.current->journal=j;job.current->boundary=reason;}
        impl_->push(std::move(job));impl_->lastStop=key.str();
    }catch(const std::exception& e){impl_->warning(e);}
}
std::optional<std::filesystem::path> latestNativeRecovery(const std::filesystem::path& directory,const GameDataIdentity& data) {
    std::optional<std::filesystem::path> latest;std::uint64_t newest=0;
    for(unsigned i=1;i<=2;++i) {
        const auto base=slotName("recovery",i);const auto path=directory/(base+".ffsave");
        std::ifstream metadata(directory/(base+".meta"));
        std::string tag,kind;std::uint64_t id=0;int complete=0;
        if(!(metadata>>tag>>kind>>id>>complete)||tag!=magic||kind!="recovery"||complete!=1||id<=newest)continue;
        try {
            const auto s=readNativeSave(path);
            if(s.kind==NativeSaveKind::normal&&!s.suspend&&!s.debugProfile&&
               nativeSaveGameDataCompatible(s,data)){latest=path;newest=id;}
        }catch(const std::exception&){}
    }
    return latest;
}
StoryCaptureStatus StoryCapture::status()const{std::lock_guard<std::mutex> lock(impl_->mutex);return impl_->status;}
void StoryCapture::flush(){std::unique_lock<std::mutex> lock(impl_->mutex);impl_->idle.wait(lock,[this]{return impl_->queue.empty()&&!impl_->status.busy;});}
}
