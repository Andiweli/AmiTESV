/* platform/input.h from the keyboard and the mouse. The engine knows the buttons of a gamepad; the keys stand for them, and
 * the mouse turns the view directly (g_osk_mouse_look). A gamepad would only have to fill `pad` in osk_input_poll. */
#include "amiga.h"
#include "app/app.h"
#include "core/log.h"
#include "core/os.h"
#include "core/profile.h"
#include "dialogue/dialogue.h"
#include "game/settings.h"
#include "platform/input.h"
#include "ui/ui.h"
#include "ui/ui_swf.h"

#include <dos/dos.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/keymap.h>

f32 g_osk_mouse_look[2];
int g_osk_race_menu; /* the choice of a face is open (main_android.c) */
int am_crash_elsewhere(void);
static u8 s_key[OSK_AM_KEYS]; /* down now */
static u32 s_held[OSK_AM_KEYS]; /* the buttons a key stood for when it went down: Esc opens a menu and, held a little longer, must not close it again */
static u32 s_hit;         /* buttons that went down since the last poll: a tap shorter than a frame still counts */
static u32 s_prev;
static int s_last = -1;   /* osk_am_key_hit */
static int s_quit, s_dx, s_dy;
static int s_click, s_back, s_wheel; /* osk_am_pointer */
static f32 s_way[2];                 /* the same as g_osk_mouse_look, also where that is nothing: a pointer has it */
static f32 s_dead = 0.2f, s_speed;

void osk_input_set_deadzone(f32 d) { s_dead = d < 0.f ? 0.f : d > 0.9f ? 0.9f : d; }

/* raw key codes are places on the keyboard: "Y" here is the key left of X on a German one */
enum { K_1 = 0x01, K_2, K_3, K_4, K_5, K_Q = 0x10, K_W, K_E, K_R, K_T, K_A = 0x20, K_S, K_D, K_F, K_G, K_YZ = 0x31, K_X, K_C, K_V, K_B,
       K_SPACE = 0x40, K_BACK, K_TAB, K_ENTER, K_RETURN, K_ESC, K_NUM_MINUS = 0x4A, K_UP = 0x4C, K_DOWN, K_RIGHT, K_LEFT, K_F1 = 0x50, K_F5 = 0x54, K_F9 = 0x58,
       K_F10 = 0x59, K_NUM_PLUS = 0x5E, K_LSHIFT = 0x60, K_RSHIFT, K_CTRL = 0x63, K_WHEEL_UP = 0x7A, K_WHEEL_DOWN };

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

int osk_am_key_hit(void) {
    const int k = s_last;
    s_last = -1;
    return k;
}
int osk_am_key_char(int k) {
    struct InputEvent e;
    char b[8];
    if (!KeymapBase && !(KeymapBase = OpenLibrary("keymap.library", 37))) return 0;
    memset(&e, 0, sizeof e);
    e.ie_Class = IECLASS_RAWKEY;
    e.ie_Code = (UWORD)k;
    return MapRawKey(&e, b, sizeof b, NULL) == 1 ? (u8)b[0] : 0;
}

/* What one gets to from the character menu: the key that opened that one goes back, too. */
static int below_tween(OskUiScreen s) { return s == OSK_UI_INVENTORY || s == OSK_UI_MAGIC || s == OSK_UI_SKILLS || s == OSK_UI_MAP; }

/* A pointer has the mouse: in every menu and in what one asks, and where an answer is chosen. */
static int pointer_at(void) {
    const OskUiScreen s = osk_ui_screen();
    if (s == OSK_UI_LOADING) return 0;
    return g_osk_race_menu || osk_ui_active() || (osk_dialogue_active() && osk_ui_swf_has(OSK_UI_TALK));
}

