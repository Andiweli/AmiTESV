/* A screen of our own with a borderless window over all of it and an ogles3 context in that window; the EGL calls of
 * gles_core.c end here. A copy of the Workbench's screen is tried first: the monitor shows that mode for certain. */
#define OSK_AMIGA_SCREEN
#include "amiga.h"
#include "core/log.h"
#include <EGL/egl.h>
#ifdef OSK_AMIGA_NULLGL
#include "test/nullgl.h"
#else
#include <proto/ogles3.h>
#endif
#include <android/native_window.h>
#include <cybergraphx/cybergraphics.h>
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
static UWORD *s_pointer;
static int s_gl, s_w, s_h, s_vx, s_vy, s_vw, s_vh;

struct Window *am_window(void) { return s_win; }

static int fits(ULONG pf) { return pf == PIXFMT_BGRA32 || pf == PIXFMT_RGBA32; } /* what ogles3 can draw into */
static int usable(struct Screen *s) {
#ifdef OSK_AMIGA_NULLGL
    return s != NULL;
#endif
    struct BitMap *bm = s->RastPort.BitMap;
    ULONG pf = 99, bpr = 0;
    if (!GetCyberMapAttr(bm, CYBRMATTR_ISCYBERGFX)) { am_say("    kein RTG-Bild\n"); return 0; }
    APTR l = LockBitMapTags(bm, LBMI_PIXFMT, (ULONG)&pf, LBMI_BYTESPERROW, (ULONG)&bpr, TAG_DONE);
    if (l) UnLockBitMap(l);
    am_say("    Schirm %dx%d, Format %ld, Zeile %lu\n", s->Width, s->Height, (long)pf, (unsigned long)bpr);
    return l && fits(pf) && bpr >= (ULONG)s->Width * 4;
}
static int try_mode(ULONG id, ULONG depth) { /* id 0: like the Workbench */
    ULONG err = 0, w = 0, h = 0;
    am_console(0);
    am_say("  1 Bildschirm oeffnen\n");
    s_scr = OpenScreenTags(NULL, id ? SA_DisplayID : SA_LikeWorkbench, id ? id : TRUE, id ? SA_Depth : TAG_IGNORE, depth, SA_Type, CUSTOMSCREEN,
                           SA_ShowTitle, FALSE, SA_Quiet, TRUE, SA_Draggable, FALSE, SA_ErrorCode, (ULONG)&err, TAG_DONE);
    if (!s_scr) { am_console(1); am_say("    geht nicht auf (Fehler %lu)\n", (unsigned long)err); return 0; }
    am_say("  2 offen, Modus 0x%08lx\n", (unsigned long)GetVPModeID(&s_scr->ViewPort));
    SetRGB32(&s_scr->ViewPort, 0, 0, 0, 0);
    int ok = usable(s_scr);
    if (!ok) { ScreenToFront(s_scr); Delay(50); ok = usable(s_scr); }
    if (ok) am_say("  3 Fenster oeffnen\n");
    if (ok) s_win = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s_scr, WA_Left, 0, WA_Top, 0, WA_Width, s_scr->Width, WA_Height, s_scr->Height,
                                   WA_Borderless, TRUE, WA_Backdrop, TRUE, WA_Activate, TRUE, WA_RMBTrap, TRUE, WA_ReportMouse, TRUE,
                                   WA_IDCMP, IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_DELTAMOVE | IDCMP_INACTIVEWINDOW, TAG_DONE);
    if (s_win) {
        am_say("  4 OpenGL starten\n");
        s_ctx = aglCreateContextTags2(&err, OGLES3_CCT_WINDOW, (ULONG)s_win, OGLES3_CCT_DEPTH, 24, OGLES3_CCT_STENCIL, 8, OGLES3_CCT_PISTORM_MSAA, 0,
                                      OGLES3_CCT_PISTORM_ES_VERSION, 20, OGLES3_CCT_VSYNC, FALSE, OGLES3_CCT_GET_WIDTH, (ULONG)&w,
                                      OGLES3_CCT_GET_HEIGHT, (ULONG)&h, TAG_DONE);
#ifdef OSK_AMIGA_NULLGL
        w = 960, h = 544;
#endif
        if (s_ctx) { s_w = (int)w, s_h = (int)h; return 1; }
        am_say("    OpenGL: Fehler %lu\n", (unsigned long)err);
        CloseWindow(s_win);
        s_win = NULL;
    }
    CloseScreen(s_scr);
    s_scr = NULL;
    am_console(1);
    return 0;
}
static int open_screen(void) {
    ULONG id, best[6], score[6], ww = 0, wh = 0;
    int n = 0, i, j;
    struct Screen *wb = LockPubScreen(NULL);
    if (wb) { ww = (ULONG)wb->Width, wh = (ULONG)wb->Height; UnlockPubScreen(NULL, wb); }
    am_say("Bildschirm wie die Workbench (%lux%lu)\n", (unsigned long)ww, (unsigned long)wh);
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
        am_say("Modus 0x%08lx\n", (unsigned long)best[i]);
        if (try_mode(best[i], 24) || try_mode(best[i], 32)) return 1;
    }
    return 0;
}

