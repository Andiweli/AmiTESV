/* The screen mode the game opens its screen in. At the first start a requester lists the P96 modes that will do; the choice goes
 * into Settings.txt: "screen = 854x480 0x50011000". Only the size counts there if somebody changes it by hand, the number is for
 * two modes of one size. A Shift key held down at the start brings the requester back, "screen = ask" every time. Where there is
 * nothing to ask (no asl.library, no such mode) the screen is one like the Workbench's. */
#include "amiga.h"
#include <cybergraphx/cybergraphics.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <libraries/asl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <utility/hooks.h>
#include <utility/tagitem.h>
#include <proto/asl.h>
#include <proto/cybergraphics.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/input.h>
#include <proto/intuition.h>

extern struct Library *CyberGfxBase; /* screen_amiga.c */

struct Library *AslBase;
struct Device *InputBase;

/* What the game can draw into (32 bits), and no larger than it can fill at a playable speed. */
static int will_do(ULONG id, ULONG *w, ULONG *h) {
    if (id == (ULONG)INVALID_ID || !IsCyberModeID(id)) return 0;
    const ULONG pf = GetCyberIDAttr(CYBRIDATTR_PIXFMT, id);
    *w = GetCyberIDAttr(CYBRIDATTR_WIDTH, id), *h = GetCyberIDAttr(CYBRIDATTR_HEIGHT, id);
    return (pf == PIXFMT_BGRA32 || pf == PIXFMT_RGBA32) && *w >= 640 && *h >= 360 && *w <= 1920 && *h <= 1200;
}
static int s_passed; /* modes the list got through keep_mode */
static ULONG keep_mode(struct Hook *hook __asm("a0"), ULONG id __asm("a1"), struct ScreenModeRequester *r __asm("a2")) {
    ULONG w, h;
    (void)hook, (void)r;
    if (!will_do(id, &w, &h)) return 0;
    s_passed++;
    return 1;
}
static int s_always; /* "screen = ask": at every start, with the last choice in front */
/* The mode of the last time. P96 may have given its number to another one since: then one of that size. */
static ULONG kept(void) {
    char v[100];
    unsigned long id = 0, w = 0, h = 0;
    ULONG mw, mh;
    if (!am_setting_text("screen", v, sizeof v)) return 0;
    s_always = !strncasecmp(v, "ask", 3);
    if (sscanf(v + (s_always ? 3 : 0), " %lu %*[xX] %lu %lx", &w, &h, &id) < 2) return 0;
    if (id && will_do(id, &mw, &mh) && mw == w && mh == h) return id;
    for (ULONG m = INVALID_ID; (m = NextDisplayInfo(m)) != (ULONG)INVALID_ID;)
        if (will_do(m, &mw, &mh) && mw == w && mh == h) return m;
    am_say("Screen mode: there is none with %lux%lu and 32 bits\n", w, h);
    return 0;
}
static void keep(ULONG id, ULONG w, ULONG h) {
    char v[100];
    snprintf(v, sizeof v, "%s%lux%lu 0x%08lx", s_always ? "ask " : "", (unsigned long)w, (unsigned long)h, (unsigned long)id);
    if (!am_setting_write("screen", v)) am_say("Settings.txt cannot be written: the screen mode is not kept\n");
}
void am_mode_forget(void) { am_setting_write("screen", s_always ? "ask" : "0"); }
static int shift_down(void) {
    struct IOStdReq io;
    memset(&io, 0, sizeof io);
    if (OpenDevice((CONST_STRPTR)"input.device", 0, (struct IORequest *)&io, 0)) return 0;
    InputBase = io.io_Device;
    const UWORD q = PeekQualifier();
    CloseDevice((struct IORequest *)&io);
    return (q & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) != 0;
}
/* 1: *id is the mode; 0: cancelled; -1: nobody could be asked. */
static int ask(ULONG *id) {
    struct Screen *wb;
    ULONG w, h;
    int r = -1, n = 0;
    for (ULONG m = INVALID_ID; (m = NextDisplayInfo(m)) != (ULONG)INVALID_ID;) n += will_do(m, &w, &h);
    am_say("Screen modes to choose from: %d\n", n);
    if (!n) return -1;
    if (!(AslBase = OpenLibrary((CONST_STRPTR)"asl.library", 38))) { am_say("  asl.library cannot be opened\n"); return -1; }
    if ((wb = LockPubScreen(NULL))) {
        struct Hook hook;
        memset(&hook, 0, sizeof hook);
        hook.h_Entry = (ULONG (*)())keep_mode;
        /* as high as its list needs, but no more than 220 */
        const LONG rw = wb->Width < 420 ? wb->Width : 420, line = (wb->Font ? wb->Font->ta_YSize : 8) + 1, most = wb->Height * 3 / 4 < 220 ? wb->Height * 3 / 4 : 220,
                   want = 80 + line * (n < 6 ? 6 : n), rh = want < most ? want : most;
        if (!*id) *id = GetVPModeID(&wb->ViewPort);
        struct ScreenModeRequester *q = (struct ScreenModeRequester *)AllocAslRequestTags(ASL_ScreenModeRequest, ASLSM_Screen, (ULONG)wb, ASLSM_TitleText,
            (ULONG)"AmiTESV: screen mode", ASLSM_PositiveText, (ULONG)"Play", ASLSM_NegativeText, (ULONG)"Cancel", ASLSM_InitialLeftEdge, (wb->Width - rw) / 2,
            ASLSM_InitialTopEdge, (wb->Height - rh) / 2, ASLSM_InitialWidth, rw, ASLSM_InitialHeight, rh, ASLSM_InitialDisplayID, *id, ASLSM_PropertyFlags, 0,
            ASLSM_PropertyMask, 0, ASLSM_MinWidth, 640, ASLSM_MinHeight, 360, ASLSM_MaxDepth, 32, TAG_DONE);
        s_passed = 0;
        for (int all = 0; q;) {
            SetIoErr(0);
            if (AslRequestTags(q, ASLSM_FilterFunc, all ? 0 : (ULONG)&hook, TAG_DONE)) {
                if (will_do(*id = q->sm_DisplayID, &w, &h)) { r = 1; break; }
                DisplayBeep(NULL); /* only from the list of all modes */
            } else if (!s_passed && !all) all = 1; /* AROS calls the filter with a wrong number, and the list stays empty: show everything then */
            else {
                r = IoErr() == ERROR_NO_FREE_STORE ? -1 : 0; /* no memory for its window: go on without it */
                break;
            }
        }
        if (q) FreeAslRequest(q);
        else am_say("  no requester\n");
        UnlockPubScreen(NULL, wb);
    }
    CloseLibrary(AslBase), AslBase = NULL;
    return r;
}
/* Before the start picture and the watch task, for nobody knows how long the player takes. 0: cancelled. */
int am_mode_choose(unsigned long *mode) {
    ULONG id = 0, w = 0, h = 0;
    int r = 1;
    *mode = 0;
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 39);
    CyberGfxBase = OpenLibrary((CONST_STRPTR)"cybergraphics.library", 40);
    if (IntuitionBase && GfxBase && CyberGfxBase) {
        id = kept();
        if (!id || s_always || shift_down()) {
            r = ask(&id);
            if (r > 0) will_do(id, &w, &h), keep(id, w, h);
            else id = 0;
        }
        if (id) will_do(id, &w, &h), am_say("Screen mode: 0x%08lx, %lux%lu\n", (unsigned long)id, (unsigned long)w, (unsigned long)h);
        else am_say(r ? "Screen mode: like the Workbench\n" : "Screen mode: cancelled\n");
        *mode = id;
    }
    if (CyberGfxBase) CloseLibrary(CyberGfxBase), CyberGfxBase = NULL;
    if (GfxBase) CloseLibrary((struct Library *)GfxBase), GfxBase = NULL;
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase), IntuitionBase = NULL;
    return r != 0;
}
