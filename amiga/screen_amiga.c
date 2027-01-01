/* A screen of our own with a borderless window over all of it and an ogles3 context in that window; the EGL calls of
 * gles_core.c end here. The mode is the one the player chose (mode_amiga.c), else that of the Workbench: the monitor shows it for certain. */
#define OSK_AMIGA_SCREEN
#include "amiga.h"
#include "png_amiga.h"
#include "core/log.h"
#include "save/save.h"
#include "ui/ui.h"
#include <EGL/egl.h>
#ifdef OSK_AMIGA_NULLGL
#include "test/nullgl.h"
#else
#include <proto/ogles3.h>
#endif
#include <android/native_window.h>
#include <cybergraphx/cybergraphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <intuition/intuition.h>
#include <proto/cybergraphics.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#ifdef OSK_AMIGA_NULLGL
#include "test/nullgl.h"
/* the emulator has no such library: every fourth pixel in one of the Workbench's colours */
#undef WritePixelArray
#define WritePixelArray(p, sx, sy, mod, rp, x, y, w, h, fmt) \
    for (int j_ = 0; j_ < (h); j_ += 4) for (int i_ = 0; i_ < (w); i_ += 4) \
        SetAPen(rp, (p)[((sy) + j_) * (mod) + ((sx) + i_) * 3] > 100 ? 2 : 1), RectFill(rp, (x) + i_, (y) + j_, (x) + i_ + 2, (y) + j_ + 2)
#else
#include <proto/ogles3.h>
#endif

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct Library *CyberGfxBase;
static struct Screen *s_scr;
static struct Window *s_win;
static void *s_ctx;
static struct BitMap *s_keep; /* see osk_am_screen */
static UWORD *s_pointer;
static int s_gl, s_w, s_h, s_vx, s_vy, s_vw, s_vh;
float osk_am_part[2] = {1.f, 1.f}; /* engine/gfx/gfx_screen.h */
static int s_off; /* drawing into a framebuffer object of the game picture's size */
int osk_am_vsync, osk_am_msaa; /* what the context has now */

struct Window *am_window(void) { return s_win; }

/* Splash.png in a small window in the middle of the Workbench while the game loads: our own screen stays behind it till the
 * first picture is drawn. No file, no picture; "splash = 0" in Settings.txt: our screen comes first, black. */
