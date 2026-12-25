// Process limits and C library fixes for the PS4 and PS Vita players. Both
// systems start threads with much smaller stacks than a desktop. The battle,
// save and recovery paths keep state images of up to about 90 KiB in one frame
// (up to 160 KiB on x86-64), so the defaults overflow before the first field.
#if defined(__vita__)
extern "C" {
unsigned int sceUserMainThreadStackSize=2*1024*1024;
// Read by newlib's sbrk and by pthread_create without attributes.
unsigned int _newlib_heap_size_user=224*1024*1024;
unsigned int _pthread_stack_default_user=512*1024;
}
#elif defined(__PS3__)
// The first thread only starts the game's own (console_runtime.h).
#include <sys/process.h>
SYS_PROCESS_PARAM(1001,0x100000);
#elif defined(__PS4__)
#include <orbis/libkernel.h>
#include <pthread.h>
#include <cerrno>
#include <cstdint>
#include <ctime>

namespace {
constexpr std::size_t workerStack=1024*1024;
struct Attributes {
    OrbisPthreadAttr value{};
    const int error;
    Attributes():error(scePthreadAttrInit(&value)){}
    ~Attributes(){if(!error)scePthreadAttrDestroy(&value);}
};
// The kernel reports errno values in the low byte of its own codes.
int posix(int result){return result?result&0xff:0;}
}
// Replaces libkernel's import for this executable, so std::thread and SDL
// threads all get a stack that fits.
extern "C" int pthread_create(pthread_t* thread,const pthread_attr_t* attributes,void*(*entry)(void*),void* argument) {
    if(attributes){
        std::size_t size=0;
        if(scePthreadAttrGetstacksize(attributes,&size)==0&&size>=workerStack)
            return posix(scePthreadCreate(thread,attributes,entry,argument,"FFSeraph"));
    }
    Attributes larger;
    if(larger.error)return EAGAIN;
    if(attributes){
        int detached=0;
        if(scePthreadAttrGetdetachstate(attributes,&detached)==0)scePthreadAttrSetdetachstate(&larger.value,detached);
    }
    if(scePthreadAttrSetstacksize(&larger.value,workerStack)!=0)return EAGAIN;
    return posix(scePthreadCreate(thread,&larger.value,entry,argument,"FFSeraph"));
}

// OpenOrbis 0.5.4 pairs musl headers with the console's FreeBSD-derived
// libkernel. The two definitions below differ between them. libc++ and SDL are
// compiled against the headers, so the executable supplies matching functions.

// musl numbers CLOCK_MONOTONIC 1. libkernel reads 1 as the process's CPU time,
// which stops while the game sleeps between frames.
extern "C" int clock_gettime(clockid_t clock,timespec* time) {
    constexpr int kernelRealtime=0,kernelCpuTime=1,kernelMonotonic=4;
    int id=kernelMonotonic;
    if(clock==CLOCK_REALTIME||clock==CLOCK_REALTIME_COARSE)id=kernelRealtime;
    else if(clock==CLOCK_PROCESS_CPUTIME_ID)id=kernelCpuTime;
    const auto kernelClock=reinterpret_cast<int(*)(int,timespec*)>(sceKernelClockGettime);
    const int error=posix(kernelClock(id,time));
    if(error)errno=error;
    return error?-1:0;
}

// musl's mutex attribute is a 4-byte value. libkernel stores an 8-byte pointer
// in it and overwrites the caller's next variable. Keep only the type in the
// caller's storage and build the kernel attribute when the mutex is created.
namespace {
static_assert(sizeof(pthread_mutexattr_t)==sizeof(std::uint32_t));
std::uint32_t& mutexType(pthread_mutexattr_t* attributes){return *reinterpret_cast<std::uint32_t*>(attributes);}
}
extern "C" int pthread_mutexattr_init(pthread_mutexattr_t* attributes) {
    mutexType(attributes)=PTHREAD_MUTEX_DEFAULT;
    return 0;
}
extern "C" int pthread_mutexattr_settype(pthread_mutexattr_t* attributes,int type) {
    mutexType(attributes)=std::uint32_t(type);
    return 0;
}
extern "C" int pthread_mutexattr_destroy(pthread_mutexattr_t*) {return 0;}
extern "C" int pthread_mutex_init(pthread_mutex_t* __restrict mutex,const pthread_mutexattr_t* __restrict attributes) {
    if(!attributes)return posix(scePthreadMutexInit(mutex,nullptr,nullptr));
    void* storage=nullptr;
    auto* kernelAttributes=reinterpret_cast<OrbisPthreadMutexattr*>(&storage);
    int result=scePthreadMutexattrInit(kernelAttributes);
    if(result)return posix(result);
    result=scePthreadMutexattrSettype(kernelAttributes,int(mutexType(const_cast<pthread_mutexattr_t*>(attributes))));
    if(!result)result=scePthreadMutexInit(mutex,kernelAttributes,nullptr);
    scePthreadMutexattrDestroy(kernelAttributes);
    return posix(result);
}
#endif
