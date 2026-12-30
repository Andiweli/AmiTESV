/* audio/device.h through ahi.device (24 kHz stereo). Without AHI, or with "ton = 0", the mixer still runs in step with the
 * clock (conversations wait for their voices), only nothing is heard. */
#include "amiga.h"
#include "audio/audio.h"
#include "audio/device.h"
#include "core/log.h"
#include "core/os.h"
#include "platform/thread.h"

#include <devices/ahi.h>
#include <dos/dos.h>
#include <exec/io.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdlib.h>

/* 85 ms a buffer, two of them. A buffer that comes too late is worse than a gap: AHI then hangs the new request onto one that is
 * just ending, and by its own source (devcommands.c, PlayRequest) such a request may never come back. So there is time to
 * spare, a finished request is never linked to, and no wait here is without an end. */
#define FRAMES 2048u
#define KHZ (OSK_AUDIO_RATE / 1000u)
static struct MsgPort *s_port;
static struct AHIRequest *s_io[2], *s_prev, *s_first;
static s16 *s_buf[2];
static u32 s_grain, s_fill, s_cur, s_late, s_sent, s_lost;
static int s_on, s_failed;
int osk_am_swap_sides;    /* the player's switch "Swap Audio L/R" */
static int s_sides;       /* 1 = the driver has left and right the other way round */
static int s_half;        /* half a step of what the driver can play: 128 with 8 bits, 2 with 14 */
static u32 s_volume = 0x10000, s_again;
static s32 s_low, s_high; /* the lowest and the highest sample since the last line in the log */

/* The mode AHI's preferences give unit 0, which is ours; 0 = they don't say. */
static u32 unit_mode(void) {
    static u8 b[2048];
    const BPTR f = Open((CONST_STRPTR)"ENV:Sys/ahi.prefs", MODE_OLDFILE);
    const s32 n = f ? Read(f, b, sizeof b) : 0;
    if (f) Close(f);
    for (s32 at = 12; at + 16 <= n && !memcmp(b, "FORM", 4);) { /* an IFF file: chunks of a name, a length and that many bytes */
        const u32 size = *(const u32 *)(const void *)(b + at + 4);
        if (!memcmp(b + at, "AHIU", 4) && size >= 8 && b[at + 8] == 0) return *(const u32 *)(const void *)(b + at + 12);
        if (size > sizeof b) break;
        at += 8 + (s32)((size + 1) & ~1u);
    }
    return 0;
}
/* Which side is which. AHI's driver for Paula (its modes are 0002xxxx) puts left on the channels 1 and 2 and right on 0 and 3. The
 * Amiga's connectors have it the other way round, and so does nearly every other program. ENV:AHIpaulaSwapChannels = 1 tells the
 * driver to change them; whoever has that set hears it right already. Other drivers are taken at their word. The mode's bits are
 * for the log: with 8 of them everything quiet turns into a rustle and a crackle. */
static void sides(void *ahi) {
    char name[80] = "", env[8] = "";
    s32 bits = 0;
    u32 mode = unit_mode();
    if (!mode || mode == AHI_INVALID_ID) {
        const u32 tags[] = {AHIDB_Realtime, 1, TAG_DONE}; /* as AHI itself does then (device.c, ReadConfig) */
        mode = ahi_best(ahi, (struct TagItem *)(void *)tags);
    }
    const u32 ask[] = {AHIDB_BufferLen, sizeof name, AHIDB_Name, (u32)name, AHIDB_Bits, (u32)&bits, TAG_DONE};
    ahi_attrs(ahi, mode, (struct TagItem *)(void *)ask);
    const int paula = mode >> 16 == 2u;
    s_sides = paula && !(GetVar((CONST_STRPTR)"AHIpaulaSwapChannels", (STRPTR)env, sizeof env, 0) > 0 && atoi(env));
    /* Paula's few bits. AHI pans a sound in the middle with half its volume to each side, so one bit of them stays unused; twice the
     * volume gives every side what we send and no more. And the driver cuts the lower bits off instead of rounding: the
     * quietest sound around zero then jumps between 0 and -1 all the time, which is a rustle louder than the sound itself. */
    s_half = paula && bits > 1 && bits < 16 ? 1 << (15 - bits) : 0;
    s_volume = paula && mode != 0x00020018u ? 0x20000 : 0x10000; /* 18: Paula plays the sound without any mixing */
    OSK_LOGI("audio: mode %08x \"%s\", %d bits%s%s", (unsigned)mode, name, (int)bits, s_sides ? ", left and right changed" : "",
             bits > 0 && bits < 14 ? " (quiet sounds rustle and crackle: choose a mode with 14 or more for unit 0 in AHI's preferences)" : "");
}

