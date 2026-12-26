/* gles_rt.c can draw on a thread of its own; with one processor that gains nothing, so it is never started on the Amiga
 * (main_android.c, s_rt_want) and these stand-ins only have to compile. */
#ifndef OSK_AMIGA_PTHREAD_H
#define OSK_AMIGA_PTHREAD_H
typedef int pthread_t, pthread_attr_t, pthread_mutex_t, pthread_cond_t;
#define PTHREAD_MUTEX_INITIALIZER 0
#define PTHREAD_COND_INITIALIZER 0
#define pthread_self() 0
#define pthread_equal(a, b) ((a) == (b))
#define pthread_mutex_lock(m) ((void)(m))
#define pthread_mutex_unlock(m) ((void)(m))
#define pthread_cond_wait(c, m) ((void)(c), (void)(m))
#define pthread_cond_signal(c) ((void)(c))
#define pthread_cond_broadcast(c) ((void)(c))
#define pthread_attr_init(a) ((void)(a))
#define pthread_attr_setstacksize(a, n) ((void)(a), (void)(n))
#define pthread_create(t, a, f, x) ((void)(t), (void)(a), (void)(f), (void)(x), -1)
#endif
