/*
  SDL 2.32 threads for the PS3, for the PSL1GHT SDK.

  One layer over the thread functions that FFSeraph gives GCC's C++ library
  (ports/ps3/threads), so that both sides share locks, stacks and clocks.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_THREAD_PS3

#include "SDL_thread.h"
#include "SDL_timer.h"
#include "../SDL_systhread.h"

#include <errno.h>
#include <sys/thread.h>

/* gthr-ps3.h without its libgcc names */
#include "gthr-ps3.h"

struct SDL_mutex
{
    __gthread_recursive_mutex_t lock;
};

struct SDL_cond
{
    __gthread_cond_t signal;
};

SDL_mutex *SDL_CreateMutex(void)
{
    SDL_mutex *mutex = (SDL_mutex *)SDL_calloc(1, sizeof(*mutex));
    if (!mutex) {
        SDL_OutOfMemory();
    }
    return mutex;
}

void SDL_DestroyMutex(SDL_mutex *mutex)
{
    SDL_free(mutex);
}

int SDL_LockMutex(SDL_mutex *mutex) SDL_NO_THREAD_SAFETY_ANALYSIS
{
    return mutex ? __gthread_recursive_mutex_lock(&mutex->lock) : 0;
}

int SDL_TryLockMutex(SDL_mutex *mutex)
{
    return mutex && __gthread_recursive_mutex_trylock(&mutex->lock) != 0 ? SDL_MUTEX_TIMEDOUT : 0;
}

int SDL_UnlockMutex(SDL_mutex *mutex) SDL_NO_THREAD_SAFETY_ANALYSIS
{
    return mutex ? __gthread_recursive_mutex_unlock(&mutex->lock) : 0;
}

SDL_cond *SDL_CreateCond(void)
{
    SDL_cond *cond = (SDL_cond *)SDL_calloc(1, sizeof(*cond));
    if (!cond) {
        SDL_OutOfMemory();
    }
    return cond;
}

void SDL_DestroyCond(SDL_cond *cond)
{
    SDL_free(cond);
}

int SDL_CondSignal(SDL_cond *cond)
{
    return cond ? __gthread_cond_signal(&cond->signal) : SDL_InvalidParamError("cond");
}

int SDL_CondBroadcast(SDL_cond *cond)
{
    return cond ? __gthread_cond_broadcast(&cond->signal) : SDL_InvalidParamError("cond");
}

int SDL_CondWait(SDL_cond *cond, SDL_mutex *mutex)
{
    return cond && mutex ? __gthread_cond_wait_recursive(&cond->signal, &mutex->lock) : SDL_InvalidParamError("cond");
}

int SDL_CondWaitTimeout(SDL_cond *cond, SDL_mutex *mutex, Uint32 ms)
{
    struct timespec until;
    int depth, result;

    if (!cond || !mutex) {
        return SDL_InvalidParamError("cond");
    }
    if (ms == SDL_MUTEX_MAXWAIT) {
        return SDL_CondWait(cond, mutex);
    }
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_sec += ms / 1000;
    until.tv_nsec += (long)(ms % 1000) * 1000000;
    if (until.tv_nsec >= 1000000000) {
        until.tv_nsec -= 1000000000;
        ++until.tv_sec;
    }
    depth = mutex->lock.depth;
    mutex->lock.owner = 0;
    result = __gthread_cond_timedwait(&cond->signal, &mutex->lock.mutex, &until);
    mutex->lock.owner = __gthread_self();
    mutex->lock.depth = depth;
    return result == ETIMEDOUT ? SDL_MUTEX_TIMEDOUT : 0;
}

static void *RunThread(void *thread)
{
    SDL_RunThread((SDL_Thread *)thread);
    return NULL;
}

int SDL_SYS_CreateThread(SDL_Thread *thread)
{
    if (__gthread_create(&thread->handle, RunThread, thread) != 0) {
        return SDL_SetError("Not enough resources to create thread");
    }
    return 0;
}

void SDL_SYS_SetupThread(const char *name)
{
}

SDL_threadID SDL_ThreadID(void)
{
    return (SDL_threadID)__gthread_self();
}

int SDL_SYS_SetThreadPriority(SDL_ThreadPriority priority)
{
    /* The game runs at 1001 and its workers at 1002. Lower numbers go first,
     * and a thread that waits lets the later ones run. */
    static const s32 levels[] = { 1200, 1002, 900, 500 };
    if (sysThreadSetPriority(__gthread_self(), levels[SDL_clamp((int)priority, 0, 3)]) != 0) {
        return SDL_SetError("sysThreadSetPriority failed");
    }
    return 0;
}

void SDL_SYS_WaitThread(SDL_Thread *thread)
{
    __gthread_join(thread->handle, NULL);
}

void SDL_SYS_DetachThread(SDL_Thread *thread)
{
    __gthread_detach(thread->handle);
}

#endif /* SDL_THREAD_PS3 */