/* In the game the keys are the player's own (keys_amiga.c). The rest is what they stand for in menus, and beside those. */
static u32 buttons_of(int k) {
    static const u32 k_does[OSK_ACT_ALL] = {
        [OSK_ACT_LEFT_HAND] = OSK_BTN_L, [OSK_ACT_RIGHT_HAND] = OSK_BTN_R, [OSK_ACT_ACTIVATE] = OSK_BTN_CROSS, [OSK_ACT_READY] = OSK_BTN_SQUARE,
        [OSK_ACT_TWEEN] = OSK_BTN_SELECT, [OSK_ACT_POV] = OSK_BTN_EXT_R3, [OSK_ACT_JUMP] = OSK_BTN_TRIANGLE, [OSK_ACT_SPRINT] = OSK_BTN_EXT_L2,
        [OSK_ACT_SHOUT] = OSK_BTN_EXT_R2, [OSK_ACT_SNEAK] = OSK_BTN_EXT_L3, [OSK_ACT_JOURNAL] = OSK_BTN_START,
        [OSK_ACT_FAVORITES] = OSK_BTN_UP, [OSK_ACT_WAIT] = OSK_BTN_DO_WAIT, [OSK_ACT_INVENTORY] = OSK_BTN_DO_INVENTORY,
        [OSK_ACT_MAGIC] = OSK_BTN_DO_MAGIC, [OSK_ACT_MAP] = OSK_BTN_DO_MAP, [OSK_ACT_SKILLS] = OSK_BTN_DO_SKILLS,
    };
    if (s_typing) return 0;
    const OskUiScreen screen = osk_ui_screen();
    const int menu = osk_ui_active() || osk_dialogue_active() || g_osk_race_menu || osk_app_magic_menu_open(); /* Esc leaves them */
    const int one = k == K_RSHIFT ? K_LSHIFT : k == K_ENTER ? K_RETURN : k;
    if (!menu) {
        for (int i = 0; i < OSK_ACT_ALL; i++)
            if (osk_am_key(i) == one) return k_does[i];
        if (osk_am_key_plain(k) >= 0) return 0; /* the player gave its action another key */
    } else if (one == osk_am_key(OSK_ACT_JOURNAL) && screen == OSK_UI_PAUSE) return OSK_BTN_START; /* closes what it opened */
    else if (one == osk_am_key(OSK_ACT_TWEEN) && screen == OSK_UI_TWEEN) return OSK_BTN_CIRCLE;
    if (k >= OSK_AM_MOUSE_LEFT && pointer_at()) return 0; /* osk_am_pointer */
    if (screen == OSK_UI_MAP) {
        if (k == K_NUM_PLUS) return OSK_BTN_R; /* closer */
        if (k == K_NUM_MINUS) return OSK_BTN_L;
    }
    switch (k) {
    case OSK_AM_MOUSE_LEFT: return OSK_BTN_R;
    case OSK_AM_MOUSE_RIGHT: return OSK_BTN_L;
    case OSK_AM_MOUSE_MIDDLE: return OSK_BTN_EXT_R3;
    case K_E: case K_RETURN: case K_ENTER: return OSK_BTN_CROSS;
    case K_BACK: return OSK_BTN_CIRCLE;
    case K_ESC: return menu ? OSK_BTN_CIRCLE : OSK_BTN_START;
    case K_R: return OSK_BTN_SQUARE;
    case K_SPACE: return OSK_BTN_TRIANGLE;
    case K_LSHIFT: case K_RSHIFT: return OSK_BTN_EXT_L2; /* sprint; L in menus */
    case K_X: return OSK_BTN_EXT_R2;                     /* shout; R in menus */
    case K_C: case K_CTRL: return OSK_BTN_EXT_L3;        /* sneak */
    case K_F: return OSK_BTN_EXT_R3;                     /* first / third person */
    case K_TAB: return screen == OSK_UI_PAUSE ? OSK_BTN_R : below_tween(screen) ? OSK_BTN_CIRCLE : OSK_BTN_SELECT; /* the next of the journal's three pages */
    case K_Q: if (screen == OSK_UI_FAVORITES && osk_am_key(OSK_ACT_FAVORITES) == K_Q) return OSK_BTN_CIRCLE; /* closes what it opened */
        return OSK_BTN_UP;
    case K_UP: return OSK_BTN_UP; /* favourites */
    case K_DOWN: return OSK_BTN_DOWN;
    case K_T: if (screen == OSK_UI_INVENTORY) return OSK_BTN_SELECT; /* charges a weapon (ui/ui_swf_menus.c), as in the original */
        return OSK_BTN_RIGHT;                            /* wait */
    case K_RIGHT: return OSK_BTN_RIGHT;
    case K_LEFT: return OSK_BTN_LEFT;
    case K_F5: return OSK_BTN_L | OSK_BTN_START;         /* quick save */
    case K_F9: return OSK_BTN_R | OSK_BTN_START;         /* quick load */
    }
    if (menu && one == osk_am_key(OSK_ACT_TWEEN) && below_tween(screen)) return OSK_BTN_CIRCLE;
    static const struct { u8 screen, action; } k_opened[] = {{OSK_UI_INVENTORY, OSK_ACT_INVENTORY}, {OSK_UI_MAGIC, OSK_ACT_MAGIC}, {OSK_UI_MAP, OSK_ACT_MAP},
                                                           {OSK_UI_SKILLS, OSK_ACT_SKILLS}, {OSK_UI_FAVORITES, OSK_ACT_FAVORITES}};
    for (u32 i = 0; i < OSK_ARRAY_COUNT(k_opened); i++)
        if ((int)screen == k_opened[i].screen && one == osk_am_key(k_opened[i].action)) return OSK_BTN_CIRCLE;
    return menu && one == osk_am_key(OSK_ACT_ACTIVATE) ? OSK_BTN_CROSS : 0; /* OK, too, where it has no other use */
}

