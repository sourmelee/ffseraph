/* What newlib 1.20 leaves out on the PS3. Included before everything else in
   the C++ library, SDL and FFSeraph; the bodies are in gthr_ps3.cpp. */
#ifndef FFSERAPH_PS3_LIBC_H
#define FFSERAPH_PS3_LIBC_H
#ifndef __ASSEMBLER__
#include <sys/types.h>
#include <time.h>
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC ((clockid_t)4)
#endif
#ifdef __cplusplus
#include <wchar.h>
typedef double double_t;
typedef float float_t;
extern "C" {
long double wcstold(const wchar_t* text,wchar_t** end);
long double log2l(long double value);
long double logbl(long double value);
double nexttoward(double from,long double to);
float nexttowardf(float from,long double to);
long double nexttowardl(long double from,long double to);
#endif
int clock_gettime(clockid_t clock,struct timespec* time);
int nanosleep(const struct timespec* wanted,struct timespec* left);
#ifdef __cplusplus
}
#endif
#endif
#endif
