/* The thread interface of GCC's C++ library (gthr) for the PS3 with PSL1GHT.
   ps3toolchain builds GCC without threads. tools/fetch_console_sdk.sh builds
   the C++ library again with this header, which gives std::thread, mutexes,
   condition variables, std::async and thread-safe exceptions.

   Mutexes and condition variables are plain words that start at zero, so they
   need no set-up, no clean-up and no system object of their own. A thread
   enters the system only to sleep; see gthr_ps3.cpp. */
#ifndef FFSERAPH_GTHR_PS3_H
#define FFSERAPH_GTHR_PS3_H

#define __GTHREADS 1
#define __GTHREADS_CXX0X 1
#define __GTHREAD_HAS_COND 1

#include <sys/types.h>
#include <time.h>

typedef unsigned long long __gthread_t;
typedef unsigned __gthread_key_t;
typedef struct {int state;} __gthread_once_t;
typedef struct {int state;} __gthread_mutex_t;
typedef struct {__gthread_mutex_t mutex;int depth;__gthread_t owner;} __gthread_recursive_mutex_t;
typedef struct {unsigned sequence;} __gthread_cond_t;
typedef struct timespec __gthread_time_t;

#define __GTHREAD_ONCE_INIT {0}
#define __GTHREAD_MUTEX_INIT {0}
#define __GTHREAD_RECURSIVE_MUTEX_INIT {{0},0,0}
#define __GTHREAD_COND_INIT {0}
#define __GTHREAD_TIME_INIT {0,0}
#define _GTHREAD_USE_MUTEX_TIMEDLOCK 1

#ifdef __cplusplus
extern "C" {
#endif
int __gthread_create(__gthread_t* thread,void*(*entry)(void*),void* argument);
int __gthread_join(__gthread_t thread,void** result);
int __gthread_detach(__gthread_t thread);
__gthread_t __gthread_self(void);
int __gthread_yield(void);
int __gthread_once(__gthread_once_t* once,void(*function)(void));
int __gthread_key_create(__gthread_key_t* key,void(*destructor)(void*));
int __gthread_key_delete(__gthread_key_t key);
void* __gthread_getspecific(__gthread_key_t key);
int __gthread_setspecific(__gthread_key_t key,const void* value);
int __gthread_mutex_lock(__gthread_mutex_t* mutex);
int __gthread_mutex_trylock(__gthread_mutex_t* mutex);
int __gthread_mutex_timedlock(__gthread_mutex_t* mutex,const __gthread_time_t* until);
int __gthread_mutex_unlock(__gthread_mutex_t* mutex);
int __gthread_recursive_mutex_lock(__gthread_recursive_mutex_t* mutex);
int __gthread_recursive_mutex_trylock(__gthread_recursive_mutex_t* mutex);
int __gthread_recursive_mutex_timedlock(__gthread_recursive_mutex_t* mutex,const __gthread_time_t* until);
int __gthread_recursive_mutex_unlock(__gthread_recursive_mutex_t* mutex);
int __gthread_cond_wait(__gthread_cond_t* cond,__gthread_mutex_t* mutex);
int __gthread_cond_timedwait(__gthread_cond_t* cond,__gthread_mutex_t* mutex,const __gthread_time_t* until);
int __gthread_cond_wait_recursive(__gthread_cond_t* cond,__gthread_recursive_mutex_t* mutex);
int __gthread_cond_signal(__gthread_cond_t* cond);
int __gthread_cond_broadcast(__gthread_cond_t* cond);
#ifdef __cplusplus
}
#endif

static inline int __gthread_active_p(void){return 1;}
static inline int __gthread_equal(__gthread_t a,__gthread_t b){return a==b;}
static inline int __gthread_mutex_destroy(__gthread_mutex_t* mutex){(void)mutex;return 0;}
static inline int __gthread_recursive_mutex_destroy(__gthread_recursive_mutex_t* mutex){(void)mutex;return 0;}
static inline int __gthread_cond_destroy(__gthread_cond_t* cond){(void)cond;return 0;}
#endif