int am_quit_wanted(void) { return s_quit; }

void osk_input_poll(OskInput *out) {
    struct Window *w = am_window();
    struct IntuiMessage *m;
    const u64 poll = osk_os_time_us();
    s64 clock = 0;
    if (s_speed == 0.f) s_speed = (f32)am_setting("mouse", 100) * 0.00003f;
    if ((SetSignal(0, 0) & SIGBREAKF_CTRL_C) || am_crash_elsewhere()) s_quit = 1;
    while (w && (m = (struct IntuiMessage *)GetMsg(w->UserPort))) {
        const ULONG c = m->Class;
        const UWORD code = m->Code;
        const UWORD qualifier = m->Qualifier;
        const WORD x = m->MouseX, y = m->MouseY;
        const ULONG secs = m->Seconds, micros = m->Micros;
        if (c == IDCMP_RAWKEY && s_typing && !(code & IECODE_UP_PREFIX)) type_key(code & 0x7F, qualifier, m->IAddress); /* (IAddress lasts till the reply) */
        ReplyMsg((struct Message *)m);
        if (c == IDCMP_RAWKEY) {
            const int k = code & 0x7F, up = code & IECODE_UP_PREFIX;
            if (k == K_WHEEL_UP || k == K_WHEEL_DOWN) { /* the menus' (osk_am_pointer) and no key: in the game a finger that brushed it opened the favourites */
                if (!up && pointer_at()) s_wheel += k == K_WHEEL_UP ? 1 : -1;
                continue;
            }
            if (!up && !s_key[k]) s_hit |= s_held[k] = buttons_of(k), s_last = k;
            if (!up && !s_key[k] && (k == K_ESC || k == K_BACK || k == K_TAB)) /* for the log of someone whose menus don't obey */
                OSK_LOGI("key %02x: buttons %x, menu %d screen %d box %d talk %d face %d", k, (unsigned)s_held[k], osk_ui_active(),
                         (int)osk_ui_screen(), osk_ui_box_active(), osk_dialogue_active(), g_osk_race_menu);
            s_key[k] = !up;
            if (k == K_F10 && !up) s_quit = 1;
        } else if (c == IDCMP_MOUSEBUTTONS) {
            const int k = (code & 0x7F) == IECODE_LBUTTON ? OSK_AM_MOUSE_LEFT : (code & 0x7F) == IECODE_RBUTTON ? OSK_AM_MOUSE_RIGHT : OSK_AM_MOUSE_MIDDLE;
            s_key[k] = !(code & IECODE_UP_PREFIX);
            if (s_key[k]) s_hit |= s_held[k] = buttons_of(k), s_last = k;
            if (s_key[k] && pointer_at()) {
                if (k == OSK_AM_MOUSE_LEFT) s_click = 1;
                if (k == OSK_AM_MOUSE_RIGHT) s_back = 1;
            }
        } else if (c == IDCMP_MOUSEMOVE) { /* IDCMP_DELTAMOVE: steps, not places */
            s_dx += x, s_dy += y;
            if (!clock) clock = am_event_clock();
            const s64 at = clock + (s64)((u64)secs * 1000000u + micros), ago = (s64)poll - at;
            am_turn_add(ago >= 0 && ago < 200000 ? (u64)at : poll, (f32)x * s_speed, (f32)-y * s_speed);
        } else if (c == IDCMP_INACTIVEWINDOW) memset(s_key, 0, sizeof s_key);
    }
    if (s_quit) osk_android_exit(0);
    u32 b = s_hit;
    s_hit = 0;
    for (int k = 0; k < OSK_AM_KEYS; k++) if (s_key[k]) b |= s_held[k];
    memset(out, 0, sizeof *out);
    if (!s_typing) {
        out->lx = (f32)(s_key[K_D] - s_key[K_A]);
        out->ly = (f32)(s_key[K_W] - s_key[K_S]);
    }
    if (out->lx != 0.f && out->ly != 0.f) out->lx *= 0.7071f, out->ly *= 0.7071f;
    out->buttons = b;
    out->pressed = b & ~s_prev;
    s_prev = b;
    s_way[0] = (f32)s_dx * s_speed;
    s_way[1] = (f32)-s_dy * s_speed;
    s_dx = s_dy = 0;
    const int chooses = !osk_ui_active() && osk_dialogue_active() && !osk_dialogue_view()->speaking && osk_ui_swf_has(OSK_UI_TALK); /* an answer, not where to look */
    static int smooth = -1;
    static u64 last;
    const int at_once = smooth == 0 || pointer_at();
    f32 turn[2];
    if (smooth < 0) smooth = am_setting("smooth", 1) != 0;
    am_turn_take(poll, turn, at_once);
    if (!at_once) am_turn_note(turn, s_way, (f32)(u32)(poll - last) * 1e-6f);
    last = poll;
    for (int i = 0; i < 2; i++) g_osk_mouse_look[i] = chooses ? 0.f : turn[i];
}