static struct Window *s_splash;
static int s_front; /* our screen is before the Workbench */
static void splash_open(void) {
    char name[300];
    if (!am_setting("splash", 1)) return;
    snprintf(name, sizeof name, "%sSplash.png", am_home());
    FILE *f = fopen(name, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    rewind(f);
    unsigned char *file = n > 0 && n < 8 << 20 ? malloc((size_t)n) : NULL, *p = NULL;
    int w = 0, h = 0;
    if (file && fread(file, 1, (size_t)n, f) == (size_t)n) p = am_png(file, n, &w, &h);
    fclose(f), free(file);
    if (!p) { am_say("  Splash.png cannot be read\n"); return; }
    struct Screen *wb = LockPubScreen(NULL);
    if (wb) { /* larger than the screen: its middle */
        const int cw = w < wb->Width ? w : wb->Width, ch = h < wb->Height ? h : wb->Height;
#ifndef OSK_AMIGA_NULLGL
        if (GetCyberMapAttr(wb->RastPort.BitMap, CYBRMATTR_ISCYBERGFX))
#endif
        s_splash = OpenWindowTags(NULL, WA_PubScreen, (ULONG)wb, WA_Left, (wb->Width - cw) / 2, WA_Top, (wb->Height - ch) / 2, WA_Width, cw,
                                  WA_Height, ch, WA_Borderless, TRUE, WA_Activate, FALSE, WA_SmartRefresh, TRUE, WA_RMBTrap, TRUE,
                                  WA_NoCareRefresh, TRUE, TAG_DONE);
        if (s_splash) {
            WritePixelArray(p, (UWORD)((w - cw) / 2), (UWORD)((h - ch) / 2), (UWORD)(w * 3), s_splash->RPort, 0, 0, (UWORD)cw, (UWORD)ch, RECTFMT_RGB);
            am_say("  start picture %dx%d\n", w, h);
        }
        UnlockPubScreen(NULL, wb);
    }
    free(p);
}
void am_splash_close(void) {
    if (s_splash) CloseWindow(s_splash);
    s_splash = NULL;
}
static void clear_pictures(void) {
    glClearColor(0, 0, 0, 1);
    for (int i = 0; i < 3; i++) { glClear(GL_COLOR_BUFFER_BIT); aglSwapBuffers(); }
}

static int fits(ULONG pf) { return pf == PIXFMT_BGRA32 || pf == PIXFMT_RGBA32; } /* what ogles3 can draw into */
static int usable(struct Screen *s) {
#ifdef OSK_AMIGA_NULLGL
    return s != NULL;
#endif
    struct BitMap *bm = s->RastPort.BitMap;
    ULONG pf = 99, bpr = 0;
    if (!GetCyberMapAttr(bm, CYBRMATTR_ISCYBERGFX)) { am_say("    not an RTG bitmap\n"); return 0; }
    APTR l = LockBitMapTags(bm, LBMI_PIXFMT, (ULONG)&pf, LBMI_BYTESPERROW, (ULONG)&bpr, TAG_DONE);
    if (l) UnLockBitMap(l);
    am_say("    screen %dx%d, format %ld, row %lu\n", s->Width, s->Height, (long)pf, (unsigned long)bpr);
    return l && fits(pf) && bpr >= (ULONG)s->Width * 4;
}
/* The program is linked with the first release's import library, so that every ogles3.library will do, also the one an older
 * package brought. That one takes what is installed first, however old: a newer copy in our folder libs is put into memory
 * before it looks, and then it finds that one. */
#ifndef OSK_AMIGA_NULLGL
#define OWN_GL "PROGDIR:libs/ogles3.library"
#define SWAP_BEHAVIOR (OGLES3_CCT_PISTORM_MIN + 7) /* release 1.0.2 and later; older ones ignore it and keep the picture anyway */
#define SWAP_PRESERVED 0x3094
#define SWAP_DESTROYED 0x3095
#define SCREEN_BUFFERS (OGLES3_CCT_PISTORM_MIN + 8) /* release 1.0.3 and later; older ones ignore it */
#define ONE_TASK (OGLES3_CCT_PISTORM_MIN + 9) /* release 1.1: no semaphore at every call only because two contexts share */
static ULONG gl_file(const char *path) { /* version << 16 | revision */
    static const char tag[] = "$VER: ogles3.library ";
    char b[1024];
    unsigned v = 0, r = 0;
    BPTR f = Open((CONST_STRPTR)path, MODE_OLDFILE);
    const LONG n = f ? Read(f, b, sizeof b - 1) : 0;
    if (f) Close(f);
    for (LONG i = 0; i + (LONG)sizeof tag < n; i++)
        if (!memcmp(b + i, tag, sizeof tag - 1)) { b[n] = 0; sscanf(b + i + sizeof tag - 1, "%u.%u", &v, &r); break; }
    return (ULONG)v << 16 | r;
}
static struct Library *own_gl(void) {
    const ULONG own = gl_file(OWN_GL);
    ULONG there = 0;
    if (!own) return NULL;
    Forbid();
    struct Library *l = (struct Library *)FindName(&SysBase->LibList, (CONST_STRPTR)"ogles3.library");
    if (l) there = (ULONG)l->lib_Version << 16 | l->lib_Revision;
    Permit();
    if (!there) there = gl_file("LIBS:ogles3.library");
    if (own <= there) return NULL;
    Forbid(); /* one of a name in memory: the older one goes, unless a program uses it */
    l = (struct Library *)FindName(&SysBase->LibList, (CONST_STRPTR)"ogles3.library");
    if (l && !l->lib_OpenCnt) RemLibrary(l);
    Permit();
    return OpenLibrary((CONST_STRPTR)OWN_GL, 0);
}
static int gl_open(void) {
    struct Library *own = own_gl();
    const int ok = OGLES3Open() != 0;
    if (own) CloseLibrary(own);
    return ok;
}
#else
#define SWAP_BEHAVIOR TAG_IGNORE
#define SWAP_PRESERVED 0
#define SWAP_DESTROYED 0
#define SCREEN_BUFFERS TAG_IGNORE
#define ONE_TASK TAG_IGNORE
static int gl_open(void) { return OGLES3Open() != 0; }
#endif

/* The two settings the context is made with, long before the game reads its settings. */
static void look_up_settings(void) {
    enum { CAP = 64 << 10 };
    u8 *b = (u8 *)malloc(CAP);
    const s64 n = b ? osk_save_read_file("ux0:data/opensk/saves/settings.oss", b, CAP) : -1;
    OskSaveImage img;
    OskUiSettings s;
    u32 have = 0;
    const void *p = n > 0 && osk_save_parse(b, (u32)n, &img) == OSK_OK ? osk_save_find(&img, OSK_UI_SETTINGS_CHUNK, &have, NULL) : NULL;
    memset(&s, 0, sizeof s);
    if (p) memcpy(&s, p, have < sizeof s ? have : sizeof s); /* a file from before them: both off */
    free(b);
    osk_am_vsync = s.vsync != 0, osk_am_msaa = s.edges == 2;
    am_say("V-Sync: %s, MSAA: %s\n", osk_am_vsync ? "on" : "off", osk_am_msaa ? "4x" : "off");
}
/* The driver's version, for V-Sync: VideoCore.card before 2.0 has no interrupt for the blank, so rtg.library lets the processor
 * spin in WaitVerticalSync() at every flip, and a picture takes whole refreshes (20, 30 or 60 a second at 60 Hz) in spite of
 * the three pictures. 2.0 sleeps, with gic400.library 1.3 or newer (Emu68 has it). RGB2RTG's card does from 1.20 on. */
static void say_card(void) {
    static const char *const names[] = {"VideoCore.card", "gic400.library"};
    ULONG v[2] = {0, 0};
    Forbid();
    for (int i = 0; i < 2; i++) {
        const struct Library *l = (struct Library *)FindName(&SysBase->LibList, (CONST_STRPTR)names[i]);
        if (!l) continue;
        v[i] = (ULONG)l->lib_Version << 16 | l->lib_Revision;
        for (const char *t = (const char *)l->lib_IdString; t && *t; t++) { /* 2.0 calls itself 1.0 but for its text, "VideoCore 2.0 (...)" */
            char *e;
            if (*t != ' ' || t[1] < '0' || t[1] > '9') continue;
            const ULONG ver = strtoul(t + 1, &e, 10), rev = *e == '.' ? strtoul(e + 1, NULL, 10) : 0;
            if ((ver << 16 | rev) > v[i] && ver < 100) v[i] = ver << 16 | rev;
            break;
        }
    }
    Permit();
    for (int i = 0; i < 2; i++)
        if (v[i]) am_say("%s %lu.%lu\n", names[i], (unsigned long)(v[i] >> 16), (unsigned long)(v[i] & 0xFFFF));
    if (osk_am_vsync && v[0] && (v[0] < (1ul << 16 | 20) || v[1] < (1ul << 16 | 3)))
        am_say("  V-Sync costs much frame rate with these: VideoCore.card 2.0 and gic400.library 1.3 or newer are better\n");
}
/* V-Sync: the GPU draws into one of three pictures that are out of sight, and the display changes to it between two of its own:
 * no tearing, and nobody waits as long as the game is slower than the display. OGLES3_CCT_VSYNC would let the processor wait. */
static void *new_context(ULONG *err, ULONG *w, ULONG *h, int vsync, int msaa, void *share) {
    return aglCreateContextTags2(err, OGLES3_CCT_WINDOW, (ULONG)s_win, OGLES3_CCT_DEPTH, 24, OGLES3_CCT_STENCIL, 8, OGLES3_CCT_PISTORM_MSAA, msaa ? 4 : 0,
                                 OGLES3_CCT_PISTORM_ES_VERSION, 20, OGLES3_CCT_VSYNC, FALSE, vsync ? SCREEN_BUFFERS : TAG_IGNORE, 3,
                                 /* with one picture the black bars are drawn once; three would each have to be copied to the next */
                                 SWAP_BEHAVIOR, vsync ? SWAP_DESTROYED : SWAP_PRESERVED,
                                 ONE_TASK, TRUE, share ? OGLES3_CCT_SHARE_WITH : TAG_IGNORE, (ULONG)share,
                                 OGLES3_CCT_GET_WIDTH, (ULONG)w, OGLES3_CCT_GET_HEIGHT, (ULONG)h, TAG_DONE);
}
static int try_mode(ULONG id, ULONG depth) { /* id 0: like the Workbench */
    ULONG err = 0, w = 0, h = 0;
    s_front = s_splash == NULL;
    am_console(0);
    am_say("  1 opening the screen\n");
    s_scr = OpenScreenTags(NULL, id ? SA_DisplayID : SA_LikeWorkbench, id ? id : TRUE, id ? SA_Depth : TAG_IGNORE, depth, SA_Type, CUSTOMSCREEN,
                           id ? SA_Width : TAG_IGNORE, id ? GetCyberIDAttr(CYBRIDATTR_WIDTH, id) : 0, id ? SA_Height : TAG_IGNORE, id ? GetCyberIDAttr(CYBRIDATTR_HEIGHT, id) : 0,
                           SA_ShowTitle, FALSE, SA_Quiet, TRUE, SA_Behind, s_splash != NULL, SA_Draggable, FALSE, SA_ErrorCode, (ULONG)&err, TAG_DONE);
    if (!s_scr) { am_console(1); am_say("    cannot be opened (error %lu)\n", (unsigned long)err); return 0; }
    am_say("  2 open, mode 0x%08lx\n", (unsigned long)GetVPModeID(&s_scr->ViewPort));
    SetRGB32(&s_scr->ViewPort, 0, 0, 0, 0);
    int ok = usable(s_scr);
    if (!ok) { ScreenToFront(s_scr); s_front = 1; Delay(50); ok = usable(s_scr); }
    if (ok) am_say("  3 opening the window\n");
    if (ok) s_win = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s_scr, WA_Left, 0, WA_Top, 0, WA_Width, s_scr->Width, WA_Height, s_scr->Height,
                                   WA_Borderless, TRUE, WA_Backdrop, TRUE, WA_Activate, s_front, WA_RMBTrap, TRUE, WA_ReportMouse, TRUE,
                                   WA_MouseQueue, 250, /* they are steps, not places: with the usual 5 the sixth of a slow picture was lost */
                                   WA_IDCMP, IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_DELTAMOVE | IDCMP_INACTIVEWINDOW, TAG_DONE);
    if (s_win) {
        am_say("  4 starting OpenGL\n");
        for (int again = 0; again < 2 && !s_ctx; again++) {
            if (again && s_front) break;
            if (again) ScreenToFront(s_scr), ActivateWindow(s_win), s_front = 1, Delay(50); /* not while it is behind the Workbench, then */
            s_ctx = new_context(&err, &w, &h, osk_am_vsync, osk_am_msaa, NULL);
            if (s_ctx || (!osk_am_vsync && !osk_am_msaa)) continue;
            am_say("    not with V-Sync or MSAA: error %lu\n", (unsigned long)err);
            s_ctx = new_context(&err, &w, &h, 0, 0, NULL);
            if (s_ctx) osk_am_vsync = osk_am_msaa = 0;
        }
#ifdef OSK_AMIGA_NULLGL
        w = 960, h = 544;
#endif
        if (s_ctx) { s_w = (int)w, s_h = (int)h; return 1; }
        am_say("    OpenGL: error %lu\n", (unsigned long)err);
        CloseWindow(s_win);
        s_win = NULL;
    }
    CloseScreen(s_scr);
    s_scr = NULL;
    am_console(1);
    return 0;
}
static int open_screen(ULONG chosen) {
    ULONG id, best[6], score[6], ww = 0, wh = 0;
    int n = 0, i, j;
    struct Screen *wb = LockPubScreen(NULL);
    if (wb) { ww = (ULONG)wb->Width, wh = (ULONG)wb->Height; UnlockPubScreen(NULL, wb); }
    am_say("Workbench: %lux%lu\n", (unsigned long)ww, (unsigned long)wh);
    if (chosen) {
        if (try_mode(chosen, 24) || try_mode(chosen, 32)) return 1;
        am_mode_forget();
    }
    if (try_mode(0, 0)) return 1;
    for (id = INVALID_ID; (id = NextDisplayInfo(id)) != INVALID_ID;) { /* others: the closest below the Workbench's size first */
        if (!IsCyberModeID(id) || !fits(GetCyberIDAttr(CYBRIDATTR_PIXFMT, id))) continue;
        const ULONG w = GetCyberIDAttr(CYBRIDATTR_WIDTH, id), h = GetCyberIDAttr(CYBRIDATTR_HEIGHT, id);
        if (w < 640 || h < 360 || w > 1920 || h > 1200) continue;
        const ULONG s = w == ww && h == wh ? 0 : w <= ww && h <= wh ? 10000000UL - w * h : 10000000UL + w * h;
        for (i = 0; i < n && score[i] <= s; i++) {}
        if (i > 5) continue;
        for (j = n < 6 ? n++ : 5; j > i; j--) best[j] = best[j - 1], score[j] = score[j - 1];
        best[i] = id, score[i] = s;
    }
    for (i = 0; i < n && i < 3; i++) {
        am_say("Mode 0x%08lx\n", (unsigned long)best[i]);
        if (try_mode(best[i], 24) || try_mode(best[i], 32)) return 1;
    }
    return 0;
}

