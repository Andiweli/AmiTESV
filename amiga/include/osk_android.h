/* Force-included in every engine file on AmigaOS (takes the place of the Android header of the same name):
 * the engine's "ux0:data/opensk/..." paths, a heap that several processes may use, and calls clib2 lacks. */
#ifndef OSK_ANDROID_H
#define OSK_ANDROID_H
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#ifdef __cplusplus
extern "C" {
#endif
void *osk_am_malloc(size_t n);
void *osk_am_calloc(size_t n, size_t m);
void *osk_am_realloc(void *p, size_t n);
void *osk_am_memalign(size_t align, size_t n);
void osk_am_free(void *p);
char *osk_am_strdup(const char *s);
int osk_am_posix_memalign(void **out, size_t align, size_t size);
void *osk_am_aligned_alloc(size_t align, size_t size);
const char *osk_path_map(const char *path, int write, char *buf, size_t cap);
FILE *osk_android_fopen(const char *path, const char *mode);
int osk_android_remove(const char *path);
void osk_android_exit(int code);
char *osk_am_getenv(const char *name);
void osk_am_drive_frame(void); /* once a picture: what the drives did since the last one is kept for osk_am_drive_says */
void osk_am_drive_says(char *out, unsigned long cap);
int osk_am_setenv(const char *name, const char *value, int over);
void osk_am_abort(void) __attribute__((noreturn));
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#endif
int osk_am_clock(int which, struct timespec *t);
int osk_am_sleep(const struct timespec *t, struct timespec *left);
static inline size_t osk_strnlen(const char *s, size_t n) { size_t i = 0; while (i < n && s[i]) i++; return i; }
/* rounding with the FPU's own instruction: the C library takes float numbers apart by hand */
static inline float osk_truncf(float a) { __asm("fintrz.x %0" : "+f"(a)); return a; }
static inline float osk_floorf(float a) { const float t = osk_truncf(a); return t > a ? t - 1.f : t; }
static inline float osk_ceilf(float a) { const float t = osk_truncf(a); return t < a ? t + 1.f : t; }
/* The same for the rest of what a frame is full of: clib2 calls its double versions, or works in integers as for a 68k without FPU.
 * Emu68 has each of these instructions in one ARM instruction or its own C library; a call of ours costs more than that. */
#define OSK_FPU1(name, insn) static inline float name(float a) { __asm(insn " %1,%0" : "=f"(a) : "f"(a)); return a; }
OSK_FPU1(osk_sinf, "fsin.x")
OSK_FPU1(osk_cosf, "fcos.x")
OSK_FPU1(osk_tanf, "ftan.x")
OSK_FPU1(osk_atanf, "fatan.x")
OSK_FPU1(osk_asinf, "fasin.x")
OSK_FPU1(osk_acosf, "facos.x")
OSK_FPU1(osk_expf, "fetox.x")
OSK_FPU1(osk_exp2f, "ftwotox.x")
OSK_FPU1(osk_logf, "flogn.x")
#undef OSK_FPU1
static inline void osk_sincosf(float a, float *s, float *c) { *s = osk_sinf(a), *c = osk_cosf(a); }
static inline long osk_lrintf(float a) { long i; __asm("fmove.l %1,%0" : "=d"(i) : "f"(a)); return i; }
static inline float osk_roundf(float a) { const float t = osk_truncf(a), d = a - t; return d >= .5f ? t + 1.f : d <= -.5f ? t - 1.f : t; }
static inline float osk_fminf(float a, float b) { return a < b || b != b ? a : b; }
static inline float osk_fmaxf(float a, float b) { return a > b || b != b ? a : b; }
static inline float osk_hypotf(float a, float b) { return (float)__builtin_sqrt((double)a * a + (double)b * b); }
static inline float osk_atan2f(float y, float x) {
    if (x > 0.f) return osk_atanf(y / x);
    if (x < 0.f) return osk_atanf(y / x) + (__builtin_signbit(y) ? -3.14159265358979f : 3.14159265358979f);
    return y > 0.f ? 1.57079632679490f : y < 0.f ? -1.57079632679490f : __builtin_signbit(x) ? __builtin_copysignf(3.14159265358979f, y) : y;
}
float osk_am_powf_odd(float a, float b); /* the C library's own, for what is no power of a positive number */
static inline float osk_powf(float a, float b) {
    double t = a;
    if (!(a > 0.f && a < 3e38f && b > -1e30f && b < 1e30f)) return osk_am_powf_odd(a, b);
    __asm("flogn.x %0\n\tfmul.s %1,%0\n\tfetox.x %0" : "+f"(t) : "dmF"(b));
    return (float)t;
}
float osk_am_fmodf_odd(float a, float b);
static inline float osk_fmodf(float a, float b) { /* exact while the quotient fits a double's 53 bits beside the divisor's 24 */
    const double q = (double)a / b;
    double t = q;
    if (!(q < 2e8 && q > -2e8)) return osk_am_fmodf_odd(a, b);
    __asm("fintrz.x %0" : "+f"(t));
    return (float)(a - t * b);
}
#ifdef __cplusplus
}
#endif
#define fopen(p, m) osk_android_fopen(p, m)
#define malloc osk_am_malloc
#define calloc osk_am_calloc
#define realloc osk_am_realloc
#define memalign osk_am_memalign
#define posix_memalign osk_am_posix_memalign
#define aligned_alloc osk_am_aligned_alloc
#define free osk_am_free
#define strdup osk_am_strdup
#define strnlen osk_strnlen
#define getenv osk_am_getenv
#define setenv osk_am_setenv
#define abort osk_am_abort
#define clock_gettime osk_am_clock
#define nanosleep osk_am_sleep
#define floorf osk_floorf
#define ceilf osk_ceilf
#define truncf osk_truncf
#define sinf osk_sinf
#define cosf osk_cosf
#define tanf osk_tanf
#define atanf osk_atanf
#define asinf osk_asinf
#define acosf osk_acosf
#define expf osk_expf
#define exp2f osk_exp2f
#define logf osk_logf
#define sincosf osk_sincosf
#define lrintf osk_lrintf
#define roundf osk_roundf
#define fminf osk_fminf
#define fmaxf osk_fmaxf
#define hypotf osk_hypotf
#define atan2f osk_atan2f
#define powf osk_powf
#define fmodf osk_fmodf
#endif
