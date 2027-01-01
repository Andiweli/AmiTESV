/* AmigaOS under the engine: threads (processes), locks, clock, heap, files and what happens when the program falls over.
 * Takes the place of engine/platform/host, engine/core/host and engine/save/host. */
#undef fopen /* the C library's own */
#undef powf
#undef fmodf
#include "amiga.h"
#include "audio/device.h"
#include "core/log.h"
#include "core/mem.h"
#include "core/os.h"
#include "platform/file.h"
#include "platform/platform.h"
#include "platform/thread.h"
#include "platform/vmem_os.h"
#include "save/save.h"

#include <devices/timer.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <proto/icon.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <intuition/intuition.h>
#include <proto/intuition.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdatomic.h>

static void NewList(struct List *l) {
    l->lh_Head = (struct Node *)&l->lh_Tail;
    l->lh_Tail = NULL;
    l->lh_TailPred = (struct Node *)&l->lh_Head;
}
float osk_am_powf_odd(float a, float b) { return powf(a, b); }
float osk_am_fmodf_odd(float a, float b) { return fmodf(a, b); }

static struct Task *s_main;
static APTR s_window;
static volatile int s_quit; /* every other thread ends at its next wait */
static struct SignalSemaphore s_create, s_libc;
static char s_home[256];

/* ------------------------------------------------------------------ clock */
static struct timerequest s_treq;
static struct Library *s_timer;
static u32 s_mul; /* microseconds per tick, 12.20 fixed point */
static u64 s_t0;
static ULONG read_eclock(struct EClockVal *v) { /* through its vector: the inline header wants a global TimerBase */
    register struct Library *a6 __asm("a6") = s_timer;
    register struct EClockVal *a0 __asm("a0") = v;
    register ULONG d0 __asm("d0");
    __asm volatile("jsr a6@(-60:W)" : "=r"(d0), "+r"(a0) : "r"(a6) : "d1", "a1", "cc", "memory");
    return d0;
}
/* only the low word is used: the high word is counted here (AROS now and then hands out a wrong one). It wraps every 100 minutes.
 * On a PiStorm the Pi's own counter of microseconds takes its place (wraps every 71 minutes): the E clock is in the Amiga's CIAs,
 * 25 us a reading across the bus, and the game looks at the time some hundred times a frame. */
#define PI_CLOCK __builtin_bswap32(*(volatile u32 *)0xF2003004u)
static u32 s_last, s_wraps;
static int s_pi;
u64 osk_os_time_us(void) {
    struct EClockVal e;
    if (!s_timer) return 0;
    Forbid();
    if (s_pi) e.ev_lo = PI_CLOCK;
    else read_eclock(&e);
    const u32 step = (u32)e.ev_lo - s_last;
    if (step < 0x80000000u) { /* never backwards */
        if ((u32)e.ev_lo < s_last) s_wraps++;
        s_last = e.ev_lo;
    }
    const u64 now = (u64)s_wraps << 32 | s_last;
    Permit();
    return s_pi ? now - s_t0 : ((now - s_t0) * s_mul) >> 20;
}
s64 am_event_clock(void) { /* add it to the time of an input event: the time as osk_os_time_us tells it */
    struct timeval v = {0, 0};
    if (!s_timer) return 0;
    {
        register struct Library *a6 __asm("a6") = s_timer;
        register struct timeval *a0 __asm("a0") = &v;
        __asm volatile("jsr a6@(-66:W)" : "+r"(a0) : "r"(a6) : "d0", "d1", "a1", "cc", "memory"); /* GetSysTime */
    }
    return (s64)osk_os_time_us() - (s64)((u64)v.tv_secs * 1000000u + v.tv_micro);
}
/* The Pi's counter is only believed when it goes as fast as the E clock of `hz` ticks a second. */
static void pi_clock(u32 hz) {
    struct EClockVal a, b;
    if (!am_setting("piclock", 1) || !OpenResource((CONST_STRPTR)"devicetree.resource")) return; /* no Emu68: nothing may be at that address */
    Forbid();
    read_eclock(&a);
    const u32 p = PI_CLOCK;
    do read_eclock(&b); while ((u32)b.ev_lo - (u32)a.ev_lo < hz / 200u);
    const u32 us = PI_CLOCK - p, e = (u32)(((u64)((u32)b.ev_lo - (u32)a.ev_lo) * s_mul) >> 20);
    if (us + 200u > e && us < e + 200u) s_pi = 1, s_wraps = 0, s_t0 = s_last = PI_CLOCK;
    Permit();
}
int am_pi_clock(void) { return s_pi; }
int osk_am_clock(int which, struct timespec *t) {
    (void)which;
    const u64 us = osk_os_time_us();
    t->tv_sec = (time_t)(us / 1000000u);
    t->tv_nsec = (long)(us % 1000000u) * 1000;
    return 0;
}

/* ------------------------------------------------------------------ heap
 * Several processes allocate, exec's own lists get slow with many small pieces and clib2's heap belongs to one task.
 * Up to 32 KB: free lists of four sizes per power of two, filled from 1 MB chunks. Above: exec. */
typedef struct MemHead { u32 size, magic; } MemHead; /* right before every pointer handed out */
#define MAGIC_SMALL 0x4F534B00u /* | class */
#define MAGIC_BIG 0x4F534C42u
#define MAGIC_ALIGNED 0x4F534C41u /* size = bytes back to the real pointer */
#define CHUNK (1u << 20)
#define CLASSES 45 /* class_of(32768) is 44 */
typedef struct BigBlock { struct BigBlock *next, *prev; u32 bytes, pad; MemHead h; } BigBlock;
static void *s_free[CLASSES];
static u8 *s_chunk;
static u32 s_chunk_left;
static BigBlock *s_big;
static struct { void *p[1024]; u32 n; } s_chunks;
static u32 s_mem_used;

