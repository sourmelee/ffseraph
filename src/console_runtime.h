#pragma once
// The PS4's initial thread has a stack fixed by the system. The game runs on
// its own thread there, as docs/PORTABILITY_DECISIONS.md requires. Other
// platforms call the entry point directly.
#include <system_error>
#if defined(__PS4__)
#include <orbis/libkernel.h>
#endif

namespace seraph {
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
#else
    return entry(argc,argv);
#endif
}
}