static int bars(void) { return s_vw != s_w || s_vh != s_h; }
static void draw_bars(void) { /* into this picture: each of the three needs its own */
    glClearColor(0, 0, 0, 1);
    if (s_vx) {
        glScissor(0, 0, s_vx, s_h), glClear(GL_COLOR_BUFFER_BIT);
        glScissor(s_vx + s_vw, 0, s_w - s_vx - s_vw, s_h), glClear(GL_COLOR_BUFFER_BIT);
    }
    if (s_vy) {
        glScissor(0, 0, s_w, s_vy), glClear(GL_COLOR_BUFFER_BIT);
        glScissor(0, s_vy + s_vh, s_w, s_h - s_vy - s_vh), glClear(GL_COLOR_BUFFER_BIT);
    }
    glScissor(s_vx, s_vy, s_vw, s_vh);
}
static void free_keep(void) { if (s_keep) FreeBitMap(s_keep); s_keep = NULL; }
static void step(const char *what) { OSK_LOGI("screen: %s", what); osk_log_flush(); } /* a crash in here shows where */
/* V-Sync or MSAA switched on or off in the game. Both are the context's from its birth, so there is a new one, which takes over
 * all textures, buffers and programs. In between a third one keeps them, which draws nowhere: the old one has to be gone
 * first, for with V-Sync the screen may show one of the pictures that go with it. 1: done, and the new context knows no state
 * yet; 2: likewise, but the library refused the change; 0: nothing to do; -1: not possible, all is as before. */