u32 osk_am_free_mb(void) { return AvailMem(MEMF_FAST) >> 20; }
u32 osk_am_largest_mb(void) { return AvailMem(MEMF_FAST | MEMF_LARGEST) >> 20; } /* (this one walks through all the free pieces) */
static u32 class_of(u32 n, u32 *size) { /* 16 .. 32768 */
    if (n <= 16) { *size = 16; return 0; }
    const u32 b = 31u - (u32)__builtin_clz(n - 1), q = 1u << (b - 2), k = (n - 1 - (1u << b)) / q; /* 2^b < n <= 2^(b+1) */
    *size = (1u << b) + (k + 1) * q;
    return (b - 4) * 4 + k + 1;
}
#ifdef OSK_AMIGA_DIRTY /* test builds: memory as a machine leaves it that has been running for a while */
static void *plain_malloc(size_t n);
void *osk_am_malloc(size_t n) {
    static u32 x = 0x1234567u;
    u32 *p = (u32 *)plain_malloc(n);
    for (size_t i = 0; p && i < n / 4; i++) x ^= x << 13, x ^= x >> 17, x ^= x << 5, p[i] = i & 3 ? x : 0x08000000u | (x & 0x7FFFFFu);
    return p;
}
static void *plain_malloc(size_t n) {
#else
void *osk_am_malloc(size_t n) {
#endif
    MemHead *h = NULL;
    if (n > 0x7FFFFF00u) return NULL;
    if (n <= 32768u - sizeof *h) {
        u32 size;
        const u32 c = class_of((u32)n + sizeof *h, &size);
        Forbid();
        if (s_free[c]) {
            h = (MemHead *)s_free[c] - 1;
            s_free[c] = *(void **)s_free[c];
        } else {
            size = (size + 7u) & ~7u;
            if (s_chunk_left < size) { /* what is left of the old chunk is less than one piece: let it go */
                u8 *p = s_chunks.n < 1024 ? (u8 *)AllocMem(CHUNK, MEMF_ANY) : NULL;
                if (p) s_chunks.p[s_chunks.n++] = p, s_chunk = p, s_chunk_left = CHUNK, s_mem_used += CHUNK;
            }
            if (s_chunk_left >= size) h = (MemHead *)s_chunk, s_chunk += size, s_chunk_left -= size;
        }
        Permit();
        if (!h) return NULL;
        h->size = size - sizeof *h;
        h->magic = MAGIC_SMALL | c;
        return h + 1;
    }
    const u32 bytes = ((u32)n + sizeof(BigBlock) + 7u) & ~7u;
    BigBlock *b = (BigBlock *)AllocMem(bytes, MEMF_ANY);
    if (!b) return NULL;
    b->bytes = bytes, b->prev = NULL;
    b->h.size = bytes - sizeof *b, b->h.magic = MAGIC_BIG;
    Forbid();
    if ((b->next = s_big)) s_big->prev = b;
    s_big = b;
    s_mem_used += bytes;
    Permit();
    return b + 1;
}
static MemHead *head_of(void *p) {
    MemHead *h = (MemHead *)p - 1;
    return h->magic == MAGIC_ALIGNED ? (MemHead *)((u8 *)p - h->size) - 1 : h;
}
void osk_am_free(void *p) {
    if (!p) return;
    MemHead *h = head_of(p);
    if ((h->magic & ~63u) == MAGIC_SMALL) {
        const u32 c = h->magic & 63u;
        h->magic = 0; /* a second free is ignored */
        Forbid();
        *(void **)(h + 1) = s_free[c];
        s_free[c] = h + 1;
        Permit();
    } else if (h->magic == MAGIC_BIG) {
        BigBlock *b = (BigBlock *)(h + 1) - 1;
        h->magic = 0;
        Forbid();
        if (b->next) b->next->prev = b->prev;
        if (b->prev) b->prev->next = b->next;
        else s_big = b->next;
        s_mem_used -= b->bytes;
        Permit();
        FreeMem(b, b->bytes);
    } else OSK_LOGW("free: %p is not ours", p);
}
void *osk_am_calloc(size_t n, size_t m) {
    const u64 t = (u64)n * m;
    void *p = t > 0x7FFFFF00u ? NULL : osk_am_malloc((size_t)t);
    if (p) memset(p, 0, (size_t)t);
    return p;
}
void *osk_am_realloc(void *p, size_t n) {
    if (!p) return osk_am_malloc(n);
    const MemHead *h = head_of(p);
    const u32 have = h->size - (u32)((u8 *)p - (u8 *)(h + 1));
    if (n <= have && (have <= 32768u || n > have / 4 * 3)) return p;
    void *q = osk_am_malloc(n);
    if (!q) return n <= have ? p : NULL;
    memcpy(q, p, n < have ? n : have);
    osk_am_free(p);
    return q;
}
void *osk_am_memalign(size_t align, size_t n) {
    if (align <= 8) return osk_am_malloc(n);
    u8 *p = (u8 *)osk_am_malloc(n + align + sizeof(MemHead));
    if (!p) return NULL;
    u8 *a = (u8 *)(((uintptr_t)p + align - 1) & ~(uintptr_t)(align - 1));
    if (a == p) return p;
    if (a < p + sizeof(MemHead)) a += align;
    MemHead *h = (MemHead *)a - 1;
    h->size = (u32)(a - p), h->magic = MAGIC_ALIGNED;
    return a;
}
int osk_am_posix_memalign(void **out, size_t align, size_t size) { return (*out = osk_am_memalign(align, size)) ? 0 : 12; }
void *osk_am_aligned_alloc(size_t align, size_t size) { return osk_am_memalign(align, size); }
char *osk_am_strdup(const char *s) {
    const size_t n = strlen(s) + 1;
    char *p = (char *)osk_am_malloc(n);
    return p ? memcpy(p, s, n) : NULL;
}
u32 am_mem_used(void) { return s_mem_used; }
static void heap_close(void) {
    while (s_big) { BigBlock *b = s_big; s_big = b->next; FreeMem(b, b->bytes); }
    while (s_chunks.n) FreeMem(s_chunks.p[--s_chunks.n], CHUNK);
    s_chunk = NULL, s_chunk_left = 0;
    memset(s_free, 0, sizeof s_free);
}
OskResult osk_vmem_os_alloc(OskVmemType type, size_t rounded, void **base, s32 *uid) {
    *uid = 0;
    return (*base = osk_am_memalign(osk_vmem_alignment(type), rounded)) ? OSK_OK : OSK_ERR_NOMEM;
}
void osk_vmem_os_free(void *base, s32 uid) { (void)uid; osk_am_free(base); }
OskResult osk_vmem_query_free(OskVmemFree *out) {
    out->user = AvailMem(MEMF_FAST);
    out->cdram = out->phycont = 0;
    return OSK_ERR_UNSUPPORTED;
}

/* gcc calls these where the 68k has no single instruction it trusts; with one processor a short Forbid() is enough */
#define ATOMIC(T, N) \
    T am_fa##N(volatile void *p, T v, int o) __asm("___atomic_fetch_add_" #N); \
    T am_fa##N(volatile void *p, T v, int o) { (void)o; volatile T *q = p; Forbid(); const T r = *q; *q = (T)(r + v); Permit(); return r; } \
    T am_fs##N(volatile void *p, T v, int o) __asm("___atomic_fetch_sub_" #N); \
    T am_fs##N(volatile void *p, T v, int o) { (void)o; volatile T *q = p; Forbid(); const T r = *q; *q = (T)(r - v); Permit(); return r; } \
    T am_fo##N(volatile void *p, T v, int o) __asm("___atomic_fetch_or_" #N); \
    T am_fo##N(volatile void *p, T v, int o) { (void)o; volatile T *q = p; Forbid(); const T r = *q; *q = (T)(r | v); Permit(); return r; } \
    T am_fn##N(volatile void *p, T v, int o) __asm("___atomic_fetch_and_" #N); \
    T am_fn##N(volatile void *p, T v, int o) { (void)o; volatile T *q = p; Forbid(); const T r = *q; *q = (T)(r & v); Permit(); return r; } \
    T am_xc##N(volatile void *p, T v, int o) __asm("___atomic_exchange_" #N); \
    T am_xc##N(volatile void *p, T v, int o) { (void)o; volatile T *q = p; Forbid(); const T r = *q; *q = v; Permit(); return r; } \
    T am_ld##N(const volatile void *p, int o) __asm("___atomic_load_" #N); \
    T am_ld##N(const volatile void *p, int o) { (void)o; const volatile T *q = p; Forbid(); const T r = *q; Permit(); return r; } \
    void am_st##N(volatile void *p, T v, int o) __asm("___atomic_store_" #N); \
    void am_st##N(volatile void *p, T v, int o) { (void)o; volatile T *q = p; Forbid(); *q = v; Permit(); } \
    _Bool am_cx##N(volatile void *p, void *e, T v, _Bool w, int o, int f) __asm("___atomic_compare_exchange_" #N); \
    _Bool am_cx##N(volatile void *p, void *e, T v, _Bool w, int o, int f) { \
        (void)w; (void)o; (void)f; \
        volatile T *q = p; T *x = e; \
        Forbid(); \
        const T r = *q; \
        const _Bool same = r == *x; \
        if (same) *q = v; \
        Permit(); \
        if (!same) *x = r; \
        return same; \
    }
ATOMIC(u32, 4)
ATOMIC(u64, 8)

/* ------------------------------------------------------------------ threads */
struct OskThread {
    volatile int in_use, started, done, detached;
    struct Task *task, *joiner, *creator;
    OskThreadFn fn;
    void *arg;
    int result;
    char name[24];
    jmp_buf out;
};
static OskThread s_threads[OSK_THREAD_MAX + 2];
static OskThread *volatile s_boot; /* the record of the process being started (s_create held) */

