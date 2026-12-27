/* audio/device.h through ahi.device (24 kHz stereo). Without AHI, or with "ton = 0", the mixer still runs in step with the
 * clock (conversations wait for their voices), only nothing is heard. */
#include "amiga.h"
#include "audio/audio.h"
#include "audio/device.h"
#include "core/log.h"
#include "platform/thread.h"

#include <devices/ahi.h>
#include <exec/io.h>
#include <proto/exec.h>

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
    if (!s_on) { osk_thread_sleep_us(s_grain * 1000u / KHZ); return 0; }
    memcpy(s_buf[s_cur] + s_fill * 2, buf, s_grain * 4);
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
    r->ahir_Volume = 0x10000;
    r->ahir_Position = 0x8000;
    r->ahir_Link = late ? NULL : s_prev;
    SendIO((struct IORequest *)r);
    s_late += late;
    if (late) osk_thread_sleep_us(2000); /* no wait below: the game must get on too */
    if (++s_sent % 256u == 0) OSK_LOGI("audio: %u buffers, %u late, %u lost", (unsigned)s_sent, (unsigned)s_late, (unsigned)s_lost);
    if (s_prev && !ended(s_prev)) {
        /* it stays with AHI: new ones take its place */
        OSK_LOGW("audio: ahi.device keeps a buffer, starting anew");
        if (++s_lost > 8u || !fresh()) s_on = 0, s_failed = 1;
        return 0;
    }
    const BYTE failed = s_prev ? WaitIO((struct IORequest *)s_prev) : 0;
    s_prev = r, s_cur ^= 1, s_fill = 0;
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
