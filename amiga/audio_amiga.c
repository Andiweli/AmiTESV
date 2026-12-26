/* audio/device.h through ahi.device (48 kHz stereo). Without AHI, or with "ton = 0", the mixer still runs in step with the
 * clock (conversations wait for their voices), only nothing is heard. */
#include "amiga.h"
#include "audio/device.h"
#include "core/log.h"
#include "platform/thread.h"

#include <devices/ahi.h>
#include <exec/io.h>
#include <proto/exec.h>

#define FRAMES 2048u /* 43 ms a buffer, two of them */
static struct MsgPort *s_port;
static struct AHIRequest *s_io[2], *s_prev;
static s16 *s_buf[2];
static u32 s_grain, s_fill, s_cur;
static int s_on, s_failed;

int osk_audio_device_open(u32 grain) {
    s_grain = grain, s_fill = s_cur = 0, s_prev = NULL;
    if (s_failed || !am_setting("ton", 1)) return 0;
    s_failed = 1;
    if (!(s_port = CreateMsgPort())) return 0;
    if ((s_io[0] = (struct AHIRequest *)CreateIORequest(s_port, sizeof *s_io[0]))) {
        s_io[0]->ahir_Version = 4;
        if (!OpenDevice((STRPTR)"ahi.device", 0, (struct IORequest *)s_io[0], 0)) {
            s_io[1] = (struct AHIRequest *)osk_am_malloc(sizeof *s_io[1]);
            s_buf[0] = (s16 *)osk_am_malloc(FRAMES * 4), s_buf[1] = (s16 *)osk_am_malloc(FRAMES * 4);
            if (s_io[1] && s_buf[0] && s_buf[1]) {
                *s_io[1] = *s_io[0];
                s_on = 1, s_failed = 0;
                OSK_LOGI("audio: ahi.device");
                return 0;
            }
            CloseDevice((struct IORequest *)s_io[0]);
        }
        DeleteIORequest((struct IORequest *)s_io[0]);
    }
    DeleteMsgPort(s_port);
    OSK_LOGW("audio: no ahi.device, silent");
    return 0;
}
int osk_audio_device_write(const s16 *buf) {
    if (!s_on) { osk_thread_sleep_us(s_grain * 1000u / 48u); return 0; }
    memcpy(s_buf[s_cur] + s_fill * 2, buf, s_grain * 4);
    if ((s_fill += s_grain) + s_grain <= FRAMES) return 0;
    struct AHIRequest *r = s_io[s_cur];
    r->ahir_Std.io_Message.mn_Node.ln_Pri = 0;
    r->ahir_Std.io_Command = CMD_WRITE;
    r->ahir_Std.io_Data = s_buf[s_cur];
    r->ahir_Std.io_Length = s_fill * 4;
    r->ahir_Std.io_Offset = 0;
    r->ahir_Type = AHIST_S16S;
    r->ahir_Frequency = 48000;
    r->ahir_Volume = 0x10000;
    r->ahir_Position = 0x8000;
    r->ahir_Link = s_prev;
    SendIO((struct IORequest *)r);
    const BYTE failed = s_prev ? WaitIO((struct IORequest *)s_prev) : 0;
    s_prev = r, s_cur ^= 1, s_fill = 0;
    if (failed) { /* AHI refuses at once: without this the thread would never wait again and nothing else would run */
        OSK_LOGW("audio: ahi.device error %d, silent from here on", (int)failed);
        osk_audio_device_close();
        s_failed = 1;
        return 0;
    }
    osk_thread_sleep_us(1); /* a wait of our own: here the thread leaves when the program ends */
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
        WaitIO((struct IORequest *)s_prev);
    }
    CloseDevice((struct IORequest *)s_io[0]);
    DeleteIORequest((struct IORequest *)s_io[0]);
    DeleteMsgPort(s_port);
}