/* The film's sound (film_amiga.c). The mixer's thread is the only one that touches these while there is any. */
static const s16 *volatile s_film;
static u32 s_film_n, s_film_at;
static u64 s_film_heard;
static volatile int s_film_begun;
static s32 s_film_loud;            /* 256 = as it is */
static volatile int s_film_stop;   /* fades out within a buffer, so that it doesn't click */
int am_film_sound(const s16 *lr, u32 frames, f32 volume) {
    if (frames) {
        s_film_n = frames, s_film_at = 0, s_film_begun = 0, s_film_stop = 0;
        s_film_loud = (s32)(volume * 256.f + 0.5f);
        s_film = lr;
        return 1;
    }
    s_film_stop = 1;
    for (int i = 0; s_film && i < 250; i++) osk_thread_sleep_us(2000);
    s_film_begun = 0;
    return !s_film;
}
u64 am_film_heard(void) { return s_film_begun ? s_film_heard : 0; }
static void film_mix(s16 *to, u32 other) {
    const s16 *f = s_film;
    if (!s_film_begun) {
        s_film_heard = osk_os_time_us() + (s_on ? (FRAMES + s_fill) * 1000u / KHZ : 0); /* a buffer is before this one */
        s_film_begun = 1;
    }
    for (u32 i = 0; i < s_grain; i++) {
        if (s_film_at + i >= s_film_n) break;
        const s32 loud = s_film_stop ? s_film_loud * (s32)(s_grain - i) / (s32)s_grain : s_film_loud;
        for (u32 k = 0; k < 2; k++) {
            const s32 v = to[i * 2 + k] + (f[(s_film_at + i) * 2 + (k ^ other)] * loud >> 8);
            to[i * 2 + k] = (s16)(v > 32767 - s_half ? 32767 - s_half : v < -32768 ? -32768 : v);
        }
    }
    if (s_film_stop || (s_film_at += s_grain) >= s_film_n) s_film = NULL;
}