static OskThread *self(void) {
    const struct Task *t = FindTask(NULL);
    if (t == s_main) return NULL;
    for (u32 i = 0; i < OSK_ARRAY_COUNT(s_threads); i++)
        if (s_threads[i].in_use && s_threads[i].task == t) return &s_threads[i];
    return NULL;
}
/* called around every wait of a thread; the main task never leaves this way */
static void leave_if_quit(void) {
    if (!s_quit || FindTask(NULL) == s_main) return;
    OskThread *t = self();
    if (t) longjmp(t->out, 1);
}
extern void am_trap(void);
static void entry(void) {
    OskThread *t = s_boot;
    struct Process *me = (struct Process *)FindTask(NULL);
    t->task = &me->pr_Task;
    me->pr_WindowPtr = (APTR)-1; /* no requesters */
    me->pr_Task.tc_TrapCode = (APTR)am_trap;
    Forbid();
    t->started = 1;
    Signal(t->creator, SIGF_SINGLE);
    Permit();
    if (!setjmp(t->out)) t->result = t->fn(t->arg);
    Forbid(); /* until the process is gone: its code may be unloaded once `done` is seen */
    if (t->joiner) Signal(t->joiner, SIGF_SINGLE);
    if (t->detached) t->in_use = 0;
    t->done = 1;
}
static OskThread *start(const char *name, OskThreadFn fn, void *arg, int pri, u32 stack, int detached) {
    OskThread *t = NULL;
    if (s_quit) return NULL;
    ObtainSemaphore(&s_create);
    for (u32 i = 0; i < OSK_ARRAY_COUNT(s_threads) && !t; i++)
        if (!s_threads[i].in_use) t = &s_threads[i];
    if (t) {
        memset(t, 0, sizeof *t);
        t->in_use = 1, t->fn = fn, t->arg = arg, t->detached = detached, t->creator = FindTask(NULL);
        snprintf(t->name, sizeof t->name, "%s", name);
        s_boot = t;
        SetSignal(0, SIGF_SINGLE);
        if (CreateNewProcTags(NP_Entry, (ULONG)entry, NP_Name, (ULONG)t->name, NP_StackSize, stack < 131072u ? 131072u : stack + 65536u,
                              NP_Priority, pri, TAG_DONE)) {
            Forbid();
            while (!t->started) Wait(SIGF_SINGLE);
            SetSignal(0, SIGF_SINGLE);
            Permit();
        } else {
            t->in_use = 0;
            t = NULL;
        }
    }
    ReleaseSemaphore(&s_create);
    if (!t) OSK_LOGE("thread %s: not started", name);
    return t;
}
OskThread *osk_thread_create(const char *name, OskThreadFn fn, void *arg, int priority, u32 core_mask, u32 stack_size) {
    (void)core_mask;
    /* above the game: these threads mostly wait for a file or the sound, and the game never waits long enough to let them in */
    return fn ? start(name, fn, arg, priority < 0 ? 2 : priority > 16 ? 0 : 1, stack_size, 0) : NULL;
}
int osk_thread_join(OskThread *t) {
    if (!t) return 0;
    Forbid();
    t->joiner = FindTask(NULL);
    SetSignal(0, SIGF_SINGLE);
    while (!t->done) Wait(SIGF_SINGLE);
    SetSignal(0, SIGF_SINGLE);
    const int r = t->result;
    t->in_use = 0;
    Permit();
    return r;
}
int osk_os_thread_start(const char *name, int (*fn)(void *), void *arg) { return start(name, fn, arg, 1, 0, 1) ? 0 : -1; }
void osk_thread_describe(const OskThread *t, char *out, u32 cap) { (void)t; if (cap) out[0] = 0; }
int osk_thread_set_cores(OskThread *t, u32 m) { (void)t; (void)m; return -1; }
int osk_thread_current_core(void) { return -1; }
int osk_thread_set_current_cores(u32 m) { (void)m; return -1; }
int osk_core3_probe(char *why, u32 cap) { if (why && cap) snprintf(why, cap, "not a Vita"); return 0; }
u32 osk_os_thread_id(void) { return (u32)(uintptr_t)FindTask(NULL); }

/* a timer request of the caller's own, on its stack */
typedef struct Nap { struct MsgPort port; struct timerequest r; } Nap;
static ULONG nap_start(Nap *n, u32 us) {
    memset(n, 0, sizeof *n);
    n->r = s_treq; /* device and unit as OpenDevice() left them: the unit is timer.device's own pointer, not its number */
    n->port.mp_Node.ln_Type = NT_MSGPORT;
    n->port.mp_SigBit = (UBYTE)AllocSignal(-1);
    n->port.mp_SigTask = FindTask(NULL);
    NewList(&n->port.mp_MsgList);
    n->r.tr_node.io_Message.mn_ReplyPort = &n->port;
    n->r.tr_node.io_Message.mn_Length = sizeof n->r;
    n->r.tr_node.io_Message.mn_Node.ln_Type = NT_MESSAGE;
    n->r.tr_node.io_Command = TR_ADDREQUEST;
    n->r.tr_time.tv_secs = us / 1000000u;
    n->r.tr_time.tv_micro = us % 1000000u;
    SendIO(&n->r.tr_node);
    return 1ul << n->port.mp_SigBit;
}
static void nap_end(Nap *n) {
    if (!CheckIO(&n->r.tr_node)) AbortIO(&n->r.tr_node);
    WaitIO(&n->r.tr_node);
    FreeSignal(n->port.mp_SigBit);
}
void osk_thread_sleep_us(u32 us) {
    Nap n;
    leave_if_quit();
    nap_start(&n, us ? us : 1);
    WaitIO(&n.r.tr_node);
    FreeSignal(n.port.mp_SigBit);
    leave_if_quit();
}
int am_wait(u32 signals, u32 us) {
    Nap n;
    leave_if_quit();
    const ULONG timer = nap_start(&n, us ? us : 1), got = Wait(signals | timer | SIGF_SINGLE);
    nap_end(&n);
    leave_if_quit();
    return (got & signals) != 0;
}
void osk_os_sleep_us(u32 us) { osk_thread_sleep_us(us); }
int osk_am_sleep(const struct timespec *t, struct timespec *left) {
    (void)left;
    osk_thread_sleep_us((u32)t->tv_sec * 1000000u + (u32)t->tv_nsec / 1000u);
    return 0;
}
void osk_thread_yield(void) { osk_thread_sleep_us(1); }

/* ---- locks ---- */
OSK_STATIC_ASSERT(sizeof(struct SignalSemaphore) <= sizeof(OskMutex), "mutex storage");
OSK_STATIC_ASSERT(sizeof(struct SignalSemaphore) <= sizeof(((OskOsLock *)0)->storage), "lock storage");
#define SEM(m) ((struct SignalSemaphore *)(void *)(m))
void osk_mutex_init(OskMutex *m) { memset(m, 0, sizeof *m); InitSemaphore(SEM(m)); }
void osk_mutex_destroy(OskMutex *m) { (void)m; }
void osk_mutex_lock(OskMutex *m) { ObtainSemaphore(SEM(m)); }
int osk_mutex_trylock(OskMutex *m) { return AttemptSemaphore(SEM(m)) != 0; }
void osk_mutex_unlock(OskMutex *m) { ReleaseSemaphore(SEM(m)); }
void osk_os_lock(OskOsLock *l) {
    if (atomic_load_explicit(&l->state, memory_order_relaxed) != 2) {
        Forbid();
        if (atomic_load_explicit(&l->state, memory_order_relaxed) != 2) {
            memset(l->storage, 0, sizeof l->storage);
            InitSemaphore(SEM(l->storage));
            atomic_store_explicit(&l->state, 2, memory_order_relaxed);
        }
        Permit();
    }
    ObtainSemaphore(SEM(l->storage));
}
void osk_os_unlock(OskOsLock *l) { ReleaseSemaphore(SEM(l->storage)); }

typedef struct Waiter { struct MinNode node; struct Task *task; } Waiter;
typedef struct Waitable { struct MinList waiting; u32 count; int manual; } Waitable;
OSK_STATIC_ASSERT(sizeof(Waitable) <= sizeof(OskSemaphore) && sizeof(Waitable) <= sizeof(OskEvent), "semaphore storage");

