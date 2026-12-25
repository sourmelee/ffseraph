// Threads for GCC's C++ library on the PS3 (gthr-ps3.h), on LV2 system calls.
//
// Locks are futexes: a word in the program says whether someone waits, and
// only then does a thread sleep. LV2 has no futex, so sleepers queue here by
// the word's address and each sleeps on one semaphore of its own.
#include "ps3_libc.h"
#include "gthr-ps3.h"
#include "ps3_threads.h"
#include <sys/sem.h>
#include <sys/systime.h>
#include <sys/thread.h>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <math.h>
#include <reent.h>
#include <ppu_intrinsics.h>

namespace {
constexpr std::uint64_t forever=0; // LV2's "no time limit", in microseconds
constexpr std::size_t workerStack=1024*1024;
// LV2 runs lower numbers first. The game's own thread has 1001.
constexpr int workerPriority=1002;

struct Sleeper {const void* address;sys_sem_t semaphore;Sleeper* next;};
struct Bucket {int busy;Sleeper* first;};
Bucket buckets[64];

// Held for a few instructions only.
struct Hold {
    Bucket& bucket;
    explicit Hold(const void* address):bucket(buckets[(reinterpret_cast<std::uintptr_t>(address)>>2)%64]) {
        while(__atomic_exchange_n(&bucket.busy,1,__ATOMIC_ACQUIRE))sysThreadYield();
    }
    ~Hold(){__atomic_store_n(&bucket.busy,0,__ATOMIC_RELEASE);}
};

__thread sys_sem_t ownSemaphore;
sys_sem_t threadSemaphore() {
    if(!ownSemaphore){
        sys_sem_attr_t attributes{};
        attributes.attr_protocol=SYS_SEM_ATTR_PROTOCOL;
        attributes.attr_pshared=SYS_SEM_ATTR_PSHARED;
        if(sysSemCreate(&ownSemaphore,&attributes,0,1)!=0)std::abort();
    }
    return ownSemaphore;
}

// Sleeps while *address is `expected`. False when the time ran out.
template<class T> bool sleepOn(T* address,T expected,std::uint64_t microseconds) {
    Sleeper self{address,threadSemaphore(),nullptr};
    {
        Hold hold(address);
        if(__atomic_load_n(address,__ATOMIC_RELAXED)!=expected)return true;
        Sleeper** end=&hold.bucket.first;
        while(*end)end=&(*end)->next;
        *end=&self;
    }
    if(sysSemWait(self.semaphore,microseconds)==0)return true;
    {
        Hold hold(address);
        for(Sleeper** at=&hold.bucket.first;*at;at=&(*at)->next)if(*at==&self){*at=self.next;return false;}
    }
    // Woken between the timeout and the look at the queue: take the wake-up.
    sysSemWait(self.semaphore,forever);
    return true;
}
template<class T> void wake(T* address,bool all) {
    sys_sem_t semaphores[16];
    for(;;){
        int count=0;
        {
            Hold hold(address);
            for(Sleeper** at=&hold.bucket.first;*at&&count<16;){
                if((*at)->address!=address){at=&(*at)->next;continue;}
                semaphores[count++]=(*at)->semaphore;
                *at=(*at)->next;
                if(!all)break;
            }
        }
        for(int i=0;i<count;++i)sysSemPost(semaphores[i],1);
        if(!all||count<16)return;
    }
}

// Microseconds until a time on the system clock; 0 when it has passed.
std::uint64_t remaining(const timespec* until) {
    u64 seconds=0,nanoseconds=0;
    sysGetCurrentTime(&seconds,&nanoseconds);
    const std::int64_t left=(std::int64_t(until->tv_sec)-std::int64_t(seconds))*1000000+
        (std::int64_t(until->tv_nsec)-std::int64_t(nanoseconds))/1000;
    return left>0?std::uint64_t(left):0;
}

constexpr unsigned keyLimit=32;
struct Key {int used;void(*destructor)(void*);};
Key keys[keyLimit];
__thread void* values[keyLimit];

void endThread() {
    // A destructor may set a value again, so look more than once.
    for(int round=0;round<4;++round){
        bool more=false;
        for(unsigned i=0;i<keyLimit;++i)if(void* value=values[i]){
            values[i]=nullptr;
            if(const auto destructor=__atomic_load_n(&keys[i].destructor,__ATOMIC_ACQUIRE)){more=true;destructor(value);}
        }
        if(!more)break;
    }
    if(ownSemaphore){sysSemDestroy(ownSemaphore);ownSemaphore=0;}
}
__thread _reent* libraryState;
struct Start {void*(*entry)(void*);void* argument;};
void run(void* value) {
    const Start start=*static_cast<Start*>(value);
    std::free(value);
    // newlib keeps errno and its number formatting buffers per thread here.
    // The three standard files stay the program's.
    _reent own;
    _REENT_INIT_PTR(&own);
    own._stdin=_GLOBAL_REENT->_stdin;own._stdout=_GLOBAL_REENT->_stdout;own._stderr=_GLOBAL_REENT->_stderr;
    own.__sdidinit=1;
    libraryState=&own;
    void* const result=start.entry(start.argument);
    endThread();
    libraryState=nullptr;
    own.__sdidinit=0;own.__cleanup=nullptr;
    _reclaim_reent(&own);
    sysThreadExit(reinterpret_cast<std::uintptr_t>(result));
}
int own(__gthread_recursive_mutex_t* mutex,__gthread_t self) {
    __atomic_store_n(&mutex->owner,self,__ATOMIC_RELAXED);mutex->depth=1;
    return 0;
}
}

