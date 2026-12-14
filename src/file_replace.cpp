#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif
#include "file_replace.h"
#include <atomic>
#include <chrono>
#include <exception>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>

namespace seraph {
namespace fs=std::filesystem;
namespace {
std::function<void(ReplaceStep)>& faultHook(){static std::function<void(ReplaceStep)> hook;return hook;}
std::atomic<bool> refuseExistingRename{false};
// A simulated stop must skip all cleanup, exactly like a real crash.
struct SimulatedStop {std::exception_ptr error;};
void reached(ReplaceStep step) {
    auto& hook=faultHook();
    if(!hook)return;
    try{hook(step);}catch(...){throw SimulatedStop{std::current_exception()};}
}
[[noreturn]] void fail(const std::string& what,const std::string& detail) {throw std::runtime_error(what+" "+detail);}
fs::path temporaryFor(const fs::path& target) {
    static std::atomic<unsigned> sequence{0};
    auto temporary=target;
    // Digits only after ".tmp-": automatic capture removes exactly that shape.
    const auto unique=std::to_string(sequence++%10000U);
    temporary+=".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+std::string(4-unique.size(),'0')+unique;
    return temporary;
}
// Write the complete contents and ask the OS to put them on storage.
void writeFlushed(const fs::path& path,const void* data,std::size_t size,const std::string& what) {
#ifdef _WIN32
    const HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)fail(what,"could not be written.");
    const auto* bytes=static_cast<const char*>(data);bool ok=true;
    while(ok&&size){
        const DWORD chunk=size>0x40000000U?0x40000000U:DWORD(size);DWORD written=0;
        ok=WriteFile(file,bytes,chunk,&written,nullptr)&&written==chunk;bytes+=written;size-=written;
    }
    ok=ok&&FlushFileBuffers(file);
    CloseHandle(file);
    if(!ok)fail(what,"could not be written.");
#else
    int flags=O_WRONLY|O_CREAT|O_TRUNC;
#ifdef O_CLOEXEC
    flags|=O_CLOEXEC;
#endif
    const int file=::open(path.c_str(),flags,0644);
    if(file<0)fail(what,"could not be written.");
    const auto* bytes=static_cast<const char*>(data);bool ok=true;
    while(ok&&size){
        const auto written=::write(file,bytes,size);
        if(written<0&&errno==EINTR)continue;
        ok=written>0;if(ok){bytes+=written;size-=std::size_t(written);}
    }
    // Some homebrew C libraries do not implement fsync; their writes are
    // already synchronous, so only a real I/O error counts as failure.
    if(ok&&::fsync(file)!=0&&errno!=EINVAL&&errno!=ENOSYS&&errno!=ENOTSUP)ok=false;
    if(::close(file)!=0)ok=false;
    if(!ok)fail(what,"could not be written.");
#endif
}
void flushExisting(const fs::path& path) noexcept {
#ifdef _WIN32
    const HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file!=INVALID_HANDLE_VALUE){FlushFileBuffers(file);CloseHandle(file);}
#else
    const int file=::open(path.c_str(),O_RDONLY);
    if(file>=0){::fsync(file);::close(file);}
#endif
}
// Persist the directory entry change where the platform supports it.
void flushDirectory([[maybe_unused]] const fs::path& directory) noexcept {
#if !defined(_WIN32) && (defined(__linux__) || defined(__APPLE__) || defined(__FreeBSD__))
    const int handle=::open(directory.empty()?".":directory.c_str(),O_RDONLY);
    if(handle>=0){::fsync(handle);::close(handle);}
#endif
}
fs::path replacedAsidePath(const fs::path& target){auto aside=target;aside+=".old";return aside;}
// Move `from` over `to`. `primary` marks the install of the real target, where
// the fault hook observes the console fallback's removal step.
void install(const fs::path& from,const fs::path& to,bool primary,const std::string& what) {
#ifdef _WIN32
    if(!MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))fail(what,"could not be replaced.");
    (void)primary;