static void waitable_init(void *p, u32 count, int manual) {
    Waitable *w = p;
    NewList((struct List *)&w->waiting);
    w->count = count, w->manual = manual;
}
static int waitable_wait(void *p, s64 us, int consume) {
    Waitable *w = p;
    Nap nap;
    ULONG timer = 0;
    int ok = 1;
    leave_if_quit();
    Forbid();
    if (!w->count && us > 0) { Permit(); timer = nap_start(&nap, us > 0x7FFFFFFF ? 0x7FFFFFFFu : (u32)us); Forbid(); }
    if (!w->count && us) {
        Waiter me;
        me.task = FindTask(NULL);
        SetSignal(0, SIGF_SINGLE);
        AddTail((struct List *)&w->waiting, (struct Node *)&me.node);
        while (!w->count && !(s_quit && me.task != s_main)) {
            const ULONG got = Wait(SIGF_SINGLE | timer);
            if (got & timer) break;
        }
        Remove((struct Node *)&me.node);
        SetSignal(0, SIGF_SINGLE); /* a second wake-up may be pending: ObtainSemaphore() would take it for its own */
    }
    if (!w->count) ok = 0;
    else if (consume) w->count--;
    Permit();
    if (timer) nap_end(&nap);
    leave_if_quit();
    return ok;
}
static void waitable_wake(Waitable *w) { /* Forbid() held; all of them look again, there are never many */
    for (struct MinNode *n = w->waiting.mlh_Head; n->mln_Succ; n = n->mln_Succ) Signal(((Waiter *)n)->task, SIGF_SINGLE);
}
void osk_sem_init(OskSemaphore *s, u32 initial) { waitable_init(s, initial, 0); }
void osk_sem_destroy(OskSemaphore *s) { (void)s; }
void osk_sem_signal(OskSemaphore *s, u32 count) {
    Waitable *w = (Waitable *)(void *)s;
    Forbid();
    w->count += count;
    waitable_wake(w);
    Permit();
}
void osk_sem_wait(OskSemaphore *s) { waitable_wait(s, -1, 1); }
int osk_sem_wait_timeout(OskSemaphore *s, u32 us) { return waitable_wait(s, us, 1); }
void osk_event_init(OskEvent *e, int manual_reset) { waitable_init(e, 0, manual_reset); }
void osk_event_destroy(OskEvent *e) { (void)e; }
void osk_event_set(OskEvent *e) {
    Waitable *w = (Waitable *)(void *)e;
    Forbid();
    w->count = 1;
    waitable_wake(w);
    Permit();
}
void osk_event_reset(OskEvent *e) { ((Waitable *)(void *)e)->count = 0; }
void osk_event_wait(OskEvent *e) { waitable_wait(e, -1, !((Waitable *)(void *)e)->manual); }
int osk_event_wait_timeout(OskEvent *e, u32 us) { return waitable_wait(e, us, !((Waitable *)(void *)e)->manual); }

/* ------------------------------------------------------------------ files
 * "ux0:data/opensk/x": reads look in Saves/ first (settings, saves, switches), then in Data/; writes go to Saves/. */
const char *am_home(void) { return s_home; }
static int exists(const char *p) {
    BPTR l = Lock((STRPTR)p, ACCESS_READ);
    if (l) UnLock(l);
    return l != 0;
}
const char *osk_path_map(const char *path, int write, char *buf, size_t cap) {
    static const char k_root[] = "ux0:data/opensk";
    if (!path || strncmp(path, k_root, sizeof k_root - 1)) return path;
    const char *rel = path + sizeof k_root - 1;
    while (*rel == '/') rel++;
    snprintf(buf, cap, "%sSaves/%s", s_home, rel);
    if (write || exists(buf)) return buf;
    snprintf(buf, cap, "%sData/%s", s_home, rel);
    return buf;
}
FILE *osk_android_fopen(const char *path, const char *mode) {
    char b[600];
    const char *p = osk_path_map(path, mode[0] != 'r' || strchr(mode, '+') != NULL, b, sizeof b);
    ObtainSemaphore(&s_libc);
    FILE *f = fopen(p, mode);
    ReleaseSemaphore(&s_libc);
    return f;
}
int osk_android_remove(const char *path) {
    char b[600];
    return DeleteFile((STRPTR)osk_path_map(path, 1, b, sizeof b)) ? 0 : -1;
}

/* open files are numbered: AmigaDOS has one position per file, so a read is seek + read under the file's own lock */
#define FILES 256
static struct AmFile { BPTR f; struct SignalSemaphore lock; } s_file[FILES];
static OskFileSyncStats s_sync;
static struct Task *s_game;
static u32 s_read_errors;

/* What the drives did since the last picture, for the line about a picture that took far too long (main_android.c, still_tick). */
static struct { u32 count, us, longest, read, written; char what[72]; } s_drive, s_drive_last;
static u64 s_written_at;
static void drive_did(const char *what, const char *path, u64 t0, LONG in, LONG out) {
    const u64 now = osk_os_time_us();
    const u32 us = (u32)(now - t0);
    Forbid();
    s_drive.count++, s_drive.us += us;
    s_drive.read += in > 0 ? (u32)in : 0u, s_drive.written += out > 0 ? (u32)out : 0u;
    if (out >= 0) s_written_at = now;
    if (us > s_drive.longest) {
        const size_t n = strlen(path);
        s_drive.longest = us;
        snprintf(s_drive.what, sizeof s_drive.what, "%s %s", what, n > 48 ? path + n - 48 : path);
    }
    Permit();
}
void osk_am_drive_frame(void) {
    Forbid();
    s_drive_last = s_drive;
    memset(&s_drive, 0, sizeof s_drive);
    Permit();
}
void osk_am_drive_says(char *out, u32 cap) {
    const u32 ago = s_written_at ? (u32)((osk_os_time_us() - s_written_at) / 1000u) : 0u;
    snprintf(out, cap, "drive %u ms in %u calls (%u KB read, %u KB written), the longest %u ms: %s; last write %u ms ago", (unsigned)(s_drive_last.us / 1000u),
             (unsigned)s_drive_last.count, (unsigned)(s_drive_last.read >> 10), (unsigned)(s_drive_last.written >> 10), (unsigned)(s_drive_last.longest / 1000u),
             s_drive_last.what[0] ? s_drive_last.what : "none", (unsigned)ago);
}

