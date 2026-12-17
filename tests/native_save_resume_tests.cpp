// "Resume on launch" picks the newest usable save (no game data needed).
#include "native_save.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
constexpr std::uint64_t replay=0x1111222233334444ULL,content=0x5555666677778888ULL;
fs::path put(const fs::path& dir,const std::string& name,std::uint64_t savedAt,std::uint32_t debug=0,
    std::uint64_t data=replay,std::optional<std::uint64_t> gdid=content) {
    NativeSaveState s;s.engine="resume";s.gameData=data;s.gameDataContent=gdid;s.savedAt=savedAt;s.map=805;s.debugProfile=debug;
    s.leader="Sol";for(auto& g:s.groups){g.fill(-1);g[0]=0;}
    const auto path=dir/name;writeNativeSave(path,s);return path;
}
}

int main(int argc,char** argv) {
    try {
        check(argc==2,"usage: seraph_native_save_resume_tests WORK_DIR");
        const auto dir=fs::path(argv[1])/"native-save-resume";
        fs::remove_all(dir);fs::create_directories(dir);
        const GameDataIdentity selected(replay,content);
        const auto older=put(dir,"save-1.ffsave",100),newer=put(dir,"quick-save.ffsave",300),middle=put(dir,"recovery-01.ffsave",200);
        const auto missing=dir/"save-2.ffsave";
        check(newestResumableNativeSave({older,missing,newer,middle},selected)==newer,"newest save wins");
        check(!newestResumableNativeSave({missing},selected),"nothing to resume");

        const auto debug=put(dir,"debug.ffsave",900,1);
        check(newestResumableNativeSave({older,debug},selected)==older,"debug saves are never resumed");
        const auto foreign=put(dir,"foreign.ffsave",900,0,replay^1,content^1);
        check(newestResumableNativeSave({older,foreign},selected)==older,"saves for other game data are skipped");
        const auto repackaged=put(dir,"repackaged.ffsave",900,0,replay^1,content);
        check(newestResumableNativeSave({older,repackaged},selected)==repackaged,"same content after repackaging still resumes");

        const auto torn=dir/"torn.ffsave";{std::ofstream(torn,std::ios::binary)<<"FFSV";}
        check(newestResumableNativeSave({torn,older},selected)==older,"damaged files are skipped");
        const auto tie=put(dir,"tie.ffsave",100);
        check(newestResumableNativeSave({older,tie},selected)==older,"ties keep the earlier candidate");
        fs::remove_all(dir);
        std::cout<<"native save resume OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
