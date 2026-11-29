#include "debug_stop_history.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace seraph {
namespace {
const char* captureMagic="FFSERAPH_AUTO_CAPTURE_V1";
std::filesystem::path withSuffix(std::filesystem::path path,const char* suffix){return path+=suffix;}
bool regular(const std::filesystem::path& path){return std::filesystem::is_regular_file(std::filesystem::symlink_status(path));}
bool directory(const std::filesystem::path& path){return !path.empty()&&std::filesystem::is_directory(std::filesystem::symlink_status(path));}
std::string captureText(const std::filesystem::path& path){
    if(!regular(path))throw std::runtime_error("Stop evidence is unavailable.");
    std::ifstream in(path,std::ios::binary);
    std::string bytes(65537,'\0');
    if(!in)throw std::runtime_error("Stop evidence could not be read.");
    in.read(bytes.data(),bytes.size());
    if(in.bad()||in.gcount()>65536)throw std::runtime_error("Stop evidence has an invalid size.");
    bytes.resize(std::size_t(in.gcount()));
    return bytes;
}
template<class T> bool readKey(std::istream& in,const char* key,T&& value){
    std::string name;return bool(in>>name)&&name==key&&bool(in>>value);
}
std::optional<DebugStopBundle> readBundle(const std::filesystem::path& base,bool pinned){
    const auto meta=withSuffix(base,".meta"),report=withSuffix(base,".txt");
    if(!regular(meta)||!regular(report))return {};
    std::istringstream in(captureText(meta));
    std::string magic,kind;int complete=0;
    DebugStopBundle bundle;bundle.base=base;bundle.pinned=pinned;
    if(!(in>>magic>>kind>>bundle.sequence>>complete)||magic!=captureMagic||kind!="stop"||complete!=1)return {};
    if(!readKey(in,"runtime",std::quoted(bundle.runtime))||!readKey(in,"frame",bundle.frame)||!readKey(in,"map",bundle.map))return {};
    std::uint64_t number=0;
    for(const char* key:{"generation","seed","assets","layout","state","kind"})if(!readKey(in,key,number))return {};
    bool replay=false,before=false,native=false;
    if(!readKey(in,"reason",std::quoted(bundle.reason))||!readKey(in,"replay",replay)||!readKey(in,"before",before))return {};
    // Older capture metadata ends here or proceeds directly to the input record.
    std::string field;if(in>>field&&field=="native-before"&&!(in>>native))return {};
    if(native&&regular(withSuffix(base,"-before.ffsave")))bundle.prefix=DebugStopBundle::Prefix::native;
    else if(before&&regular(withSuffix(base,"-before.ffs")))bundle.prefix=DebugStopBundle::Prefix::legacy;
    return bundle;
}
void checkCurrent(const DebugStopBundle& expected){
    const auto live=readBundle(expected.base,expected.pinned);
    if(!live||live->sequence!=expected.sequence||live->prefix!=expected.prefix)
        throw std::runtime_error("This bundle changed. Reopen Stop History to refresh it.");
}
}

std::vector<DebugStopBundle> debugStopHistory(const std::filesystem::path& rolling,const std::filesystem::path& pins){
    std::vector<DebugStopBundle> result;
    const auto add=[&](const std::filesystem::path& base,bool pinned){
        try{if(auto entry=readBundle(base,pinned))result.push_back(std::move(*entry));}catch(const std::exception&){}
    };
    if(directory(rolling))for(int i=1;i<=8;++i)add(rolling/("stop-0"+std::to_string(i)),false);
    if(directory(pins))for(const auto& entry:std::filesystem::directory_iterator(pins))
        if(entry.path().filename().native().find(std::filesystem::path("stop-").native())==0&&directory(entry.path()))add(entry.path()/"stop",true);
    std::stable_sort(result.begin(),result.end(),[](const auto& a,const auto& b){
        if(a.pinned!=b.pinned)return !a.pinned;
        return a.sequence>b.sequence;
    });
    return result;
}

std::variant<StorySuspend,StoryCheckpoint> readDebugStopPrefix(const DebugStopBundle& bundle){
    checkCurrent(bundle);
    if(bundle.prefix==DebugStopBundle::Prefix::native){
        auto session=storySuspendFromNativeSave(readNativeSave(withSuffix(bundle.base,"-before.ffsave")));
        checkCurrent(bundle);
        return session;
    }
    if(bundle.prefix==DebugStopBundle::Prefix::legacy){
        auto checkpoint=readStoryCheckpoint(withSuffix(bundle.base,"-before.ffs"));
        if(!checkpoint.boundary.empty())throw std::runtime_error("This checkpoint contains the failed state.");
        checkCurrent(bundle);
        return checkpoint;
    }
    throw std::runtime_error("This stop only has a diagnostic.");
}

std::string readDebugStopDiagnostic(const DebugStopBundle& bundle){
    checkCurrent(bundle);
    auto contents=captureText(withSuffix(bundle.base,".txt"));
    checkCurrent(bundle);
    return contents;
}

void pinDebugStop(const DebugStopBundle& bundle,const std::filesystem::path& pins){
    if(bundle.pinned)throw std::runtime_error("This stop is already pinned.");
    checkCurrent(bundle);
    std::filesystem::create_directories(pins);
    if(!directory(pins))throw std::runtime_error("Pinned stop directory is unavailable.");
    const auto epoch=std::chrono::system_clock::now().time_since_epoch().count();
    const auto destination=pins/("stop-"+std::to_string(bundle.sequence)+"-"+std::to_string(epoch));
    if(!std::filesystem::create_directory(destination))throw std::runtime_error("Could not allocate a pinned stop directory.");
    const auto target=destination/"stop";
    const auto copy=[&](const char* suffix,bool required){
        const auto path=withSuffix(bundle.base,suffix);
        if(regular(path))std::filesystem::copy_file(path,withSuffix(target,suffix));
        else if(required)throw std::runtime_error("Stop evidence changed while pinning.");
    };
    try{
        copy(".txt",true);
        if(bundle.prefix==DebugStopBundle::Prefix::native)copy("-before.ffsave",true);
        if(bundle.prefix==DebugStopBundle::Prefix::legacy)copy("-before.ffs",true);
        copy(".ffs",false);
        checkCurrent(bundle);
        copy(".meta",true);
        checkCurrent(bundle);
    }catch(...){
        // The directory was allocated here for one bundle. Remove only its owned names.
        std::error_code ignored;
        for(const char* suffix:{".meta",".txt","-before.ffsave","-before.ffs",".ffs"})std::filesystem::remove(withSuffix(target,suffix),ignored);
        std::filesystem::remove(destination,ignored);
        throw;
    }
}
}
