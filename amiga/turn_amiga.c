/* The view turns evenly with the mouse. An Amiga's mouse is asked once a blank of its own chips, 50 times a second: at 40 pictures
 * a second three get one step of it and the fourth gets two, and a turn looks like far fewer pictures than there are (a USB mouse
 * comes more often, and less unevenly). Each step says when it came, so it is spread over the time since the one before, and a
 * picture turns the view by what belongs to its own time, seen one step later: 20 ms with 50 steps a second, 8 with 125.
 * Nothing is lost or added. "smooth = 0" in Settings.txt: every step at once, as before. */
#include "amiga.h"
#include "core/log.h"
#include <math.h>
#include <string.h>

enum { STEPS = 64 };
static struct { u64 from, to; f32 way[2]; } s_step[STEPS]; /* what is still to be turned, the oldest first */
static u32 s_n;
static u64 s_last;         /* when the last one came */
static f32 s_every = 20e3f; /* from one to the next, while the mouse moves */

void am_turn_add(u64 at, f32 x, f32 y) { /* at: when the mouse said so, in osk_os_time_us' time */
    if (at < s_last) at = s_last;
    const u64 gap = at - s_last;
    if (s_n && (gap < 2000u || s_n == STEPS)) { /* two of a moment */
        s_step[s_n - 1].way[0] += x, s_step[s_n - 1].way[1] += y;
        return;
    }
    if (gap >= 2000u && gap < 40000u) s_every += ((f32)gap - s_every) * ((f32)gap < s_every ? 0.2f : 0.05f);
    if (s_every > 25e3f) s_every = 25e3f;
    s_step[s_n].from = (f32)gap <= s_every * 1.5f ? s_last : at > (u64)s_every ? at - (u64)s_every : 0;
    s_step[s_n].to = at, s_step[s_n].way[0] = x, s_step[s_n].way[1] = y;
    s_last = at, s_n++;
}
/* What the picture that begins now turns by. at_once: all there is (a pointer in a menu). */
void am_turn_take(u64 now, f32 out[2], int at_once) {
    const u64 till = now > (u64)s_every ? now - (u64)s_every : 0;
    u32 done = 0;
    out[0] = out[1] = 0.f;
    for (u32 i = 0; i < s_n; i++) {
        const u64 a = s_step[i].from, b = s_step[i].to;
        if (!at_once && a >= till && b > till) break;
        const f32 part = at_once || b <= till ? 1.f : (f32)(till - a) / (f32)(b - a);
        for (int k = 0; k < 2; k++) {
            const f32 w = s_step[i].way[k] * part;
            out[k] += w, s_step[i].way[k] -= w;
        }
        if (part >= 1.f) done++;
        else s_step[i].from = till;
    }
    if (done) memmove(s_step, s_step + done, (s_n - done) * sizeof *s_step), s_n -= done;
}
/* For the log: how unevenly the view turned from picture to picture, and how it would have with every step at once. */
void am_turn_note(const f32 even[2], const f32 raw[2], f32 dt) {
    static f32 last_even, last_raw, time, sum, d_even, d_raw;
    static u32 n;
    const f32 e = even[0], r = raw[0];
    if (e != 0.f && last_even != 0.f && e * last_even > 0.f) sum += fabsf(e), d_even += fabsf(e - last_even), d_raw += fabsf(r - last_raw), n++;
    last_even = e, last_raw = r;
    if ((time += dt) < 10.f) return;
    if (n > 40u) OSK_LOGI("turn: %.0f steps of the mouse a second at most, the view turned %.0f%% more or less from one picture to the next, step by step it had been %.0f%% (%u pictures)",
                          (double)(1e6f / s_every), (double)(100.f * d_even / sum), (double)(100.f * d_raw / sum), (unsigned)n);
    time = sum = d_even = d_raw = 0.f, n = 0;
}