static OskResult open_file(OskFile *f, const char *path) {
    char b[600];
    int i;
    const u64 t0 = osk_os_time_us();
    f->fd = -1, f->size = 0;
    BPTR h = Open((STRPTR)osk_path_map(path, 0, b, sizeof b), MODE_OLDFILE);
    if (!h) return IoErr() == ERROR_OBJECT_NOT_FOUND || IoErr() == ERROR_DIR_NOT_FOUND ? OSK_ERR_NOT_FOUND : OSK_ERR_IO;
    Seek(h, 0, OFFSET_END);
    const LONG size = Seek(h, 0, OFFSET_BEGINNING);
    Forbid();
    for (i = 0; i < FILES && s_file[i].f; i++) {}
    if (i < FILES) s_file[i].f = h;
    Permit();
    if (i == FILES || size < 0) {
        if (i < FILES) s_file[i].f = 0;
        Close(h);
        OSK_LOGE("file: cannot use %s (%s)", path, i == FILES ? "too many open files" : "size");
        return OSK_ERR_IO;
    }
    f->fd = i, f->size = (u64)size;
    drive_did("open", path, t0, 0, -1);
    return OSK_OK;
}
static s64 read_at(OskFile *f, u64 offset, void *dst, size_t size) {
    if (f->fd < 0 || f->fd >= FILES) return OSK_ERR_IO;
    struct AmFile *a = &s_file[f->fd];
    if (offset >= f->size) return 0;
    if (size > f->size - offset) size = (size_t)(f->size - offset);
    s64 done = 0;
    const u64 t0 = osk_os_time_us();
    ObtainSemaphore(&a->lock);
    if (Seek(a->f, (LONG)offset, OFFSET_BEGINNING) < 0) done = OSK_ERR_IO;
    while (done >= 0 && (size_t)done < size) { /* in pieces: other files' reads get their turn */
        const size_t left = size - (size_t)done;
        const LONG r = Read(a->f, (u8 *)dst + done, (LONG)(left > 1u << 20 ? 1u << 20 : left));
        if (r < 0) done = OSK_ERR_IO;
        else if (!r) break;
        else done += r;
    }
    ReleaseSemaphore(&a->lock);
    drive_did("read", "game data", t0, (LONG)done, -1);
    if (done < 0) s_read_errors++;
    return done;
}
static void sync_done(u64 t0) {
    const u32 us = (u32)(osk_os_time_us() - t0);
    s_sync.us += us;
    if (us > s_sync.max_us) s_sync.max_us = us;
}
OskResult osk_file_open(OskFile *f, const char *path) {
    if (FindTask(NULL) != s_game) return open_file(f, path);
    const u64 t0 = osk_os_time_us();
    const OskResult r = open_file(f, path);
    s_sync.opens++;
    sync_done(t0);
    return r;
}
s64 osk_file_read_at(OskFile *f, u64 offset, void *dst, size_t size) {
    if (FindTask(NULL) != s_game) return read_at(f, offset, dst, size);
    const u64 t0 = osk_os_time_us();
    const s64 r = read_at(f, offset, dst, size);
    s_sync.reads++;
    s_sync.bytes += r > 0 ? (u64)r : 0;
    sync_done(t0);
    return r;
}
void osk_file_close(OskFile *f) {
    if (f->fd >= 0 && f->fd < FILES) {
        struct AmFile *a = &s_file[f->fd];
        ObtainSemaphore(&a->lock);
        const BPTR h = a->f;
        ReleaseSemaphore(&a->lock);
        if (h) Close(h);
        a->f = 0;
    }
    f->fd = -1;
}
void osk_file_mark_game_thread(void) { s_game = FindTask(NULL); }
const OskFileSyncStats *osk_file_game_thread_stats(void) { return &s_sync; }
u32 osk_file_read_errors(void) { return s_read_errors; }

static void make_dirs(const char *path) { /* every folder in front of the last / */
    char t[600];
    snprintf(t, sizeof t, "%s", path);
    for (char *p = t; *p; p++)
        if (*p == '/' && p[1]) {
            *p = 0;
            if (!exists(t)) { BPTR l = CreateDir((STRPTR)t); if (l) UnLock(l); }
            *p = '/';
        }
}
static OskResult write_file(const char *path, const void *data, u32 size) { /* mapped path */
    const u64 t0 = osk_os_time_us();
    make_dirs(path);
    BPTR h = Open((STRPTR)path, MODE_NEWFILE);
    if (!h) return OSK_ERR_IO;
    int ok = !size || Write(h, (APTR)data, (LONG)size) == (LONG)size;
    const LONG e = ok ? 0 : IoErr();
    if (!Close(h)) ok = 0;
    drive_did("write", path, t0, 0, (LONG)size);
    if (ok) return OSK_OK;
    DeleteFile((STRPTR)path);
    return e == ERROR_DISK_FULL ? OSK_ERR_NOMEM : OSK_ERR_IO;
}
OskResult osk_file_write_all(const char *path, const void *data, size_t size) {
    char b[600];
    return write_file(osk_path_map(path, 1, b, sizeof b), data, (u32)size);
}
OskResult osk_savefs_mkdir(const char *path) {
    char b[600], t[602];
    const char *p = osk_path_map(path, 1, b, sizeof b);
    snprintf(t, sizeof t, "%s%s", p, p[0] && p[strlen(p) - 1] == '/' ? "x" : "/x");
    make_dirs(t);
    t[strlen(t) - 2] = 0;
    return exists(t) ? OSK_OK : OSK_ERR_IO;
}
static OskResult replace_file(const char *s, const char *d) { /* AmigaDOS does not rename over a file; mapped paths */
    char old[610];
    snprintf(old, sizeof old, "%s.old", d);
    const int had = exists(d);
    if (had) { DeleteFile((STRPTR)old); if (!Rename((STRPTR)d, (STRPTR)old)) return OSK_ERR_IO; }
    if (!Rename((STRPTR)s, (STRPTR)d)) {
        if (had) Rename((STRPTR)old, (STRPTR)d);
        return OSK_ERR_IO;
    }
    if (had) DeleteFile((STRPTR)old);
    return OSK_OK;
}
OskResult osk_savefs_replace(const char *tmp, const char *dst) {
    char a[600], b[600];
    const char *s = osk_path_map(tmp, 1, a, sizeof a), *d = osk_path_map(dst, 1, b, sizeof b);
    const u64 t0 = osk_os_time_us();
    const OskResult r = replace_file(s, d);
    if (r == OSK_OK) drive_did("rename", d, t0, 0, 0);
    return r;
}
OskResult osk_savefs_remove(const char *path) {
    char b[600];
    const char *p = osk_path_map(path, 1, b, sizeof b);
    return !exists(p) || DeleteFile((STRPTR)p) ? OSK_OK : OSK_ERR_IO;
}
OskResult osk_savefs_write(const char *path, const void *data, u32 size) { return osk_file_write_all(path, data, size); }
u64 osk_savefs_now(void) {
    struct DateStamp d;
    DateStamp(&d);
    return ((u64)d.ds_Days + 2922u) * 86400u + (u64)d.ds_Minute * 60u + (u64)d.ds_Tick / 50u; /* 1978 -> 1970 */
}

/* ---- log: the file is closed after every piece, or a crash would leave it empty ---- */
static char s_log_path[4][300];
static volatile u32 s_pictures;
static void to_disk(void) { /* a file system keeps the last second in memory; when the machine stands still that is what matters */
    const BPTR home = GetProgramDir();
    const struct FileLock *l = home ? (struct FileLock *)BADDR(home) : NULL;
    if (l && l->fl_Task) DoPkt(l->fl_Task, ACTION_FLUSH, 0, 0, 0, 0, 0);
}
static int append(const char *path, const void *data, u32 size) {
    const u64 t0 = osk_os_time_us();
    BPTR h = Open((STRPTR)path, MODE_READWRITE);
    if (!h) return -1;
    Seek(h, 0, OFFSET_END);
    const LONG w = Write(h, (APTR)data, (LONG)size);
    Close(h);
    if (s_pictures <= 3) to_disk(); /* while it starts */
    drive_did("write", path, t0, 0, (LONG)size);
    return w == (LONG)size ? (int)size : -1;
}
int osk_os_file_create(const char *path) {
    char b[600];
    const char *p = osk_path_map(path, 1, b, sizeof b);
    for (int i = 0; i < 4; i++)
        if (!s_log_path[i][0]) {
            if (write_file(p, "", 0) != OSK_OK) return -1;
            snprintf(s_log_path[i], sizeof s_log_path[i], "%s", p);
            return i;
        }
    return -1;
}
int osk_os_file_write(int fd, const void *data, u32 size) { return fd >= 0 && fd < 4 && s_log_path[fd][0] ? append(s_log_path[fd], data, size) : -1; }
void osk_os_file_close(int fd) { if (fd >= 0 && fd < 4) s_log_path[fd][0] = 0; }
static u32 trace_take(char *b, u32 cap);
static void trace_write(const char *b, u32 n);
static void log_rescue(void) { /* the lines the log and Trace.txt still hold in memory */
    static char b[65536];
    u32 n = trace_take(b, sizeof b);
    trace_write(b, n);
    for (int i = 0; i < 4; i++) {
        Forbid();
        n = osk_log_take(b, sizeof b);
        Permit();
        if (!n) return;
        if (s_log_path[0][0]) append(s_log_path[0], b, n);
    }
}
/* Trace.txt: every line of the start. Each by itself on the card took the start most of its time (a card is busy for a while after
 * a write, and everything waits for it): they go there together, every two seconds, and at once when the game crashes or stands
 * still. Only a machine that stops altogether takes the last two seconds with it: Trace.txt then lacks its last line, and the
 * next start puts every line on the card before it goes on, as it does with "log = 1". */
