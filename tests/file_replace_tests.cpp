// Crash safety of the shared file replacement (no game data needed).
// Each fault point stops the write the way a crash or power loss would and
// checks that a complete old or new copy can still be read.
#include "file_replace.h"
#include "native_save.h"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
struct Stop {};
std::string text(const fs::path& p){std::ifstream in(p,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
void put(const fs::path& p,const std::string& s){std::ofstream(p,std::ios::binary)<<s;}
const char* name(ReplaceStep step){
    switch(step){case ReplaceStep::temporaryWritten:return "temporary written";case ReplaceStep::backupWritten:return "backup written";
        case ReplaceStep::targetRemoved:return "target removed";case ReplaceStep::installed:return "installed";}
    return "?";
}
NativeSaveState sample(unsigned frames){
    NativeSaveState s;s.engine="test";s.gameData=0x6dc8a8b544445e17ULL;s.artwork=1;s.savedAt=1797206400ULL;s.frames=frames;
    s.map=805;s.x=3;s.y=17;s.leader="Sol";s.story=7;for(auto& g:s.groups){g.fill(-1);g[0]=0;g[1]=1;}
    return s;
}
std::uint64_t fnv(const std::string& bytes,std::size_t from,std::size_t to,std::uint64_t value){
    for(std::size_t i=from;i<to;++i)value=(value^static_cast<unsigned char>(bytes[i]))*1099511628211ULL;return value;
}
// Re-sign a save so it stays intact while saying it needs a newer format.
void markNewerFormat(const fs::path& p){
    auto bytes=text(p);bytes[4]=char(0x7f);bytes[5]=0;
    auto value=fnv(bytes,0,24,14695981039346656037ULL);value=fnv(bytes,32,bytes.size(),value);
    for(int i=0;i<8;++i)bytes[24+i]=char((value>>(8*i))&0xff);
    put(p,bytes);
}
void faultMatrix(const fs::path& root){
    for(bool refuse:{false,true})for(auto step:{ReplaceStep::temporaryWritten,ReplaceStep::backupWritten,ReplaceStep::targetRemoved,ReplaceStep::installed}){
        const auto dir=root/(std::string(refuse?"refuse-":"rename-")+std::to_string(int(step)));
        fs::create_directories(dir);const auto target=dir/"save.bin";
        put(target,"old contents");put(replaceBackupPath(target),"older contents");
        setRenameRefusesExistingForTesting(refuse);
        bool stopped=false;
        setReplaceFaultForTesting([&](ReplaceStep at){if(at==step){stopped=true;throw Stop{};}});
        try{replaceFileContents(target,std::string("new contents"),ReplaceOptions{true});}catch(const Stop&){}
        setReplaceFaultForTesting({});
        check(restoreInterruptedReplace(target),std::string("no file after stop at ")+name(step));
        const auto now=text(target);
        check(now=="old contents"||now=="new contents",std::string("torn file after stop at ")+name(step)+": "+now);
        if(!stopped)check(now=="new contents","completed write lost its contents");
        if(stopped&&step==ReplaceStep::temporaryWritten)check(now=="old contents"&&text(replaceBackupPath(target))=="older contents","early stop changed files");
        if(stopped&&step!=ReplaceStep::temporaryWritten)check(text(replaceBackupPath(target))=="old contents","backup does not hold the previous file");
        // The next ordinary write succeeds and leaves a single consistent pair.
        replaceFileContents(target,std::string("next contents"),ReplaceOptions{true});
        check(text(target)=="next contents"&&(text(replaceBackupPath(target))=="new contents"||text(replaceBackupPath(target))=="old contents"),"write after stop failed");
    }
    setRenameRefusesExistingForTesting(false);
}
void plainWrites(const fs::path& root){
    for(bool refuse:{false,true}){
        setRenameRefusesExistingForTesting(refuse);
        const auto target=root/(refuse?"plain-refuse.txt":"plain.txt");
        replaceFileContents(target,std::string("one"));replaceFileContents(target,std::string("two"));
        check(text(target)=="two"&&!fs::exists(replaceBackupPath(target)),"plain replace failed or kept a backup");
        const auto temporary=root/(refuse?"commit-refuse.tmp":"commit.tmp");
        put(temporary,"three");
        check(commitReplacement(temporary,target)&&text(target)=="three"&&!fs::exists(temporary),"commit of a written temporary failed");
        check(!commitReplacement(root/"missing.tmp",target)&&text(target)=="three","failed commit damaged the target");
    }
    setRenameRefusesExistingForTesting(false);
    for(const auto& e:fs::directory_iterator(root))
        check(e.path().filename().string().find(".tmp-")==std::string::npos,"temporary left behind: "+e.path().filename().string());
}
void recoveredResave(const fs::path& root){
    for(bool refuse:{false,true})for(auto step:{ReplaceStep::temporaryWritten,ReplaceStep::backupWritten,
                                                ReplaceStep::targetRemoved,ReplaceStep::installed}){
        setRenameRefusesExistingForTesting(refuse);
        const auto path=root/(std::string(refuse?"fallback-":"atomic-")+name(step)+".ffsave");
        writeNativeSave(path,sample(100));writeNativeSave(path,sample(200));
        const auto good=text(replaceBackupPath(path));
        for(int attempt=0;attempt<2;++attempt){
            put(path,attempt?"FFSV":text(path).substr(0,40));
            bool recovered=false;
            check(readNativeSave(path,&recovered).frames==100&&recovered,"backup recovery not reported");
            setReplaceFaultForTesting([&](ReplaceStep at){if(at==step)throw Stop{};});
            try{writeNativeSave(path,sample(300));}catch(const Stop&){}
            setReplaceFaultForTesting({});
            check(text(replaceBackupPath(path))==good,"resave replaced good backup with damaged bytes");
            const auto frame=readNativeSave(path).frames;
            check(frame==100||frame==300,"neither generation survived resave");
        }
        writeNativeSave(path,sample(400));writeNativeSave(path,sample(500));
        check(readNativeSave(replaceBackupPath(path)).frames==400,"rotation did not resume");
    }
    setRenameRefusesExistingForTesting(false);
}
void nativeSaves(const fs::path& root){
    for(bool refuse:{false,true}){
        setRenameRefusesExistingForTesting(refuse);
        const auto path=root/(refuse?"refuse.ffsave":"save.ffsave");
        writeNativeSave(path,sample(100));writeNativeSave(path,sample(200));
        check(readNativeSave(path).frames==200&&readNativeSave(replaceBackupPath(path)).frames==100,"native save backup generation");
        // Torn file: fall back to the previous save.
        auto bytes=text(path);put(path,bytes.substr(0,bytes.size()/2));
        check(readNativeSave(path).frames==100&&readNativeSaveSummary(path).frames==100,"torn save did not fall back to its backup");
        // Damaged byte: same.
        bytes[bytes.size()-1]^=0x55;put(path,bytes);
        check(readNativeSave(path).frames==100,"damaged save did not fall back to its backup");
        // Missing file after an interrupted console-style replace.
        fs::remove(path);
        check(nativeSaveExists(path)&&readNativeSave(path).frames==100,"missing save was not restored from its backup");
        // An intact save from a newer FFSeraph must be reported, never replaced by the backup.
        writeNativeSave(path,sample(300));markNewerFormat(path);
        bool refused=false;
        try{readNativeSave(path);}catch(const std::exception& e){refused=std::strstr(e.what(),"newer FFSeraph")!=nullptr;}
        check(refused,"newer-format save fell back to an older backup");
    }
    setRenameRefusesExistingForTesting(false);
}
}

int main(int argc,char** argv){
    try{
        check(argc==2,"usage: seraph_file_replace_tests <scratch-directory>");
        const fs::path root=fs::path(argv[1])/"file-replace";
        std::error_code ignored;fs::remove_all(root,ignored);fs::create_directories(root);
        faultMatrix(root/"faults");plainWrites(root/"plain");nativeSaves(root/"native");recoveredResave(root/"recovered");
        fs::remove_all(root,ignored);
        std::cout<<"file replacement survives every stop point, with and without replace-on-rename\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
