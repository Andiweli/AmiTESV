/* Where the time goes on a real Amiga: fifty times a second, at the vertical blank, the program counter, the running task and the
 * top of its stack are kept (the newest five minutes), and written to Messung.bin at the end. A profiler that needs no other
 * program; amiga/pc/messung.py reads the file. "messen = 1" in Einstellungen.txt turns it on.
 * Beside it what the Pi's firmware says of its clock and temperature: a hot Pi slows down without a word. */
#include "amiga.h"

#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>

#define RECORDS 16384u
#define LONGS 64u /* pc, task, mark, then the stack */
u32 osk_am_mark = 1; /* frame << 4 | 0 play, 1 loading, 2 menu (engine/app/app.c) */

ULONG *am_smp_at __asm("_am_smp_at"), *am_smp_from __asm("_am_smp_from"), *am_smp_end __asm("_am_smp_end");
ULONG am_smp_n __asm("_am_smp_n"), am_vec_old __asm("_am_vec_old");
extern void am_vec(void) __asm("_am_vec");
extern ULONG am_vbr(void) __asm("_am_vbr");
__asm("	.text\n	.even\n"
      "_am_vbr:\n	movec vbr,d0\n	rte\n"
      "_am_vec:\n"
      "	movem.l d0/a0/a1,-(sp)\n"
      "	btst #5,0xDFF01F\n" /* the vertical blank, not the copper or the blitter */
      "	beq 2f\n"
      "	move.l _am_smp_at,a0\n"
      "	move.l 14(sp),(a0)+\n"
      "	move.l 4.w,a1\n"
      "	move.l 276(a1),(a0)+\n" /* ThisTask */
      "	move.l _osk_am_mark,(a0)+\n"
      "	move.l usp,a1\n"
      "	moveq #60,d0\n"
      "1:	move.l (a1)+,(a0)+\n"
      "	dbra d0,1b\n"
      "	addq.l #1,_am_smp_n\n"
      "	cmp.l _am_smp_end,a0\n"
      "	bcs 3f\n"
      "	move.l _am_smp_from,a0\n"
      "3:	move.l a0,_am_smp_at\n"
      "2:	movem.l (sp)+,d0/a0/a1\n"
      "	move.l _am_vec_old,-(sp)\n"
      "	rts\n");
static volatile ULONG *s_vec;

void am_measure_start(void) {
    if (s_vec || !am_setting("messen", 0)) return;
    am_smp_from = AllocMem(RECORDS * LONGS * 4u, MEMF_FAST | MEMF_CLEAR);
    if (!am_smp_from) return;
    am_smp_at = am_smp_from, am_smp_end = am_smp_from + RECORDS * LONGS;
    s_vec = (volatile ULONG *)(Supervisor((ULONG (*)(void))am_vbr) + 0x6C);
    Disable();
    am_vec_old = *s_vec, *s_vec = (ULONG)am_vec;
    Enable();
}
static void put(BPTR f, const void *p, ULONG n) { Write(f, (APTR)p, (LONG)n); }
static void put_list(BPTR f, struct List *l) { /* name, base and what each vector leads to */
    static ULONG v[1024];
    static struct { char name[32]; ULONG base, n; } h[96];
    ULONG n = 0;
    Forbid();
    for (struct Node *k = l->lh_Head; k->ln_Succ && n < 96; k = k->ln_Succ) {
        const struct Library *b = (const struct Library *)k;
        strncpy(h[n].name, k->ln_Name ? k->ln_Name : "?", 31);
        h[n].name[31] = 0;
        h[n].base = (ULONG)b, h[n].n = b->lib_NegSize / 6u;
        if (h[n].n > 1024) h[n].n = 1024;
        n++;
    }
    Permit();
    put(f, &n, 4);
    for (ULONG i = 0; i < n; i++) {
        Forbid();
        for (ULONG k = 0; k < h[i].n; k++) {
            const UWORD *j = (const UWORD *)(h[i].base - 6u * (k + 1u));
            v[k] = j[0] == 0x4EF9 ? (ULONG)j[1] << 16 | j[2] : 0;
        }
        Permit();
        put(f, &h[i], sizeof h[i]);
        put(f, v, h[i].n * 4u);
    }
}
void am_measure_stop(void) {
    if (!s_vec) return;
    Disable();
    const int ours = *s_vec == (ULONG)am_vec;
    if (ours) *s_vec = am_vec_old;
    Enable();
    s_vec = NULL;
    char p[300];
    snprintf(p, sizeof p, "%sMessung.bin", am_home());
    const BPTR f = Open((CONST_STRPTR)p, MODE_NEWFILE);
    if (f) {
        const ULONG n = am_smp_n < RECORDS ? am_smp_n : RECORDS;
        const ULONG h[8] = {0x414D5331, n, LONGS, am_smp_n, (ULONG)am_vec, (ULONG)FindTask(NULL), (ULONG)am_smp_at - (ULONG)am_smp_from, 0};
        put(f, h, sizeof h);
        put_list(f, &SysBase->LibList);
        put_list(f, &SysBase->DeviceList);
        put(f, am_smp_from, n * LONGS * 4u);
        Close(f);
    }
    if (ours) FreeMem(am_smp_from, RECORDS * LONGS * 4u); /* else someone took the vector after us and still calls our code */
}

/* ------------------------------------------------------------------ the Pi's firmware, by its mailbox */
#define MBOX(o) (*(volatile ULONG *)(0xF200B880u + (o)))
static int ask(ULONG tag, ULONG id, ULONG *value) {
    static ULONG store[32]; /* a cache line of its own */
    ULONG *p = (ULONG *)(((ULONG)store + 63u) & ~63u), len = 32, rsp = 0, left = 200000;
    const ULONG q[8] = {32, 0, tag, 8, 0, id, 0, 0};
    for (int i = 0; i < 8; i++) p[i] = __builtin_bswap32(q[i]);
    CachePreDMA(p, &len, 0);
    Forbid();
    while (left && __builtin_bswap32(MBOX(0x18)) & 1u << 31) left--;
    if (left) MBOX(0x20) = __builtin_bswap32((ULONG)p | 8u);
    while (left) {
        while (left && __builtin_bswap32(MBOX(0x18)) & 1u << 30) left--;
        if (left && ((rsp = __builtin_bswap32(MBOX(0))) & 15u) == 8u) break;
    }
    Permit();
    CachePostDMA(p, &len, 0);
    if (!left || __builtin_bswap32(p[1]) != 0x80000000u) return 0;
    *value = __builtin_bswap32(p[6]);
    return 1;
}
void am_pi_state(const char *when) {
    ULONG arm = 0, max = 0, temp = 0, thr = 0;
    if (!am_setting("messen", 0) || !OpenResource((CONST_STRPTR)"devicetree.resource")) return;
    if (!ask(0x00030002, 3, &arm)) { am_say("Pi (%s): keine Antwort\n", when); return; }
    ask(0x00030004, 3, &max), ask(0x00030006, 0, &temp), ask(0x00030046, 0, &thr);
    am_say("Pi (%s): Prozessor %lu von %lu MHz, %lu Grad, gebremst 0x%lx\n", when, (unsigned long)(arm / 1000000), (unsigned long)(max / 1000000),
           (unsigned long)(temp / 1000), (unsigned long)thr);
}