/* Startbild.rgb (amiga/pc/startbild.py) in the middle of the black screen. ogles3 draws straight into a screen that the window
 * covers whole, so it stays until the game shows its first picture. No file, no picture. */
static void start_picture(void) {
    char name[300];
    snprintf(name, sizeof name, "%sStartbild.rgb", am_home());
    const BPTR f = Open((CONST_STRPTR)name, MODE_OLDFILE);
    if (!f) return;
    UBYTE h[8]; /* "ABLD", width, height; then red, green, blue */
    if (Read(f, h, 8) == 8 && !memcmp(h, "ABLD", 4)) {
        const int w = h[4] << 8 | h[5], hh = h[6] << 8 | h[7], bytes = w * hh * 3;
        UBYTE *p = w > 0 && hh > 0 && w <= 1920 && hh <= 1200 ? (UBYTE *)AllocVec((ULONG)bytes, MEMF_ANY) : NULL;
        if (p && Read(f, p, bytes) == bytes) { /* larger than the screen: its middle */
            const int cw = w < s_w ? w : s_w, ch = hh < s_h ? hh : s_h;
            glFinish();
            WritePixelArray(p, (UWORD)((w - cw) / 2), (UWORD)((hh - ch) / 2), (UWORD)(w * 3), s_win->RPort, (UWORD)((s_w - cw) / 2),
                            (UWORD)((s_h - ch) / 2), (UWORD)cw, (UWORD)ch, RECTFMT_RGB);
            am_say("  Startbild %dx%d\n", w, hh);
        }
        if (p) FreeVec(p);
    }
    Close(f);
}

int am_screen_open(void) {
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    CyberGfxBase = OpenLibrary((STRPTR)"cybergraphics.library", 40);
#ifdef OSK_AMIGA_NULLGL
    if (!IntuitionBase || !GfxBase) return 0;
#else
    if (!IntuitionBase || !GfxBase || !CyberGfxBase) { am_say("Es fehlt cybergraphics.library (Picasso96 / RTG).\n"); return 0; }
#endif
    if (!(s_gl = OGLES3Open() != 0)) { am_say("ogles3.library fehlt: sie muss in LIBS: oder hier im Ordner libs liegen.\n"); return 0; }
    if (!open_screen()) { am_say("Es gibt keinen passenden RTG-Bildschirm mit 32 Bit Farbtiefe.\n"); return 0; }
    am_say("  5 OpenGL laeuft, %dx%d\n", s_w, s_h);
    aglMakeCurrent(s_ctx);
    s_vw = s_w, s_vh = s_h; /* all of a 16:9 screen; other shapes get black bars */
    if (s_w * 9 > s_h * 16 * 102 / 100) s_vw = s_h * 16 / 9;
    else if (s_w * 9 < s_h * 16 * 98 / 100) s_vh = s_w * 9 / 16;
    s_vx = (s_w - s_vw) / 2, s_vy = (s_h - s_vh) / 2;
    glClearColor(0, 0, 0, 1);
    for (int i = 0; i < 3; i++) { glClear(GL_COLOR_BUFFER_BIT); aglSwapBuffers(); }
    am_say("  6 erste Bilder gezeigt\n");
    if ((s_pointer = (UWORD *)AllocMem(16, MEMF_CHIP | MEMF_CLEAR))) SetPointer(s_win, s_pointer, 1, 16, 0, 0);
    start_picture();
    if (s_vw != s_w || s_vh != s_h) { glEnable(GL_SCISSOR_TEST); glScissor(s_vx, s_vy, s_vw, s_vh); }
    am_say("%s, %s\nBildschirm %dx%d, Spielbild %dx%d\n", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION), s_w, s_h, s_vw, s_vh);
    am_say("  7 Spiel laden (weiter in Spielstand/log.txt)\n");
    return 1;
}
void am_screen_close(void) {
    if (s_ctx) { glFinish(); aglDestroyContext(s_ctx); s_ctx = NULL; }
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

void osk_am_viewport(int x, int y, int w, int h) { glViewport(s_vx + x, s_vy + y, w, h); }
void osk_am_read_pixels(int x, int y, int w, int h, unsigned format, unsigned type, void *p) { glReadPixels(s_vx + x, s_vy + y, w, h, format, type, p); }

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
EGLBoolean eglSwapBuffers(EGLDisplay d, EGLSurface s) { (void)d; (void)s; aglSwapBuffers(); am_picture(); return 1; }
struct ANativeWindow *osk_android_window(unsigned *gen) { *gen = 1; return ONE; }
int osk_android_window_ok(unsigned gen) { return gen == 1; }
void ANativeWindow_release(ANativeWindow *w) { (void)w; }
int ANativeWindow_setBuffersGeometry(ANativeWindow *w, int a, int b, int c) { (void)w; (void)a; (void)b; (void)c; return 0; }
