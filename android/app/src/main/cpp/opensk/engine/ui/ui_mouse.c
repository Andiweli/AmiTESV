/* One pointer for all the menus (Amiga). The movies are the game's own and know a mouse: what it is over is selected, what it
 * clicks is pressed. Beyond that a click on the picture of a key presses that key, the right button goes back, at either end of
 * a list that is longer the list moves on, and the wheel moves the choice as the cursor keys do. The map has a pointer of its
 * own (ui_swf_map.c). */
#ifdef OSK_AMIGA
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx/gfx_screen.h"
#include "ui/racemenu.h"
#include "ui/ui_internal.h"
#include "ui/ui_swf.h"
#include "ui/ui_swf_int.h"

#define W ui_swf
#define ROW_WAIT 0.45f /* before a list moves on, */
#define ROW_NEXT 0.11f /* and from row to row */
#define STIR 10.f      /* a hand on the wheel moves the mouse, too, by so many points of the 960 */
#define NOTCHES 6      /* of the wheel at once: one each frame, and no long way after the finger has stopped */

static struct {
    f32 at[2]; /* 0..1 across and down the interface */
    OskAmPointer m;
    int used, moved, drags, down;
    f32 wait;
    int notches;   /* of the wheel, yet to do; up = more than 0 */
    int wheeled;   /* the wheel chose last, and the pointer has not gone elsewhere since: a click is for that choice */
    int again;     /* it has now: what it is over is chosen */
    f32 from[2];
    f32 on[2];     /* where the left button went down */
    SwfPlayer *of; /* the movie it was in last */
} P = {.at = {0.5f, 0.5f}};

void ui_mouse_poll(void) {
    osk_am_pointer(&P.m);
    if (!P.m.down) P.drags = 0;
    P.moved = !P.drags && (P.m.x != 0.f || P.m.y != 0.f);
    if (P.moved || P.m.click || P.m.back) P.used = 1;
    if (P.m.wheel) P.notches = (P.m.wheel > 0) == (P.notches > 0) ? P.notches + P.m.wheel : P.m.wheel;
    P.notches = P.notches > NOTCHES ? NOTCHES : P.notches < -NOTCHES ? -NOTCHES : P.notches;
    if (!P.moved) return;
    const f32 x = P.at[0] + P.m.x, y = P.at[1] + P.m.y, l = OSK_SCREEN_X0 / 960.f, r = OSK_SCREEN_X1 / 960.f, t = OSK_SCREEN_Y0 / 544.f, b = OSK_SCREEN_Y1 / 544.f;
    P.at[0] = x < l ? l : x > r ? r : x;
    P.at[1] = y < t ? t : y > b ? b : y;
    if (!P.wheeled) return;
    if (fabsf(P.at[0] - P.from[0]) * 960.f < STIR && fabsf(P.at[1] - P.from[1]) * 544.f < STIR) P.moved = 0;
    else P.wheeled = 0, P.again = 1;
}
static void place(f32 at[2]) { at[0] = P.at[0] * 960.f, at[1] = 2.f + P.at[1] * 540.f; } /* (as swf_draw puts a movie on the screen) */
static int click(void) {
    const int c = P.m.click;
    P.m.click = 0;
    return c;
}
static int back(void) {
    const int b = P.m.back;
    P.m.back = 0;
    return b;
}
/* A notch of the wheel: the button it stands for. */
static u32 notch(u32 up, u32 down) {
    const int n = P.notches;
    P.notches -= (n > 0) - (n < 0);
    return n > 0 ? up : n < 0 ? down : 0u;
}
int ui_pointed(f32 at[2], int *clicked) {
    if (osk_ui_screen() == OSK_UI_MAP) return ui_map_pointed(at, clicked);
    if (!P.used) return 0;
    place(at);
    if (clicked) *clicked = click();
    return P.moved ? 2 : 1;
}
int ui_mouse_held(f32 *way) {
    *way = P.moved ? P.m.x : 0.f;
    return P.m.down;
}
int osk_am_drags(void) { return P.drags; }

u32 ui_mouse_plain(void) {
    f32 at[2];
    u32 b = 0;
    place(at);
    const int c = click(), how_many = ui_quantity_mouse(at, P.m.down, c, &b);
    if (!how_many && c) b = OSK_BTN_CROSS;
    b |= how_many ? notch(OSK_BTN_RIGHT, OSK_BTN_LEFT) : notch(OSK_BTN_UP, OSK_BTN_DOWN);
    return back() ? OSK_BTN_CIRCLE : b;
}

