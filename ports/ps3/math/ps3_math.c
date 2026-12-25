/* The toolchain's newlib was built with its "mathfp" functions. Their sine is
 * wrong from the 14th digit on, which is enough to move a turned picture off its
 * whole pixel. These replace them with SDL's copy of fdlibm, the functions that
 * the other consoles' newlib has. They stay in one file: the first one that the
 * linker needs brings in all of them, so none is left to newlib. */

double SDL_uclibc_atan(double x);
double SDL_uclibc_atan2(double y, double x);
double SDL_uclibc_cos(double x);
double SDL_uclibc_exp(double x);
double SDL_uclibc_fmod(double x, double y);
double SDL_uclibc_log(double x);
double SDL_uclibc_log10(double x);
double SDL_uclibc_pow(double x, double y);
double SDL_uclibc_sin(double x);
double SDL_uclibc_tan(double x);

#define ONE(name) \
    double name(double x) { return SDL_uclibc_##name(x); } \
    float name##f(float x) { return (float)SDL_uclibc_##name(x); }
#define TWO(name) \
    double name(double x, double y) { return SDL_uclibc_##name(x, y); } \
    float name##f(float x, float y) { return (float)SDL_uclibc_##name(x, y); }

ONE(atan)
ONE(cos)
ONE(exp)
ONE(log)
ONE(log10)
ONE(sin)
ONE(tan)
TWO(atan2)
TWO(fmod)
TWO(pow)

/* The Cell has an instruction for these. */
double sqrt(double x)
{
    double result;
    __asm__("fsqrt %0,%1" : "=d"(result) : "d"(x));
    return result;
}

float sqrtf(float x)
{
    float result;
    __asm__("fsqrts %0,%1" : "=f"(result) : "f"(x));
    return result;
}
