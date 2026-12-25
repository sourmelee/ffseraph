#pragma once
// The PS4 and PS3 limit the initial thread's stack. The game runs on
// its own thread there, as docs/PORTABILITY_DECISIONS.md requires. Other
// platforms call the entry point directly.
#include <system_error>
#if defined(__PS4__)
#include <orbis/libkernel.h>
#elif defined(__PS3__)
#include "ps3_threads.h"
#include <cstdint>
#include <cstdio>
#include <unistd.h>
#elif defined(__vita__)
#include <psp2/power.h>
#elif defined(__WIIU__)
#include <cstdio>
#include <unistd.h>
#endif

namespace seraph {
// The Wii U and PS3 record a file's size when it is closed or flushed: without this,
// a crash or a power cut leaves an empty log. Cheap while the log is unchanged.
inline void keepDeviceLog() {
#if defined(__WIIU__) || defined(__PS3__)
    static off_t kept=0;
    const auto end=lseek(fileno(stderr),0,SEEK_CUR);
    if(end!=kept){kept=end;fsync(fileno(stderr));}
#endif
}
inline int runGameThread(int(*entry)(int,char**),int argc,char** argv) {
#if defined(__PS4__)
    struct Call {int(*entry)(int,char**);int argc;char** argv;int result;} call{entry,argc,argv,1};
    OrbisPthreadAttr attributes;
    int error=scePthreadAttrInit(&attributes);
    if(!error)error=scePthreadAttrSetstacksize(&attributes,4*1024*1024);
    OrbisPthread thread;
    if(!error)error=scePthreadCreate(&thread,&attributes,[](void* value)->void*{
        auto& c=*static_cast<Call*>(value);
        c.result=c.entry(c.argc,c.argv);
        return nullptr;
    },&call,"FFSeraph game");
    if(error)throw std::system_error(error&0xff,std::generic_category(),"Cannot start the game thread");
    scePthreadAttrDestroy(&attributes);
    scePthreadJoin(thread,nullptr);
    return call.result;
#elif defined(__PS3__)
    // The system gives the first thread at most 1 MiB.
    struct Call {int(*entry)(int,char**);int argc;char** argv;} call{entry,argc,argv};
    unsigned long long thread=0;
    const int error=ps3StartThread(&thread,[](void* value)->void*{
        const auto& c=*static_cast<Call*>(value);
        return reinterpret_cast<void*>(std::intptr_t(c.entry(c.argc,c.argv)));
    },&call,4*1024*1024,1001);
    if(error)throw std::system_error(error,std::generic_category(),"Cannot start the game thread");
    void* result=nullptr;
    ps3JoinThread(thread,&result);
    return int(reinterpret_cast<std::intptr_t>(result));
#elif defined(__vita__)
    // Homebrew starts at the system's default 333 MHz. 444 MHz is the highest
    // setting retail games use; the buses and GPU move to their matching steps.
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    return entry(argc,argv);
#else
    return entry(argc,argv);
#endif
}
}