#define TRACE_HEAD "AmiTESV, the start line by line\n"
#define TRACE_END "The start is over.\n"
static char s_trace[32768];
static u32 s_trace_n;
static int s_trace_each;
static u32 trace_take(char *b, u32 cap) {
    Forbid();
    const u32 n = s_trace_n < cap ? s_trace_n : cap;
    memcpy(b, s_trace, n);
    s_trace_n = 0;
    Permit();
    return n;
}
static void trace_write(const char *b, u32 n) {
    char p[300];
    snprintf(p, sizeof p, "%sTrace.txt", s_home);
    if (n) append(p, b, n);
}
static void am_trace(const char *line) {
    static char b[sizeof s_trace];
    static volatile int busy;
    static u64 last;
    const u32 n = (u32)strlen(line);
    const u64 now = osk_os_time_us();
    Forbid();
    const int fits = s_trace_n + n <= sizeof s_trace;
    if (fits) memcpy(s_trace + s_trace_n, line, n), s_trace_n += n;
    const int go = !busy && (s_trace_each || !fits || s_trace_n > sizeof s_trace / 2 || now - last >= 2000000u);
    if (go) busy = 1, last = now;
    Permit();
    if (!go) return;
    trace_write(b, trace_take(b, sizeof b));
    if (!fits) trace_write(line, n);
    busy = 0;
}
static void trace_end(void) { /* the start is over, or the program is */
    static char b[sizeof s_trace];
    static int once;
    if (once++) return;
    trace_write(b, trace_take(b, sizeof b));
    trace_write(TRACE_END, sizeof TRACE_END - 1);
}
static void trace_begin(void) {
    char p[300], b[64];
    snprintf(p, sizeof p, "%sTrace.txt", s_home);
    const BPTR h = Open((STRPTR)p, MODE_OLDFILE);
    if (h) {
        const LONG nh = sizeof TRACE_HEAD - 1, ne = sizeof TRACE_END - 1;
        if (Read(h, b, nh) == nh && !memcmp(b, TRACE_HEAD, (size_t)nh)) /* (not one of a version before 1.4.0d) */
            s_trace_each = Seek(h, -ne, OFFSET_END) < 0 || Read(h, b, ne) != ne || memcmp(b, TRACE_END, (size_t)ne) != 0;
        Close(h);
    }
    write_file(p, TRACE_HEAD, sizeof TRACE_HEAD - 1);
}
static volatile int s_console = -1; /* "log = 1" in Settings.txt: every line into the shell window at once */
void osk_os_console(int level, const char *line) {
    (void)level;
    if (s_pictures <= 3) am_trace(line); /* the log itself may keep the last second to itself */
    if (s_console > 0 && Output()) Write(Output(), (APTR)line, (LONG)strlen(line));
}
const char *osk_os_default_log_path(void) { return NULL; }

/* Start.txt has it all; the shell window only with "log = 1": started from the Workbench, one line would open a window that
 * stays after the game. What the player must know is a requester (am_fail). With our screen in front nothing goes to the shell
 * at all: a console that holds its output back (one typed character is enough) would stop the game behind a black picture. */
static volatile int s_no_console;
void am_console(int on) { s_no_console = !on; }
void am_say(const char *fmt, ...) {
    char b[600], p[300];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    snprintf(p, sizeof p, "%sStart.txt", s_home);
    append(p, b, (u32)strlen(b));
    if (s_no_console || s_console <= 0) return;
    fputs(b, stdout);
    fflush(stdout);
}
void am_fail(const char *text) {
    struct EasyStruct e = {sizeof e, 0, (CONST_STRPTR)"AmiTESV", (CONST_STRPTR)"%s", (CONST_STRPTR)"OK"};
    struct IntuitionBase *IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 39);
    ULONG arg[1] = {(ULONG)text};
    am_say("%s\n", text);
    if (!IntuitionBase) return;
    EasyRequestArgs(NULL, &e, NULL, arg);
    CloseLibrary((struct Library *)IntuitionBase);
}
int am_setting(const char *name, int otherwise) {
    static const char *const k_old[][2] = {{"ton", "sound"}, {"maus", "mouse"}, {"startbild", "splash"}, {"messen", "profile"}, {"piuhr", "piclock"}}; /* up to 1.1.3a */
    char p[300], l[120], k[40];
    int v, r = otherwise;
    snprintf(p, sizeof p, "%sSettings.txt", s_home);
    FILE *f = fopen(p, "r");
    while (f && fgets(l, sizeof l, f))
        if (sscanf(l, "%39[^= ] = %d", k, &v) == 2) {
            for (u32 i = 0; i < OSK_ARRAY_COUNT(k_old); i++) if (!strcmp(k, k_old[i][0])) strcpy(k, k_old[i][1]);
            if (!strcmp(k, name)) r = v;
        }
    if (f) fclose(f);
    return r;
}

static int is_setting(const char *line, const char *name) { /* where its value begins, 0: another line */
    char k[40];
    int at = 0;
    return sscanf(line, "%39[^= \t] = %n", k, &at) == 1 && at && !strcmp(k, name) ? at : 0;
}
int am_setting_text(const char *name, char *out, size_t cap) {
    char p[300], l[512];
    int at, there = 0;
    snprintf(p, sizeof p, "%sSettings.txt", s_home);
    FILE *f = fopen(p, "r");
    while (f && fgets(l, sizeof l, f))
        if ((at = is_setting(l, name))) l[strcspn(l, "\r\n")] = 0, snprintf(out, cap, "%s", l + at), there = 1;
    if (f) fclose(f);
    return there;
}
/* Its line in Settings.txt gets this value, or a line of that name is added; all the others stay as they are. */
int am_setting_write(const char *name, const char *value) {
    char p[300], t[310], l[512];
    int written = 0, open = 0; /* open: the last line has no end */
    snprintf(p, sizeof p, "%sSettings.txt", s_home);
    snprintf(t, sizeof t, "%s.new", p);
    FILE *o = fopen(t, "w"), *f = o ? fopen(p, "r") : NULL;
    if (!o) return 0;
    while (f && fgets(l, sizeof l, f)) {
        const int is = !open && is_setting(l, name);
        if (is && !written++) fprintf(o, "%s = %s\n", name, value);
        if (is) continue;
        fputs(l, o);
        open = !strchr(l, '\n');
    }
    if (!written) fprintf(o, "%s%s = %s\n", open ? "\n" : "", name, value);
    int ok = !ferror(o) && !(f && ferror(f));
    if (f) fclose(f);
    if (fclose(o)) ok = 0;
    if (ok && replace_file(t, p) == OSK_OK) return 1;
    DeleteFile((STRPTR)t);
    return 0;
}

extern struct WBStartup *__WBenchMsg; /* clib2: how the Workbench started the program */
int am_tooltype(const char *name) { /* a start from a shell looks into the icon as well */
    char prog[108], p[400];
    int on = 0;
    struct Library *IconBase = OpenLibrary((CONST_STRPTR)"icon.library", 36);
    if (!IconBase) return 0;
    if (__WBenchMsg && __WBenchMsg->sm_NumArgs) snprintf(prog, sizeof prog, "%s", (const char *)__WBenchMsg->sm_ArgList[0].wa_Name);
    else if (!GetProgramName((STRPTR)prog, sizeof prog)) strcpy(prog, "AmiTESV");
    snprintf(p, sizeof p, "%s%s", s_home, (const char *)FilePart((CONST_STRPTR)prog));
    struct DiskObject *icon = GetDiskObject((STRPTR)p);
    if (icon) {
        const char *v = icon->do_ToolTypes ? (const char *)FindToolType((APTR)icon->do_ToolTypes, (STRPTR)name) : NULL;
        on = v && strcmp(v, "0") && strcasecmp(v, "off") && strcasecmp(v, "no");
        FreeDiskObject(icon);
    }
    CloseLibrary(IconBase);
    return on;
}

