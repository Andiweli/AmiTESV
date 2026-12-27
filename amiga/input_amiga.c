/* platform/input.h from the keyboard and the mouse. The engine knows the buttons of a gamepad; the keys stand for them, and
 * the mouse turns the view directly (g_osk_mouse_look). A gamepad would only have to fill `pad` in osk_input_poll. */
#include "amiga.h"
#include "core/log.h"
#include "core/profile.h"
#include "dialogue/dialogue.h"
#include "game/settings.h"
#include "platform/input.h"
#include "ui/ui.h"

#include <dos/dos.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/keymap.h>

f32 g_osk_mouse_look[2];
int g_osk_race_menu; /* the choice of a face is open (main_android.c) */
int am_crash_elsewhere(void);
static u8 s_key[128];     /* down now */
static u32 s_held[128];   /* the buttons a key stood for when it went down: Esc opens a menu and, held a little longer, must not close it again */
static u32 s_hit;         /* buttons that went down since the last poll: a tap shorter than a frame still counts */
static u32 s_mouse, s_prev;
static int s_quit, s_dx, s_dy;
static f32 s_dead = 0.2f, s_speed;

void osk_input_set_deadzone(f32 d) { s_dead = d < 0.f ? 0.f : d > 0.9f ? 0.9f : d; }

/* raw key codes are places on the keyboard: "Y" here is the key left of X on a German one */
enum { K_1 = 0x01, K_2, K_3, K_4, K_5, K_Q = 0x10, K_W, K_E, K_R, K_T, K_A = 0x20, K_S, K_D, K_F, K_G, K_YZ = 0x31, K_X, K_C, K_V, K_B,
       K_SPACE = 0x40, K_BACK, K_TAB, K_ENTER, K_RETURN, K_ESC, K_UP = 0x4C, K_DOWN, K_RIGHT, K_LEFT, K_F1 = 0x50, K_F5 = 0x54, K_F9 = 0x58,
       K_F10 = 0x59, K_LSHIFT = 0x60, K_RSHIFT, K_CTRL = 0x63, K_WHEEL_UP = 0x7A, K_WHEEL_DOWN };

/* A name is being typed (ui/racemenu.c): the keys are letters then, as the keymap of the Workbench has them, and no buttons. */
static int s_typing;
static u8 s_typed[32];
static u32 s_typed_in, s_typed_out;
struct Library *KeymapBase;

void am_typing(int on) {
    if (on && !KeymapBase) KeymapBase = OpenLibrary("keymap.library", 37);
    s_typing = on;
    s_typed_in = s_typed_out = 0;
}
/* The next character, Latin-1; 0 = none. */
int am_typed(void) { return s_typed_out != s_typed_in ? s_typed[s_typed_out++ % sizeof s_typed] : 0; }

static void type_key(int k, UWORD qualifier, const void *before) {
    char b[8];
    LONG n = 0;
    const int again = (qualifier & IEQUALIFIER_REPEAT) != 0;
    if (k == K_RETURN || k == K_ENTER) b[0] = '\r', n = !again;
    else if (k == K_ESC) b[0] = 0x1B, n = !again;
    else if (k == K_BACK) b[0] = '\b', n = 1;
    else if (KeymapBase && k < 0x46) {
        struct InputEvent e;
        memset(&e, 0, sizeof e);
        e.ie_Class = IECLASS_RAWKEY;
        e.ie_Code = (UWORD)k;
        e.ie_Qualifier = qualifier;
        if (before) e.ie_EventAddress = *(APTR *)before; /* the keys before it: accents */
        n = MapRawKey(&e, b, sizeof b, NULL);
    }
    for (LONG i = 0; i < n; i++)
        if (b[i] && s_typed_in - s_typed_out < sizeof s_typed) s_typed[s_typed_in++ % sizeof s_typed] = (u8)b[i];
}