u32 osk_ui_race_mouse(OskRaceMenu *m) {
    f32 at[2];
    ui_mouse_poll();
    const u32 step = notch(OSK_RM_BTN_UP, OSK_RM_BTN_DOWN);
    if (!P.used) return step;
    place(at);
    const int c = click();
    return step | osk_racemenu_mouse(m, at, P.moved, c, P.m.down, back());
}

/* The key whose picture or words are there. */
static u32 key_at(const f32 at[2]) {
    static const struct { const char *name; u32 button; } k[] = {
        {"PS3_A", OSK_BTN_CROSS}, {"PS3_B", OSK_BTN_CIRCLE}, {"PS3_X", OSK_BTN_SQUARE}, {"PS3_Y", OSK_BTN_TRIANGLE}, {"PS3_LB", OSK_BTN_L},
        {"PS3_RB", OSK_BTN_R}, {"PS3_LT", OSK_BTN_L}, {"PS3_RT", OSK_BTN_R}, {"PS3_Back", OSK_BTN_SELECT}, {"PS3_Start", OSK_BTN_START}, {"PS3_LBRB", OSK_BTN_R}, {"PS3_LTRT", OSK_BTN_R}};
    const char *n = swf_button_at(W.p, at[0], at[1]);
    for (u32 i = 0; n && i < OSK_ARRAY_COUNT(k); i++)
        if (!strcmp(k[i].name, n)) return k[i].button;
    return 0;
}

static f32 num(SwfVal o, const char *k) {
    const double v = swf_tonum(W.p, swf_get(W.p, o, k));
    return v == v ? (f32)v : -1.f;
}
/* A row of one of the game's lists (BSScrollingList)? The list. */
static int row(SwfVal c, SwfVal *list) {
    if (c.t != SWF_OBJ || swf_get(W.p, c, "clipIndex").t == SWF_UNDEF) return 0;
    *list = swf_get(W.p, c, "_parent");
    return list->t == SWF_OBJ && swf_get(W.p, *list, "iMaxScrollPosition").t != SWF_UNDEF;
}
static int shown(SwfVal list, int at, f32 *item) {
    char n[16];
    snprintf(n, sizeof n, "Entry%d", at);
    const SwfVal e = at >= 0 ? swf_get(W.p, list, n) : swf_undef();
    if (e.t != SWF_OBJ || !swf_tobool(W.p, swf_get(W.p, e, "_visible"))) return 0;
    *item = num(e, "itemIndex");
    return *item >= 0.f;
}
static void moves_on(f32 dt) {
    const SwfVal c = swf_hover(W.p);
    SwfVal list;
    int way = 0;
    if (row(c, &list)) {
        const f32 top = num(list, "iScrollPosition"), last = num(list, "iMaxScrollPosition");
        const int at = (int)num(c, "clipIndex"), n = (int)swf_tonum(W.p, swf_get(W.p, swf_get(W.p, list, "EntriesA"), "length"));
        f32 here, next;
        if (shown(list, at, &here)) way = !shown(list, at - 1, &next) && top > 0.5f && here > 0.5f ? -1 : !shown(list, at + 1, &next) && top < last - 0.5f && here < (f32)n - 1.5f ? 1 : 0;
        if (way && (P.wait -= dt) <= 0.f) {
            swf_set(W.p, list, "scrollPosition", swf_num(top + (f32)way));
            swf_method(W.p, c, "onRollOver", 0, NULL); /* another line of the list is there now */
            P.wait = ROW_NEXT;
        }
    }
    if (!way) P.wait = ROW_WAIT;
}
/* The lists that keep their choice in the middle do so for a gamepad: they would move away from under the pointer. With a mouse,
 * as for a PC, any line that is to be seen is chosen where it is. */
static void stays(OskUiScreen s, const f32 at[2]) {
    SwfVal list;
    if (!row(swf_under(W.p, at[0], at[1]), &list) || swf_get(W.p, list, "iNumTopHalfEntries").t != SWF_NUM) return;
    swfm_setn(list, "iPlatform", 0);
    const SwfVal arrow = swf_path(W.p, "MenuHolder.Menu_mc.MainListHolder.SelectionArrow"); /* beside the middle */
    if (s == OSK_UI_TITLE && arrow.t == SWF_OBJ) swfm_setb(arrow, "_visible", 0);
}

