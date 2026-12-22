// Nintendo consoles give a thread started without a stack size (std::thread,
// std::async) a small stack: 32 KiB on the 3DS, 128 KiB on the Switch. A
// worker that outgrew it wrote past its stack into the neighbouring heap
// block and crashed another thread later (3DS 0.3.0). The link wraps the
// C library's thread hook so such threads start with a larger stack.
#if defined(__3DS__) || defined(__SWITCH__)
#include "console_crash.h"
#include <cstddef>
#include <new>

struct __pthread_t;
extern "C" int __real___syscall_thread_create(struct __pthread_t** thread,void*(*entry)(void*),void* argument,
                                              void* stackAddress,std::size_t stackSize);
extern "C" int __wrap___syscall_thread_create(struct __pthread_t** thread,void*(*entry)(void*),void* argument,
                                              void* stackAddress,std::size_t stackSize) {
#ifdef __3DS__
    constexpr std::size_t workerStack=256*1024;
#else
    constexpr std::size_t workerStack=512*1024;
#endif
    if(!stackAddress&&stackSize<workerStack)stackSize=workerStack;
    // Each thread reports a crash to ffseraph.log (console_crash.h).
    struct Start {void*(*entry)(void*);void* argument;};
    auto* start=new(std::nothrow) Start{entry,argument};
    if(!start)return __real___syscall_thread_create(thread,entry,argument,stackAddress,stackSize);
    const int result=__real___syscall_thread_create(thread,[](void* value)->void*{
        const Start begin=*static_cast<Start*>(value);delete static_cast<Start*>(value);
        seraph::installConsoleCrashReportOnThread();
        return begin.entry(begin.argument);
    },start,stackAddress,stackSize);
    if(result)delete start;
    return result;
}
#endif