int osk_am_screen(int vsync, int msaa) {
    ULONG err = 0, w = 0, h = 0;
    if (vsync == osk_am_vsync && msaa == osk_am_msaa) return 0;
    step("a new context is wanted");
    struct BitMap *const like = s_win->RPort->BitMap;
    s_keep = AllocBitMap(64, 64, GetBitMapAttr(like, BMA_DEPTH), BMF_DISPLAYABLE | BMF_MINPLANES, like);
    glFinish();
    void *const keep = s_keep ? aglCreateContextTags2(&err, OGLES3_CCT_BITMAP, (ULONG)s_keep, OGLES3_CCT_SHARE_WITH, (ULONG)s_ctx, ONE_TASK, TRUE,
                                                  OGLES3_CCT_PISTORM_MSAA, 0, OGLES3_CCT_PISTORM_ES_VERSION, 20, TAG_DONE) : NULL;
    if (!keep) {
        OSK_LOGE("screen: no context to keep the objects (%s, error %lu)", s_keep ? "bitmap made" : "no bitmap", (unsigned long)err);
        free_keep();
        return -1;
    }
    aglMakeCurrent(keep);
    step("objects kept");
    aglDestroyContext(s_ctx);
    step("old one gone");
    s_ctx = new_context(&err, &w, &h, vsync, msaa, keep);
    const int ok = s_ctx != NULL;
    if (ok) osk_am_vsync = vsync, osk_am_msaa = msaa;
    else {
        OSK_LOGE("screen: refused, error %lu", (unsigned long)err);
        s_ctx = new_context(&err, &w, &h, osk_am_vsync, osk_am_msaa, keep);
        if (!s_ctx) s_ctx = new_context(&err, &w, &h, osk_am_vsync = 0, osk_am_msaa = 0, keep);
        if (!s_ctx) {
            s_ctx = keep;
            am_screen_close();
            am_fail("The screen could not be set up again.\nPlease start the game again.");
            osk_android_exit(20);
        }
    }
    aglMakeCurrent(s_ctx);
    aglDestroyContext(keep);
    free_keep();
    s_off = 0;
    if (bars()) {
        clear_pictures();
        glEnable(GL_SCISSOR_TEST);
        glScissor(s_vx, s_vy, s_vw, s_vh);
    }
    osk_am_viewport(0, 0, s_vw, s_vh);
    OSK_LOGI("screen: V-Sync %s, MSAA %s", osk_am_vsync ? "on" : "off", osk_am_msaa ? "4x" : "off");
    return ok ? 1 : 2;
}
int am_screen_open(ULONG mode) {
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    CyberGfxBase = OpenLibrary((STRPTR)"cybergraphics.library", 40);
#ifdef OSK_AMIGA_NULLGL
    if (!IntuitionBase || !GfxBase) return 0;
#else
    if (!IntuitionBase || !GfxBase || !CyberGfxBase) { am_fail("cybergraphics.library is missing (Picasso96 / RTG)."); return 0; }
#endif
    if (!(s_gl = gl_open())) { am_fail("ogles3.library is missing: it must be in LIBS:\nor in the folder libs next to the program."); return 0; }
    look_up_settings();
    say_card();
    splash_open();
    if (!open_screen(mode)) {
        am_splash_close();
        am_fail("There is no suitable RTG screen mode\nwith 32 bit colours.");
        return 0;
    }
    am_say("  5 OpenGL is running, %dx%d\n", s_w, s_h);
    aglMakeCurrent(s_ctx);
    s_vw = s_w, s_vh = s_h; /* the 16:9 area: all of a 16:9 screen */
    if (s_w * 9 > s_h * 16 * 102 / 100) s_vw = s_h * 16 / 9;
    else if (s_w * 9 < s_h * 16 * 98 / 100) s_vh = s_w * 9 / 16;
    if (!am_setting("bars", 0)) { /* the world fills other shapes too and only the interface keeps to that area; else all does, with black bars */
        osk_am_part[0] = (float)s_vw / (float)s_w, osk_am_part[1] = (float)s_vh / (float)s_h;
        s_vw = s_w, s_vh = s_h;
    }
    s_vx = (s_w - s_vw) / 2, s_vy = (s_h - s_vh) / 2;
    if (s_front) {
        am_splash_close();
        clear_pictures();
        am_say("  6 first pictures shown\n");
    }
    if ((s_pointer = (UWORD *)AllocMem(16, MEMF_CHIP | MEMF_CLEAR))) SetPointer(s_win, s_pointer, 1, 16, 0, 0);
    if (bars()) { glEnable(GL_SCISSOR_TEST); glScissor(s_vx, s_vy, s_vw, s_vh); }
    am_say("%s, %s\nScreen %dx%d, game picture %dx%d\n", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION), s_w, s_h, s_vw, s_vh);
    am_say("  7 loading the game (continued in Saves/log.txt)\n");
    return 1;
}
void am_screen_close(void) {
    am_splash_close();
    if (s_ctx) { glFinish(); aglDestroyContext(s_ctx); s_ctx = NULL; }
    free_keep();
    if (s_win) {
        struct Message *m;
        ClearPointer(s_win);
        while ((m = GetMsg(s_win->UserPort))) ReplyMsg(m);
        CloseWindow(s_win);
        s_win = NULL;
    }
    if (s_scr) CloseScreen(s_scr), s_scr = NULL;
    am_console(1);
    if (s_pointer) FreeMem(s_pointer, 16), s_pointer = NULL;
    if (s_gl) OGLES3Close(), s_gl = 0;
    if (CyberGfxBase) CloseLibrary(CyberGfxBase), CyberGfxBase = NULL;
    if (GfxBase) CloseLibrary((struct Library *)GfxBase), GfxBase = NULL;
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase), IntuitionBase = NULL;
}

