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
#endif