/* the engine's own switches only; AmigaOS would look for each in ENV:, on every call */
static struct { char *name, *value; } s_env[64];
char *osk_am_getenv(const char *name) {
    for (u32 i = 0; i < 64 && s_env[i].name; i++) if (!strcmp(s_env[i].name, name)) return s_env[i].value;
    return NULL;
}
int osk_am_setenv(const char *name, const char *value, int over) {
    u32 i = 0;
    while (i < 64 && s_env[i].name && strcmp(s_env[i].name, name)) i++;
    if (i == 64) return -1;
    if (s_env[i].name && !over) return 0;
    char *v = osk_am_strdup(value), *n = s_env[i].name ? s_env[i].name : osk_am_strdup(name);
    if (!v || !n) return -1;
    s_env[i].name = n, s_env[i].value = v; /* an old value may still be in someone's hands */
    return 0;
}

/* ------------------------------------------------------------------ platform.h */
const char *osk_data_root(void) { return "ux0:data/opensk/"; }
OskResult osk_platform_init(void) { return OSK_OK; }
void osk_platform_shutdown(void) { osk_log_flush(); }
OskResult osk_platform_set_clocks(int a, int b, int c) { (void)a; (void)b; (void)c; return OSK_OK; }
void osk_platform_get_clocks(OskClocks *out) { memset(out, 0, sizeof *out); }
void osk_platform_keep_awake(void) {}

/* ------------------------------------------------------------------ when it falls over
 * The trap handler notes the registers, then lets the task go on in crashed(), which writes Crash.txt. A division by zero
 * is skipped, as on the processors this code comes from (the result there is 0, here the old value stays). */
ULONG am_trap_no __asm("_am_trap_no"), am_trap_reg[16] __asm("_am_trap_reg"), am_trap_pc __asm("_am_trap_pc");
volatile ULONG am_div0 __asm("_am_div0");
UWORD am_trap_fmt __asm("_am_trap_fmt");
void am_crashed(void) __asm("_am_crashed");
__asm("\t.text\n\t.even\n\t.globl _am_trap\n_am_trap:\n"
      "\tcmp.l #5,(sp)\n\tjne 1f\n\taddq.l #4,sp\n\taddq.l #1,_am_div0\n\trte\n"
      "1:\tmove.l (sp)+,_am_trap_no\n\tmovem.l d0-d7/a0-a7,_am_trap_reg\n"
      "\tmove.l usp,a0\n\tmove.l a0,_am_trap_reg+60\n"
      "\tmove.l 2(sp),_am_trap_pc\n\tmove.w 6(sp),d0\n\tmove.w d0,_am_trap_fmt\n"
      "\tlsr.w #8,d0\n\tlsr.w #4,d0\n\tmoveq #0,d1\n"      /* extra words of the frame's format */
      "\tcmp.w #2,d0\n\tjeq 2f\n\tcmp.w #3,d0\n\tjeq 2f\n\tcmp.w #4,d0\n\tjeq 3f\n\tcmp.w #7,d0\n\tjeq 4f\n\tcmp.w #10,d0\n\tjeq 5f\n\tcmp.w #11,d0\n\tjeq 6f\n\tjra 9f\n"
      "2:\tmoveq #4,d1\n\tjra 9f\n3:\tmoveq #8,d1\n\tjra 9f\n4:\tmoveq #52,d1\n\tjra 9f\n5:\tmoveq #24,d1\n\tjra 9f\n6:\tmoveq #84,d1\n"
      "9:\tmove.w (sp),d0\n\tadda.l d1,sp\n\tmove.w d0,(sp)\n\tmove.l #_am_crashed,2(sp)\n\tclr.w 6(sp)\n\trte\n");

extern int main(int argc, char **argv);
void am_crashed(void) {
    static char b[3000];
    static volatile int once;
    char p[300];
    int n = 0;
    Forbid();
    const int first = !once++;
    Permit();
    if (!first) Wait(0);
    const struct Task *t = FindTask(NULL);
    n += snprintf(b + n, sizeof b - (size_t)n, "Crash: exception %lu, PC %08lx (main is at %08lx), frame %04x, task %s\n", (unsigned long)am_trap_no,
                  (unsigned long)am_trap_pc, (unsigned long)(uintptr_t)main, am_trap_fmt, t->tc_Node.ln_Name ? t->tc_Node.ln_Name : "?");
    for (int i = 0; i < 16; i++) n += snprintf(b + n, sizeof b - (size_t)n, "%c%d=%08lx%s", i < 8 ? 'D' : 'A', i & 7, (unsigned long)am_trap_reg[i], (i & 7) == 7 ? "\n" : " ");
    const ULONG *s = (const ULONG *)am_trap_reg[15];
    if (!((ULONG)s & 1) && (APTR)s >= t->tc_SPLower && (APTR)s < t->tc_SPUpper)
        for (int i = 0; i < 160 && (APTR)(s + i + 1) <= t->tc_SPUpper; i++) n += snprintf(b + n, sizeof b - (size_t)n, "%08lx%s", (unsigned long)s[i], (i & 7) == 7 ? "\n" : " ");
    snprintf(p, sizeof p, "%sCrash.txt", s_home);
    append(p, b, (u32)n);
    log_rescue();
    if (t == s_main) osk_android_exit(20);
    s_quit = 2; /* the main task leaves at its next look at the keyboard */
    Wait(0);
}
int am_crash_elsewhere(void) { return s_quit == 2; }

/* A picture every now and then, or something waits for ever: then Hang.txt says where each task stands. The stack words that
 * point into the program are given relative to main(). */
/* How many pictures a second the monitor shows: the Pi 4's display counts them (HVS, SCALER_DISPSTAT1, bits 19:14 on this chip; from
 * bit 12 on, as on the older ones, it counts four for each). Only read, once a picture of ours. 0: not known (yet). */