#else
    std::error_code error;
    if(!fs::is_regular_file(from,error))fail(what,"could not be replaced.");
    if(!refuseExistingRename){fs::rename(from,to,error);if(!error){flushDirectory(to.parent_path());return;}}
    if(!fs::exists(fs::symlink_status(to,error))){
        fs::rename(from,to,error);
        if(error)fail(what,"could not be replaced.");
        flushDirectory(to.parent_path());return;
    }
    // Rename refuses an existing destination: move the old file aside first,
    // so a complete copy survives a stop between the two renames.
    const auto aside=replacedAsidePath(to);
    fs::remove(aside,error);
    fs::rename(to,aside,error);
    if(error)fail(what,"could not be replaced.");
    if(primary)reached(ReplaceStep::targetRemoved);
    fs::rename(from,to,error);
    if(error){std::error_code ignored;fs::rename(aside,to,ignored);fail(what,"could not be replaced.");}
    flushDirectory(to.parent_path());
    fs::remove(aside,error);
#endif
}
std::vector<char> readAll(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    std::vector<char> bytes((std::istreambuf_iterator<char>(in)),{});
    if(!in.eof()&&!in)throw std::runtime_error("read");
    return bytes;
}
void copyWithFlush(const fs::path& source,const fs::path& destination,const std::string& what) {
    const auto bytes=readAll(source);
    const auto temporary=temporaryFor(destination);
    try{writeFlushed(temporary,bytes.data(),bytes.size(),what);install(temporary,destination,false,what);}
    catch(...){std::error_code ignored;fs::remove(temporary,ignored);throw;}
}
}

fs::path replaceBackupPath(const fs::path& target) {auto backup=target;backup+=".bak";return backup;}

void replaceFileContents(const fs::path& target,const void* data,std::size_t size,ReplaceOptions options,const std::string& what) {
    if(target.has_parent_path())fs::create_directories(target.parent_path());
    const auto temporary=temporaryFor(target);
    try {
        writeFlushed(temporary,data,size,what);
        reached(ReplaceStep::temporaryWritten);
        std::error_code error;
        if(options.keepBackup&&fs::is_regular_file(target,error)){
            try{copyWithFlush(target,replaceBackupPath(target),what);}
            catch(const SimulatedStop&){throw;}
            catch(const std::exception&){fail(what,"backup could not be written.");}
            reached(ReplaceStep::backupWritten);
        }
        install(temporary,target,true,what);
        reached(ReplaceStep::installed);
    }catch(const SimulatedStop& stop){
        std::rethrow_exception(stop.error);
    }catch(...){
        std::error_code ignored;fs::remove(temporary,ignored);
        restoreInterruptedReplace(target);
        throw;
    }
}

bool commitReplacement(const fs::path& temporary,const fs::path& target,ReplaceOptions options) noexcept {
    try {
        flushExisting(temporary);
        std::error_code error;
        if(options.keepBackup&&fs::is_regular_file(target,error))copyWithFlush(target,replaceBackupPath(target),"File");
        install(temporary,target,true,"File");
        return true;
    }catch(...){
        std::error_code ignored;fs::remove(temporary,ignored);
        restoreInterruptedReplace(target);
        return false;
    }
}

bool restoreInterruptedReplace(const fs::path& target) noexcept {
    try {
        std::error_code error;
        if(fs::exists(target,error))return true;
        // The file moved aside by a console-style replace is the newest copy.
        const auto aside=replacedAsidePath(target);
        if(fs::is_regular_file(aside,error)){fs::rename(aside,target,error);if(!error)return true;}
        const auto backup=replaceBackupPath(target);
        if(!fs::is_regular_file(backup,error))return false;
        copyWithFlush(backup,target,"File");
        return fs::exists(target,error);
    }catch(...){return false;}
}

void setReplaceFaultForTesting(std::function<void(ReplaceStep)> hook){faultHook()=std::move(hook);}
void setRenameRefusesExistingForTesting(bool refuse){refuseExistingRename=refuse;}
}