/* Where a menu shows a thing to look at, the mouse is the right stick while its left button is held beside the lists: it turns
 * the item (ui/ui_model.c). The stick says how fast, the mouse how far. */
#define ITEM_TURN_SPEED 3.f /* ui_model.c TURN_SPEED */
#define ITEM_TURN 3.f       /* as much more than the same way of the mouse turns the view */
void osk_am_mouse_turns(OskInput *in, f32 dt) {
    const OskUiScreen s = osk_ui_screen();
    if (!(dt > 0.f) || osk_ui_box_active() || !osk_am_drags()) return;
    if (s != OSK_UI_INVENTORY && s != OSK_UI_CONTAINER && s != OSK_UI_BARTER && s != OSK_UI_CRAFT && s != OSK_UI_MAGIC) return;
    in->rx += g_osk_mouse_look[0] * (ITEM_TURN / (ITEM_TURN_SPEED * dt));
    in->ry += g_osk_mouse_look[1] * (ITEM_TURN / (ITEM_TURN_SPEED * dt));
}

/* The menus have a pointer (ui/ui_mouse.c), and the map one of its own (ui/ui_swf_map.c). There the right button held, the
 * mouse turns the view instead. */
#define POINTER_WAY 0.52f /* of the screen's width, for as far as turns the view one radian in the game: about a pixel a step */
void osk_am_pointer(OskAmPointer *p) {
    const int turns = s_key[OSK_AM_MOUSE_RIGHT] && osk_ui_screen() == OSK_UI_MAP;
    const OskAmPointer now = {.click = s_click, .back = s_back, .down = s_key[OSK_AM_MOUSE_LEFT], .wheel = s_wheel, .turns = turns};
    *p = now;
    s_click = s_back = s_wheel = 0;
    if (turns) p->x = s_way[0], p->y = s_way[1];
    else p->x = s_way[0] * POINTER_WAY, p->y = -s_way[1] * POINTER_WAY * 16.f / 9.f;
}