static u32 buttons_of(int k) {
    if (s_typing) return 0;
    const int menu = osk_ui_active() || osk_dialogue_active() || g_osk_race_menu; /* Esc leaves them */
    switch (k) {
    case K_E: case K_RETURN: case K_ENTER: return OSK_BTN_CROSS;
    case K_BACK: return OSK_BTN_CIRCLE;
    case K_ESC: return menu ? OSK_BTN_CIRCLE : OSK_BTN_START;
    case K_R: return OSK_BTN_SQUARE;
    case K_SPACE: return OSK_BTN_TRIANGLE;
    case K_LSHIFT: case K_RSHIFT: return OSK_BTN_EXT_L2; /* sprint; L in menus */
    case K_X: return OSK_BTN_EXT_R2;                     /* shout; R in menus */
    case K_C: case K_CTRL: return OSK_BTN_EXT_L3;        /* sneak */
    case K_F: return OSK_BTN_EXT_R3;                     /* first / third person */
    case K_TAB: return osk_ui_screen() == OSK_UI_PAUSE ? OSK_BTN_R : OSK_BTN_SELECT; /* the next of the journal's three pages */
    case K_Q: case K_UP: case K_WHEEL_UP: return OSK_BTN_UP; /* favourites */
    case K_DOWN: case K_WHEEL_DOWN: return OSK_BTN_DOWN;
    case K_T: case K_RIGHT: return OSK_BTN_RIGHT;        /* wait */
    case K_LEFT: return OSK_BTN_LEFT;
    case K_F5: return OSK_BTN_L | OSK_BTN_START;         /* quick save */
    case K_F9: return OSK_BTN_R | OSK_BTN_START;         /* quick load */
    }
    return 0;
}

int am_quit_wanted(void) { return s_quit; }

void osk_input_poll(OskInput *out) {
    struct Window *w = am_window();
    struct IntuiMessage *m;
    if (s_speed == 0.f) s_speed = (f32)am_setting("mouse", 100) * 0.00003f;
    if ((SetSignal(0, 0) & SIGBREAKF_CTRL_C) || am_crash_elsewhere()) s_quit = 1;
    while (w && (m = (struct IntuiMessage *)GetMsg(w->UserPort))) {
        const ULONG c = m->Class;
        const UWORD code = m->Code;
        const UWORD qualifier = m->Qualifier;
        const WORD x = m->MouseX, y = m->MouseY;
        if (c == IDCMP_RAWKEY && s_typing && !(code & IECODE_UP_PREFIX)) type_key(code & 0x7F, qualifier, m->IAddress); /* (IAddress lasts till the reply) */
        ReplyMsg((struct Message *)m);
        if (c == IDCMP_RAWKEY) {
            const int k = code & 0x7F, up = code & IECODE_UP_PREFIX;
            if (!up && !s_key[k]) s_hit |= s_held[k] = buttons_of(k);
            if (!up && !s_key[k] && (k == K_ESC || k == K_BACK || k == K_TAB)) /* for the log of someone whose menus don't obey */
                OSK_LOGI("key %02x: buttons %x, menu %d screen %d box %d talk %d face %d", k, (unsigned)s_held[k], osk_ui_active(),
                         (int)osk_ui_screen(), osk_ui_box_active(), osk_dialogue_active(), g_osk_race_menu);
            s_key[k] = !up && k != K_WHEEL_UP && k != K_WHEEL_DOWN;
            if (k == K_F10 && !up) s_quit = 1;
        } else if (c == IDCMP_MOUSEBUTTONS) {
            const u32 b = (code & 0x7F) == IECODE_LBUTTON ? OSK_BTN_R : (code & 0x7F) == IECODE_RBUTTON ? OSK_BTN_L : (u32)OSK_BTN_EXT_R3;
            if (code & IECODE_UP_PREFIX) s_mouse &= ~b;
            else s_mouse |= b, s_hit |= b;
        } else if (c == IDCMP_MOUSEMOVE) s_dx += x, s_dy += y; /* IDCMP_DELTAMOVE: steps, not places */
        else if (c == IDCMP_INACTIVEWINDOW) memset(s_key, 0, sizeof s_key), s_mouse = 0;
    }
    if (s_quit) osk_android_exit(0);
    u32 b = s_mouse | s_hit;
    s_hit = 0;
    for (int k = 0; k < 128; k++) if (s_key[k]) b |= s_held[k];
    memset(out, 0, sizeof *out);
    if (!s_typing) {
        out->lx = (f32)(s_key[K_D] - s_key[K_A]);
        out->ly = (f32)(s_key[K_W] - s_key[K_S]);
    }
    if (out->lx != 0.f && out->ly != 0.f) out->lx *= 0.7071f, out->ly *= 0.7071f;
    out->buttons = b;
    out->pressed = b & ~s_prev;
    s_prev = b;
    g_osk_mouse_look[0] = (f32)s_dx * s_speed;
    g_osk_mouse_look[1] = (f32)-s_dy * s_speed;
    s_dx = s_dy = 0;
}