extern "C" {
// The linker defines these three (thread_storage.ld).
extern const char seraphThreadStorage[],seraphThreadStorageFilled[],seraphThreadStorageSize[];
void sysThreadInitialzeTLS(u64 thread,u32 image,u32 filled,u32 size); // PSL1GHT's spelling

// PSL1GHT's start-up code leaves the first thread without its __thread
// variables, and later threads take theirs from this call too. First of all
// constructors: newlib asks for the thread's state from its first lock on.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wprio-ctor-dtor"
__attribute__((constructor(1))) static void prepareThreadStorage() {
    sys_ppu_thread_t self=0;
    sysThreadGetId(&self);
    sysThreadInitialzeTLS(self,u32(std::uintptr_t(seraphThreadStorage)),u32(std::uintptr_t(seraphThreadStorageFilled)),
        u32(std::uintptr_t(seraphThreadStorageSize)));
}
#pragma GCC diagnostic pop
// Sets up the standard files before threads share them. After PSL1GHT has given
// newlib its system calls (priorities 103 to 106), because the files have
// locks, and before the C++ streams (1001, see build_ps3_cxx_library.sh).
__attribute__((constructor(1000))) static void prepareStandardFiles(){std::fflush(stderr);}
// Replaces newlib's, which gives every thread the same state.
_reent* __getreent(void){return libraryState?libraryState:_impure_ptr;}

int ps3StartThread(unsigned long long* thread,void*(*entry)(void*),void* argument,size_t stack,int priority) {
    auto* start=static_cast<Start*>(std::malloc(sizeof(Start)));
    if(!start)return ENOMEM;
    *start={entry,argument};
    static char name[]="FFSeraph";
    sys_ppu_thread_t id=0;
    if(sysThreadCreate(&id,run,start,priority,stack,THREAD_JOINABLE,name)!=0){std::free(start);return EAGAIN;}
    *thread=id;
    return 0;
}
int __gthread_create(__gthread_t* thread,void*(*entry)(void*),void* argument) {
    return ps3StartThread(thread,entry,argument,workerStack,workerPriority);
}
int ps3JoinThread(unsigned long long thread,void** result){return __gthread_join(thread,result);}
int __gthread_join(__gthread_t thread,void** result) {
    u64 value=0;
    if(sysThreadJoin(thread,&value)!=0)return ESRCH;
    if(result)*result=reinterpret_cast<void*>(std::uintptr_t(value));
    return 0;
}
int __gthread_detach(__gthread_t thread){return sysThreadDetach(thread)==0?0:ESRCH;}
__gthread_t __gthread_self(void) {
    static __thread sys_ppu_thread_t self;
    if(!self)sysThreadGetId(&self);
    return self;
}
int __gthread_yield(void){sysThreadYield();return 0;}

int __gthread_once(__gthread_once_t* once,void(*function)(void)) {
    for(;;){
        int state=__atomic_load_n(&once->state,__ATOMIC_ACQUIRE); // 0 new, 1 running, 2 done
        if(state==2)return 0;
        if(state==0&&__atomic_compare_exchange_n(&once->state,&state,1,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
            try{function();}
            catch(...){ // std::call_once: the next caller tries again
                __atomic_store_n(&once->state,0,__ATOMIC_RELEASE);wake(&once->state,true);
                throw;
            }
            __atomic_store_n(&once->state,2,__ATOMIC_RELEASE);wake(&once->state,true);
            return 0;
        }
        sleepOn(&once->state,1,forever);
    }
}

int __gthread_key_create(__gthread_key_t* key,void(*destructor)(void*)) {
    for(unsigned i=0;i<keyLimit;++i)if(!__atomic_exchange_n(&keys[i].used,1,__ATOMIC_ACQ_REL)){
        __atomic_store_n(&keys[i].destructor,destructor,__ATOMIC_RELEASE);*key=i;
        return 0;
    }
    return EAGAIN;
}
int __gthread_key_delete(__gthread_key_t key) {
    if(key>=keyLimit)return EINVAL;
    __atomic_store_n(&keys[key].destructor,nullptr,__ATOMIC_RELEASE);
    __atomic_store_n(&keys[key].used,0,__ATOMIC_RELEASE);
    return 0;
}
void* __gthread_getspecific(__gthread_key_t key){return key<keyLimit?values[key]:nullptr;}
int __gthread_setspecific(__gthread_key_t key,const void* value) {
    if(key>=keyLimit)return EINVAL;
    values[key]=const_cast<void*>(value);
    return 0;
}

// 0 free, 1 held, 2 held and someone waits.
int __gthread_mutex_trylock(__gthread_mutex_t* mutex) {
    int expected=0;
    return __atomic_compare_exchange_n(&mutex->state,&expected,1,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)?0:EBUSY;
}
int __gthread_mutex_lock(__gthread_mutex_t* mutex) {
    if(__gthread_mutex_trylock(mutex)==0)return 0;
    while(__atomic_exchange_n(&mutex->state,2,__ATOMIC_ACQUIRE)!=0)sleepOn(&mutex->state,2,forever);
    return 0;
}
int __gthread_mutex_timedlock(__gthread_mutex_t* mutex,const __gthread_time_t* until) {
    if(__gthread_mutex_trylock(mutex)==0)return 0;
    while(__atomic_exchange_n(&mutex->state,2,__ATOMIC_ACQUIRE)!=0){
        const auto left=remaining(until);
        if(!left)return ETIMEDOUT;
        sleepOn(&mutex->state,2,left);
    }
    return 0;
}
int __gthread_mutex_unlock(__gthread_mutex_t* mutex) {
    if(__atomic_exchange_n(&mutex->state,0,__ATOMIC_RELEASE)==2)wake(&mutex->state,false);
    return 0;
}

int __gthread_recursive_mutex_trylock(__gthread_recursive_mutex_t* mutex) {
    const auto self=__gthread_self();
    if(__atomic_load_n(&mutex->owner,__ATOMIC_RELAXED)==self){++mutex->depth;return 0;}
    const int error=__gthread_mutex_trylock(&mutex->mutex);
    return error?error:own(mutex,self);
}
int __gthread_recursive_mutex_lock(__gthread_recursive_mutex_t* mutex) {
    const auto self=__gthread_self();
    if(__atomic_load_n(&mutex->owner,__ATOMIC_RELAXED)==self){++mutex->depth;return 0;}
    __gthread_mutex_lock(&mutex->mutex);
    return own(mutex,self);
}
int __gthread_recursive_mutex_timedlock(__gthread_recursive_mutex_t* mutex,const __gthread_time_t* until) {
    const auto self=__gthread_self();
    if(__atomic_load_n(&mutex->owner,__ATOMIC_RELAXED)==self){++mutex->depth;return 0;}
    const int error=__gthread_mutex_timedlock(&mutex->mutex,until);
    return error?error:own(mutex,self);
}
int __gthread_recursive_mutex_unlock(__gthread_recursive_mutex_t* mutex) {
    if(--mutex->depth)return 0;
    __atomic_store_n(&mutex->owner,0,__ATOMIC_RELAXED);
    return __gthread_mutex_unlock(&mutex->mutex);
}

// The sequence number changes with every signal: a signal between the unlock
// and the sleep is seen as a changed number.
int __gthread_cond_wait(__gthread_cond_t* cond,__gthread_mutex_t* mutex) {
    const auto sequence=__atomic_load_n(&cond->sequence,__ATOMIC_ACQUIRE);
    __gthread_mutex_unlock(mutex);
    sleepOn(&cond->sequence,sequence,forever);
    return __gthread_mutex_lock(mutex);
}
int __gthread_cond_timedwait(__gthread_cond_t* cond,__gthread_mutex_t* mutex,const __gthread_time_t* until) {
    const auto sequence=__atomic_load_n(&cond->sequence,__ATOMIC_ACQUIRE);
    const auto left=remaining(until);
    if(!left)return ETIMEDOUT;
    __gthread_mutex_unlock(mutex);
    const bool woken=sleepOn(&cond->sequence,sequence,left);
    __gthread_mutex_lock(mutex);
    return woken?0:ETIMEDOUT;
}
int __gthread_cond_wait_recursive(__gthread_cond_t* cond,__gthread_recursive_mutex_t* mutex) {
    const int depth=mutex->depth;
    __atomic_store_n(&mutex->owner,0,__ATOMIC_RELAXED);
    __gthread_cond_wait(cond,&mutex->mutex);
    __atomic_store_n(&mutex->owner,__gthread_self(),__ATOMIC_RELAXED);mutex->depth=depth;
    return 0;
}
int __gthread_cond_signal(__gthread_cond_t* cond) {
    __atomic_fetch_add(&cond->sequence,1,__ATOMIC_RELEASE);wake(&cond->sequence,false);
    return 0;
}
int __gthread_cond_broadcast(__gthread_cond_t* cond) {
    __atomic_fetch_add(&cond->sequence,1,__ATOMIC_RELEASE);wake(&cond->sequence,true);
    return 0;
}

// newlib 1.20 declares these for the PS3 but has none of them.
int clock_gettime(clockid_t clock,struct timespec* time) {
    if(clock==CLOCK_REALTIME){
        u64 seconds=0,nanoseconds=0;
        sysGetCurrentTime(&seconds,&nanoseconds);
        time->tv_sec=time_t(seconds);time->tv_nsec=long(nanoseconds);
        return 0;
    }
    // The processor's time base (79.8 MHz) starts with the console.
    static u64 frequency;
    if(!frequency)frequency=sysGetTimebaseFrequency();
    const u64 ticks=__mftb();
    time->tv_sec=time_t(ticks/frequency);
    time->tv_nsec=long(ticks%frequency*1000000000/frequency);
    return 0;
}
int nanosleep(const struct timespec* wanted,struct timespec* left) {
    u64 microseconds=u64(wanted->tv_sec)*1000000+u64(wanted->tv_nsec+999)/1000;
    while(microseconds){
        const u32 part=microseconds>1000000000?1000000000:u32(microseconds);
        sysUsleep(part);microseconds-=part;
    }
    if(left)left->tv_sec=left->tv_nsec=0;
    return 0;
}
int sched_yield(void){sysThreadYield();return 0;}
long pathconf(const char*,int){return 1024;} // only the longest path is asked for
long double log2l(long double value){return logl(value)/0.693147180559945309417232121458176568L;}
long double logbl(long double value){return logb(double(value));}
double nexttoward(double from,long double to){return nextafter(from,double(to));}
float nexttowardf(float from,long double to){return nextafterf(from,float(to));}
long double nexttowardl(long double from,long double to){return nextafter(double(from),double(to));}
long double wcstold(const wchar_t* text,wchar_t** end){return wcstod(text,end);}
}
