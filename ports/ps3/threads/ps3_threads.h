/* Threads with a chosen stack and priority, for code outside of the C++
   library. Lower priority numbers go first; the game has 1001. */
#ifndef FFSERAPH_PS3_THREADS_H
#define FFSERAPH_PS3_THREADS_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
int ps3StartThread(unsigned long long* thread,void*(*entry)(void*),void* argument,size_t stack,int priority);
int ps3JoinThread(unsigned long long thread,void** result);
#ifdef __cplusplus
}
#endif
#endif