float osk_am_refresh_hz;
static void refresh_look(void) {
    static u32 t_from, t_last, f_last, n;
    if (!s_pi) return;
    const u32 f = __builtin_bswap32(*(volatile u32 *)0xF2400058u) >> 14 & 63u, t = PI_CLOCK;
    if (!t_last || t - t_last > 250000u) t_from = t, n = 0; /* it may have gone round since */
    else n += (f - f_last) & 63u;
    f_last = f, t_last = t;
    const u32 us = t - t_from;
    if (us < 2000000u) return;
    const float hz = (float)n * 1e6f / (float)us;
    osk_am_refresh_hz = hz > 20.f && hz < 250.f ? hz : 0.f;
    if (us > 10000000u) t_from = t, n = 0;
}
void am_picture(void) {
    if (++s_pictures == 4) trace_end();
    refresh_look();
}
static ULONG s_code, s_code_end;
static int stalled_task(char *b, int cap, const struct Task *t, const char *name) {
    int n = snprintf(b, (size_t)cap, "\n%s: state %d, waits for %08lx, has %08lx\n", name, t->tc_State, (unsigned long)t->tc_SigWait, (unsigned long)t->tc_SigRecvd);
    const UWORD *s = (const UWORD *)t->tc_SPReg;
    for (int i = 0, hits = 0; hits < 60 && (APTR)(s + i + 2) < t->tc_SPUpper && n < cap - 24; i++) {
        const ULONG v = (ULONG)s[i] << 16 | s[i + 1];
        if (v & 1 || v < s_code || v >= s_code_end) continue;
        n += snprintf(b + n, (size_t)(cap - n), "%ld ", (long)(v - (ULONG)main));
        hits++;
    }
    return n;
}
static int watch(void *arg) {
    static char b[16000];
    u32 last = 0, still = 0;
    (void)arg;
    while (!s_quit) {
        for (int i = 0; i < 20 && !s_quit; i++) {
            osk_thread_sleep_us(250000);
        }
        const u32 now = s_pictures;
        still = now == last ? still + 1 : 0;
        last = now;
        if (now <= 3 && !s_quit) { /* a sign of life every five seconds, with where the game is */
            char t[420];
            Forbid();
            int n = snprintf(t, sizeof t, "[%lu s]", (unsigned long)(osk_os_time_us() / 1000000u));
            n += stalled_task(t + n, (int)sizeof t - n - 2, s_main, "main");
            Permit();
            snprintf(t + n, sizeof t - (size_t)n, "\n");
            am_trace(t);
        }
        if (still != (now > 3 ? 4u : 12u) || s_quit) continue; /* 20 seconds; 1 minute while it starts */
        int n = snprintf(b, sizeof b, "No new picture for 20 seconds, at the start for one minute (picture %lu)\n", (unsigned long)now);
        Forbid();
        n += stalled_task(b + n, 4000, s_main, "main");
        for (u32 k = 0; k < OSK_ARRAY_COUNT(s_threads) && n < 12000; k++)
            if (s_threads[k].in_use && !s_threads[k].done && s_threads[k].task != FindTask(NULL)) n += stalled_task(b + n, 4000, s_threads[k].task, s_threads[k].name);
        Permit();
        char p[300];
        snprintf(p, sizeof p, "%sHang.txt", s_home);
        append(p, b, (u32)n);
        log_rescue();
    }
    return 0;
}
void am_watch_start(void) {
    const struct CommandLineInterface *cli = Cli();
    for (BPTR g = cli ? cli->cli_Module : __WBenchMsg ? __WBenchMsg->sm_Segment : 0; g; g = *(BPTR *)BADDR(g)) { /* the hunk with main(); started from an icon there is no CLI */
        const ULONG a = (ULONG)BADDR(g);
        if ((ULONG)main > a && (ULONG)main < a + ((ULONG *)a)[-1]) s_code = a, s_code_end = a + ((ULONG *)a)[-1];
    }
    if (s_code) start("watch", watch, NULL, 5, 0, 0); /* above everything else here, or a thread that never waits would hide itself */
}

/* ------------------------------------------------------------------ start and end */
/* Up to 1.1.3a the files had German names: they get the new ones, so nobody has to copy the game's data once more. Where both
 * are there (Saves comes with the program, with two settings in it), the new folder gets what it has not got yet. */
static void rename_old(void) {
    static const char *const k_name[][2] = {{"Daten", "Data"}, {"Spielstand", "Saves"}, {"Einstellungen.txt", "Settings.txt"}, {"Startbild.png", "Splash.png"}};
    static struct FileInfoBlock fib __attribute__((aligned(4)));
    char a[420], b[420];
    for (u32 i = 0; i < OSK_ARRAY_COUNT(k_name); i++) {
        snprintf(a, sizeof a, "%s%s", s_home, k_name[i][0]);
        snprintf(b, sizeof b, "%s%s", s_home, k_name[i][1]);
        if (!exists(a)) continue;
        if (!exists(b)) {
            const int ok = Rename((STRPTR)a, (STRPTR)b) != 0;
            am_say("%s %s now called %s\n", k_name[i][0], ok ? "is" : "could not be renamed: it should be", k_name[i][1]);
            continue;
        }
        if (i != 1) continue;
        for (int moved = 1; moved;) { /* from the start after each: a folder must not change while it is read */
            moved = 0;
            const BPTR l = Lock((STRPTR)a, ACCESS_READ);
            if (!l) break;
            if (Examine(l, &fib))
                while (!moved && ExNext(l, &fib)) {
                    char from[540], to[540];
                    snprintf(from, sizeof from, "%s/%s", a, (const char *)fib.fib_FileName);
                    snprintf(to, sizeof to, "%s/%s", b, (const char *)fib.fib_FileName);
                    if (!exists(to) && Rename((STRPTR)from, (STRPTR)to)) {
                        am_say("Spielstand/%s is now in Saves\n", (const char *)fib.fib_FileName);
                        moved = 1;
                    }
                }
            UnLock(l);
        }
    }
}
int am_os_open(void) {
    struct Process *me = (struct Process *)FindTask(NULL);
    s_main = &me->pr_Task;
    s_window = me->pr_WindowPtr;
    me->pr_WindowPtr = (APTR)-1; /* no "please insert volume" behind the game */
    InitSemaphore(&s_create);
    InitSemaphore(&s_libc);
    for (int i = 0; i < FILES; i++) InitSemaphore(&s_file[i].lock);
    BPTR home = GetProgramDir();
    if (!home || !NameFromLock(home, (STRPTR)s_home, sizeof s_home - 2)) strcpy(s_home, "PROGDIR:");
    const size_t n = strlen(s_home);
    if (n && s_home[n - 1] != ':' && s_home[n - 1] != '/') s_home[n] = '/', s_home[n + 1] = 0;
    char p[300];
    snprintf(p, sizeof p, "%sStart.txt", s_home);
    write_file(p, "", 0);
    trace_begin();
    rename_old();
    if (OpenDevice((STRPTR)"timer.device", UNIT_MICROHZ, (struct IORequest *)&s_treq, 0)) { am_fail("timer.device cannot be opened."); return 0; }
    s_timer = (struct Library *)s_treq.tr_node.io_Device;
    struct EClockVal e;
    const ULONG f = read_eclock(&e);
    s_mul = (u32)((1000000ull << 20) / f);
    s_t0 = s_last = e.ev_lo;
    pi_clock(f);
    me->pr_Task.tc_TrapCode = (APTR)am_trap;
    s_console = am_setting("log", 0);
    if (s_trace_each) am_say("The last start did not come to its end: this one writes down every step at once and takes longer\n");
    s_trace_each |= s_console > 0;
    return 1;
}
static int running(void) {
    int n = 0;
    for (u32 i = 0; i < OSK_ARRAY_COUNT(s_threads); i++) n += s_threads[i].in_use && !s_threads[i].done;
    return n;
}
void am_os_close(void) {
    s_quit = 1;
    for (int i = 0; running(); i++) {
        Forbid();
        for (u32 k = 0; k < OSK_ARRAY_COUNT(s_threads); k++)
            if (s_threads[k].in_use && !s_threads[k].done && s_threads[k].task) Signal(s_threads[k].task, SIGF_SINGLE);
        Permit();
        Delay(2);
        if (i == 500) {
            for (u32 k = 0; k < OSK_ARRAY_COUNT(s_threads); k++) if (s_threads[k].in_use && !s_threads[k].done) am_say("still running: %s\n", s_threads[k].name);
            am_fail("A part of the program does not end.\nPlease restart the Amiga.");
            Wait(0); /* its code must stay loaded */
        }
    }
    trace_end();
    osk_audio_device_close();
    ((struct Process *)s_main)->pr_WindowPtr = s_window;
    s_main->tc_TrapCode = SysBase->TaskTrapCode;
    for (int i = 0; i < FILES; i++) if (s_file[i].f) Close(s_file[i].f), s_file[i].f = 0;
    heap_close();
    if (s_timer) CloseDevice((struct IORequest *)&s_treq);
    s_timer = NULL;
}
void osk_am_abort(void) {
    osk_android_exit(20);
    for (;;) Wait(0);
}

/* clib2 looks for the 68881 bit before it lets a program with FPU code start; some systems set only the 68040's own. Its numbers
 * for "infinite" and "not a number" live in the same object, so having them here keeps that check out. */
double am_huge __asm("___huge_val") = __builtin_inf();
float am_hugef __asm("___huge_val_float") = __builtin_inff(), am_inf __asm("___infinity") = __builtin_inff(), am_nan __asm("___nan") = __builtin_nanf("");