/* A slider's line is thin: a click just beside it counts, too. */
static void on_line(f32 at[2]) {
    static const f32 off[3] = {0.f, -7.f, 7.f};
    for (int i = 0; i < 3; i++) {
        const SwfVal c = swf_under(W.p, at[0], at[1] + off[i]);
        const char *n = c.t == SWF_OBJ ? swf_tostr(W.p, swf_get(W.p, c, "_name")) : "";
        if (strcmp(n, "track") && strcmp(n, "thumb")) continue;
        at[1] += off[i];
        return;
    }
}

/* Its list of things: there either button is a hand, or one takes, gives, buys, makes. */
static SwfVal things(OskUiScreen s) {
    return swf_path(W.p, s == OSK_UI_FAVORITES ? "MenuHolder.Menu_mc.ItemList" : s == OSK_UI_CRAFT ? "Menu.ItemList" : "Menu_mc.InventoryLists_mc.ItemsListHolder.List_mc");
}
static int on_thing(OskUiScreen s, SwfVal c) {
    SwfVal list;
    if (!row(c, &list)) return 0;
    const SwfVal t = things(s);
    return t.t == SWF_OBJ && t.o == list.o;
}

/* Can that list be gone through now? 2 = one to read, without a choice. */
static int goes(SwfVal list) {
    if (list.t != SWF_OBJ || swf_get(W.p, list, "iMaxScrollPosition").t == SWF_UNDEF || !swf_seen(list) || swf_tobool(W.p, swf_get(W.p, list, "bDisableInput"))) return 0;
    return !swf_tobool(W.p, swf_get(W.p, list, "bDisableSelection")) ? 1 : num(list, "iMaxScrollPosition") > 0.5f ? 2 : 0;
}
static int list_at(const f32 at[2], SwfVal *list) {
    const SwfVal c = P.used ? swf_under(W.p, at[0], at[1]) : swf_undef();
    return row(c, list) && swf_seen(c) ? goes(*list) : 0;
}
/* The wheel moves the choice in the list under the pointer, else where the cursor keys do. */
static u32 wheel(OskUiScreen s, const f32 at[2]) {
    SwfVal list;
    if (!P.notches) return 0;
    P.wheeled = 0;
    P.from[0] = P.at[0], P.from[1] = P.at[1];
    if (s == OSK_UI_LOCK || s == OSK_UI_TWEEN || s == OSK_UI_TRAIN) return P.notches = 0, 0u; /* nothing to go through; up and down open other menus in the second */
    if (s == OSK_UI_BOOK) return notch(OSK_BTN_LEFT, OSK_BTN_RIGHT); /* pages */
    if (s == OSK_UI_WAIT) return notch(OSK_BTN_RIGHT, OSK_BTN_LEFT); /* more hours, fewer */
    if (s == OSK_UI_BOX || s == OSK_UI_LEVELUP) return P.wheeled = 1, notch(OSK_BTN_LEFT, OSK_BTN_RIGHT); /* side by side */
    const int in = list_at(at, &list);
    const SwfVal keys = swf_focus(W.p);
    P.wheeled = in ? in == 1 : s == OSK_UI_SKILLS || goes(keys) == 1; /* (not where a movie asks yes or no: a click beside it is no yes) */
    if (!in) return keys.t == SWF_OBJ && swf_get(W.p, keys, "maximum").t == SWF_NUM ? notch(OSK_BTN_RIGHT, OSK_BTN_LEFT) /* a slider: how many */ : notch(OSK_BTN_UP, OSK_BTN_DOWN);
    if (!swf_tobool(W.p, swf_get(W.p, list, "listAnimating"))) swf_method(W.p, list, notch(1, 0) ? "moveSelectionUp" : "moveSelectionDown", 0, NULL);
    return 0;
}
int ui_mouse_wheeled(void) { return P.used && P.wheeled && click(); }
/* Where the wheel's choice is to be seen; 0 = in no list. */
static int chosen(f32 at[2]) {
    SwfVal list;
    char n[32];
    f32 b[4];
    if (!list_at(at, &list) && goes(list = swf_focus(W.p)) != 1) return 0;
    snprintf(n, sizeof n, "%d", (int)num(list, "iSelectedIndex"));
    snprintf(n, sizeof n, "Entry%d", (int)num(swf_get(W.p, swf_get(W.p, list, "EntriesA"), n), "clipIndex"));
    const SwfVal e = swf_get(W.p, list, n);
    if (e.t != SWF_OBJ || !swf_seen(e) || !swf_box(W.p, e, b)) return 0;
    const f32 to[2] = {b[0] + 0.25f * (b[2] - b[0]), 0.5f * (b[1] + b[3])};
    const SwfVal c = swf_under(W.p, to[0], to[1]);
    if (c.t != SWF_OBJ || c.o != e.o) return 0;
    at[0] = to[0], at[1] = to[1];
    return 1;
}
u32 ui_mouse_menu(OskUiScreen s, f32 dt) {
    f32 at[2];
    if (s == OSK_UI_MAP || s == OSK_UI_LOADING) return P.notches = P.wheeled = 0, 0u;
    if (P.of != W.p) P.of = W.p, P.down = P.wheeled = P.again = 0, P.wait = ROW_WAIT;
    if (s == OSK_UI_PAUSE && ui_journal_waits()) return P.m.click = P.m.back = P.notches = 0, 0u;
    place(at);
    if (s == OSK_UI_BOX || s == OSK_UI_TUTORIAL || s == OSK_UI_LEVELUP) return wheel(s, at);
    if (s == OSK_UI_TALK && W.ctx->talk && W.ctx->talk->speaking) P.notches = P.wheeled = 0;
    const u32 step = P.moved || P.m.click || P.m.back ? 0u : wheel(s, at);
    if (step || !P.used) return step;
    const SwfVal of = s == OSK_UI_CONTAINER ? swf_path(W.p, "Menu_mc") : swf_undef();
    const int own = of.t == SWF_OBJ && !swf_tobool(W.p, swf_method(W.p, of, "isViewingContainer", 0, NULL)); /* the player's things beside the chest's */
    const int hands = s == OSK_UI_INVENTORY || s == OSK_UI_MAGIC || s == OSK_UI_FAVORITES || own;
    const int takes = !own && (s == OSK_UI_CONTAINER || s == OSK_UI_BARTER || s == OSK_UI_GIFT || s == OSK_UI_CRAFT);
    if (s == OSK_UI_TALK && W.ctx->talk && W.ctx->talk->speaking) { /* on with it; there is no pointer */
        if (click()) swfm_call("DialogueMenu_mc.SkipText", 0, NULL);
        return back() ? OSK_BTN_CIRCLE : 0u;
    }
    if (P.m.click && P.wheeled && !key_at(at) && !chosen(at)) {
        P.wheeled = 0;
        if (s == OSK_UI_SKILLS) return click() ? OSK_BTN_CROSS : 0u;
    }
    const SwfVal at_it = P.moved || P.m.click ? swf_under(W.p, at[0], at[1]) : swf_undef();
    if (at_it.t == SWF_OBJ && swf_get(W.p, at_it, "clipIndex").t != SWF_UNDEF && !swf_seen(at_it)) { /* a list that has yet to come is there already */
        P.m.click = 0;
        return back() ? OSK_BTN_CIRCLE : 0u;
    }
    if (P.moved || P.m.click) stays(s, at);
    if (P.down && !P.m.down) swf_mouse(W.p, P.moved ? at[0] : P.on[0], P.moved ? at[1] : P.on[1], 0), P.down = 0;
    else if (P.moved) swf_mouse(W.p, at[0], at[1], -1);
    if (P.moved && P.again) {
        SwfVal list;
        if (row(swf_hover(W.p), &list)) swf_method(W.p, swf_hover(W.p), "onRollOver", 0, NULL);
        P.again = 0;
    }
    if (s == OSK_UI_WAIT && P.m.down && ui_wait_mouse(at)) return P.m.click = 0, 0u;
    if (back()) return hands && on_thing(s, swf_under(W.p, at[0], at[1])) ? OSK_BTN_L : OSK_BTN_CIRCLE;
    if (!click()) {
        if (P.wheeled) P.wait = ROW_WAIT;
        else moves_on(dt);
        return 0;
    }
    const u32 key = key_at(at);
    if (key) return key;
    if (s == OSK_UI_BOOK) return at[0] < 480.f ? OSK_BTN_LEFT : OSK_BTN_RIGHT;
    if (s == OSK_UI_SKILLS) return ui_skills_mouse(at) ? OSK_BTN_CROSS : 0u;
    P.down = 1;
    if (!P.wheeled) on_line(at);
    P.on[0] = at[0], P.on[1] = at[1];
    if (!swf_mouse(W.p, at[0], at[1], 1)) P.drags = hands || takes;
    else if ((hands || s == OSK_UI_CONTAINER) && on_thing(s, swf_hover(W.p))) return hands ? OSK_BTN_R : OSK_BTN_CROSS; /* (the others' movies do it themselves) */
    return 0;
}
#endif