void osk_am_viewport(int x, int y, int w, int h) { glViewport(s_off ? x : s_vx + x, s_off ? y : s_vy + y, w, h); }
void osk_am_target(unsigned fbo) { /* what is drawn next goes into this framebuffer object, as large as the game's picture; 0: the screen */
    s_off = fbo != 0;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    if (bars()) {
        if (fbo) glDisable(GL_SCISSOR_TEST);
        else glEnable(GL_SCISSOR_TEST);
    }
    osk_am_viewport(0, 0, s_vw, s_vh);
}
void osk_am_read_pixels(int x, int y, int w, int h, unsigned format, unsigned type, void *p) { glReadPixels(s_off ? x : s_vx + x, s_off ? y : s_vy + y, w, h, format, type, p); }

/* ---- EGL ---- */
#define ONE ((void *)1)
EGLDisplay eglGetDisplay(EGLNativeDisplayType d) { (void)d; return ONE; }
EGLBoolean eglInitialize(EGLDisplay d, EGLint *a, EGLint *b) { (void)d; (void)a; (void)b; return s_ctx != NULL; }
EGLBoolean eglChooseConfig(EGLDisplay d, const EGLint *want, EGLConfig *c, EGLint n, EGLint *out) {
    (void)d; (void)want; (void)n;
    c[0] = ONE, *out = 1;
    return 1;
}
EGLBoolean eglGetConfigAttrib(EGLDisplay d, EGLConfig c, EGLint a, EGLint *v) {
    (void)d; (void)c;
    *v = a == EGL_DEPTH_SIZE ? 24 : a == EGL_RED_SIZE || a == EGL_GREEN_SIZE || a == EGL_BLUE_SIZE || a == EGL_STENCIL_SIZE ? 8 : 0;
    return 1;
}
const char *eglQueryString(EGLDisplay d, EGLint n) { (void)d; (void)n; return ""; }
EGLContext eglCreateContext(EGLDisplay d, EGLConfig c, EGLContext s, const EGLint *a) { (void)d; (void)c; (void)s; (void)a; return s_ctx; }
EGLSurface eglCreateWindowSurface(EGLDisplay d, EGLConfig c, EGLNativeWindowType w, const EGLint *a) { (void)d; (void)c; (void)w; (void)a; return s_win; }
EGLBoolean eglMakeCurrent(EGLDisplay d, EGLSurface a, EGLSurface b, EGLContext c) { (void)d; (void)a; (void)b; (void)c; return 1; }
EGLBoolean eglQuerySurface(EGLDisplay d, EGLSurface s, EGLint a, EGLint *v) { (void)d; (void)s; *v = a == EGL_WIDTH ? s_vw : s_vh; return 1; }
EGLBoolean eglSwapInterval(EGLDisplay d, EGLint n) { (void)d; (void)n; return 1; }
EGLBoolean eglDestroySurface(EGLDisplay d, EGLSurface s) { (void)d; (void)s; return 1; }
EGLint eglGetError(void) { return EGL_SUCCESS; }
EGLBoolean eglSwapBuffers(EGLDisplay d, EGLSurface s) {
    (void)d; (void)s;
    if (!s_front) { /* the game has its first picture: now its screen comes before the Workbench */
        s_front = 1;
        ScreenToFront(s_scr);
        ActivateWindow(s_win);
        am_splash_close();
        am_say("  8 first picture\n");
    }
    if (osk_am_vsync && bars()) draw_bars();
    aglSwapBuffers();
    am_picture();
    return 1;
}
struct ANativeWindow *osk_android_window(unsigned *gen) { *gen = 1; return ONE; }
int osk_android_window_ok(unsigned gen) { return gen == 1; }
void ANativeWindow_release(ANativeWindow *w) { (void)w; }
int ANativeWindow_setBuffersGeometry(ANativeWindow *w, int a, int b, int c) { (void)w; (void)a; (void)b; (void)c; return 0; }