static int fresh(void) { /* two requests and their buffers */
    for (int i = 0; i < 2; i++) {
        s_io[i] = (struct AHIRequest *)osk_am_malloc(sizeof *s_io[i]);
        s_buf[i] = (s16 *)osk_am_malloc(FRAMES * 4);
        if (!s_io[i] || !s_buf[i]) return 0;
        *s_io[i] = *s_first;
    }
    s_prev = NULL, s_cur = s_fill = 0;
    return 1;
}
int osk_audio_device_open(u32 grain) {
    s_grain = grain, s_fill = s_cur = 0, s_prev = NULL;
    if (s_failed || !am_setting("sound", 1)) return 0;
    s_failed = 1;
    if (!(s_port = CreateMsgPort())) return 0;
    if ((s_first = (struct AHIRequest *)CreateIORequest(s_port, sizeof *s_first))) {
        s_first->ahir_Version = 4;
        if (!OpenDevice((STRPTR)"ahi.device", 0, (struct IORequest *)s_first, 0)) {
            if (fresh()) {
                s_on = 1, s_failed = 0;
                OSK_LOGI("audio: ahi.device, %u ms a buffer", (unsigned)(FRAMES / KHZ));
                sides(s_first->ahir_Std.io_Device);
                return 0;
            }
            CloseDevice((struct IORequest *)s_first);
        }
        DeleteIORequest((struct IORequest *)s_first);
    }
    DeleteMsgPort(s_port);
    OSK_LOGW("audio: no ahi.device, silent");
    return 0;
}
/* waits for a request, but not for ever */
static int ended(struct AHIRequest *r) {
    for (int i = 0; !CheckIO((struct IORequest *)r); i++) { /* an older answer may have left the port's signal */
        if (i == 4) return 0;
        am_wait(1ul << s_port->mp_SigBit, 1000000u); /* here the thread leaves when the program ends */
    }
    return 1;
}
int osk_audio_device_write(const s16 *buf) {
    static s16 none[4096];
    if (!s_on) {
        if (s_film && s_grain <= sizeof none / 4) film_mix(none, 0); /* the film's clock */
        osk_thread_sleep_us(s_grain * 1000u / KHZ);
        return 0;
    }
    s16 *to = s_buf[s_cur] + s_fill * 2;
    const u32 other = s_sides != osk_am_swap_sides;
    for (u32 i = 0; i < s_grain * 2; i++) {
        const s32 v = buf[i ^ other];
        if (v < s_low) s_low = v;
        if (v > s_high) s_high = v;
        to[i] = (s16)(v > 32767 - s_half ? 32767 : v + s_half);
    }
    if (s_film) film_mix(to, other);
    if ((s_fill += s_grain) + s_grain <= FRAMES) return 0;
    struct AHIRequest *r = s_io[s_cur];
    const int late = s_prev && CheckIO((struct IORequest *)s_prev);
    r->ahir_Std.io_Message.mn_Node.ln_Pri = 0;
    r->ahir_Std.io_Command = CMD_WRITE;
    r->ahir_Std.io_Data = s_buf[s_cur];
    r->ahir_Std.io_Length = s_fill * 4;
    r->ahir_Std.io_Offset = 0;
    r->ahir_Type = AHIST_S16S;
    r->ahir_Frequency = OSK_AUDIO_RATE;
    r->ahir_Volume = s_volume;
    r->ahir_Position = 0x8000;
    r->ahir_Link = late ? NULL : s_prev;
    SendIO((struct IORequest *)r);
    s_late += late;
    if (late) osk_thread_sleep_us(2000); /* no wait below: the game must get on too */
    if (++s_sent % 256u == 0) {
        OSK_LOGI("audio: %u buffers, %u late, %u lost, samples from %d to %d", (unsigned)s_sent, (unsigned)s_late, (unsigned)s_lost, (int)s_low, (int)s_high);
        s_low = s_high = 0;
    }
    if (s_prev && !ended(s_prev)) {
        /* it stays with AHI: new ones take its place */
        OSK_LOGW("audio: ahi.device keeps a buffer, starting anew");
        if (++s_lost > 8u || !fresh()) s_on = 0, s_failed = 1;
        return 0;
    }
    const BYTE failed = s_prev ? WaitIO((struct IORequest *)s_prev) : 0;
    s_prev = r, s_cur ^= 1, s_fill = 0;
    if (failed && s_volume > 0x10000u) s_volume = 0x10000, s_again = 2; /* more than full is beyond the manual: then without it */
    if (failed && s_again) { s_again--; return 0; }
    if (failed) { /* AHI refuses at once: without this the thread would never wait again and nothing else would run */
        OSK_LOGW("audio: ahi.device error %d, silent from here on", (int)failed);
        osk_audio_device_close();
        s_failed = 1;
        return 0;
    }
    return 0;
}
void osk_audio_device_close(void) {
    if (!s_on) return;
    s_on = 0;
    if (s_port->mp_SigTask != FindTask(NULL)) { /* the mixer is gone already: the main task tidies up at the end */
        s_port->mp_SigBit = (UBYTE)AllocSignal(-1);
        s_port->mp_SigTask = FindTask(NULL);
    }
    if (s_prev) {
        if (!CheckIO((struct IORequest *)s_prev)) AbortIO((struct IORequest *)s_prev);
        for (int i = 0; i < 25 && !CheckIO((struct IORequest *)s_prev); i++) osk_thread_sleep_us(20000);
        if (!CheckIO((struct IORequest *)s_prev)) return; /* closing the device now would take its memory from under it */
        WaitIO((struct IORequest *)s_prev);
    }
    CloseDevice((struct IORequest *)s_first);
    DeleteIORequest((struct IORequest *)s_first);
    DeleteMsgPort(s_port);
}
