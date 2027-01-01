/* The game's keys, which the settings' control list can change (ui/ui.h). Menus have their own, which stay
 * (input_amiga.c), and so do the keys that are not here: W, A, S, D, Esc, the cursor keys, F5, F9 and F10. */
#include <stdio.h>
#include <string.h>

#include "ui/ui.h"
#include "ui/ui_data.h"

enum { K_TILDE = 0, K_ENTER = 0x43, K_RETURN = 0x44, K_LSHIFT = 0x60, K_RSHIFT = 0x61 };
#define SAVED_TILDE 0xFF /* in the settings 0 is "the usual one" */

/* raw key codes are places on the keyboard */
static const u8 k_plain[OSK_ACT_ALL] = {
    [OSK_ACT_LEFT_HAND] = OSK_AM_MOUSE_RIGHT, [OSK_ACT_RIGHT_HAND] = OSK_AM_MOUSE_LEFT,
    [OSK_ACT_ACTIVATE] = 0x12, /* E */
    [OSK_ACT_READY] = 0x13,    /* R */
    [OSK_ACT_TWEEN] = 0x42,    /* Tab */
    [OSK_ACT_POV] = 0x23,      /* F */
    [OSK_ACT_JUMP] = 0x40,     /* space */
    [OSK_ACT_SPRINT] = K_LSHIFT,
    [OSK_ACT_SHOUT] = 0x32,    /* X */
    [OSK_ACT_SNEAK] = 0x33,    /* C */
    [OSK_ACT_JOURNAL] = 0x26,  /* J, beside Esc */
    [OSK_ACT_WAIT] = 0x14,     /* T */
    /* those one can open at once, as on the PC */
    [OSK_ACT_FAVORITES] = 0x10, /* Q */
    [OSK_ACT_INVENTORY] = 0x17, /* I */
    [OSK_ACT_MAGIC] = 0x19,     /* P */
    [OSK_ACT_MAP] = 0x37,       /* M */
    [OSK_ACT_SKILLS] = 0x3A,    /* slash */
};
static u8 *saved(int action) {
    OskUiSettings *s = osk_ui_settings();
    OSK_STATIC_ASSERT(OSK_ACT_ALL <= sizeof s->keys, "a key for every action");
    return &s->keys[action];
}

/* picture: in the journal's movie; word: in a text, NULL = the picture's name */
static const struct { u8 key; const char *picture, *word; } k_named[] = {
    {0x40, "PS3_Y", "Space"}, /* (swf/amiga_keys.h; the movie shows its own "Space" as an unknown key, and "Backspace" and "Delete" too) */
    {0x42, "Tab", NULL}, {K_RETURN, "Enter", "Return"},
    {0x50, "F1", NULL}, {0x51, "F2", NULL}, {0x52, "F3", NULL}, {0x53, "F4", NULL}, {0x55, "F6", NULL}, {0x56, "F7", NULL}, {0x57, "F8", NULL},
    {K_LSHIFT, "L-Shift", "Shift"}, {0x63, "L-Ctrl", "Ctrl"}, {0x64, "L-Alt", "Alt"}, {0x65, "R-Alt", "Alt"},
    {K_TILDE, "Tilde", NULL}, {0x46, "AmiDel", "Del"}, {0x5F, "AmiHelp", "Help"}, /* (AmiDel, AmiHelp: swf/amiga_keys.h) */
    {0x5C, "NumPadDivide", "Num /"}, {0x5D, "NumPadMult", "Num *"},
    {OSK_AM_MOUSE_LEFT, "Mouse1", "the left mouse button"}, {OSK_AM_MOUSE_RIGHT, "Mouse2", "the right mouse button"},
    {OSK_AM_MOUSE_MIDDLE, "Mouse3", "the middle mouse button"},
};
static const struct { char c; const char *picture; } k_signs[] = {
    {',', "Comma"}, {'.', "Period"}, {'-', "Hyphen"}, {'/', "Slash"}, {';', "Semicolon"}, {'\'', "Quotesingle"}, {'[', "Bracketleft"},
    {']', "Bracketright"}, {'\\', "Backslash"}, {'=', "Equal"},
};

static int one_of_two(int k) { return k == K_RSHIFT ? K_LSHIFT : k == K_ENTER ? K_RETURN : k; }
/* What is written on a key of the main block; not on the number pad, whose digits are other keys. */
static int sign_on(int k) {
    const int pad = k == 0x0F || (k >= 0x1D && k <= 0x1F) || (k >= 0x2D && k <= 0x2F) || (k >= 0x3C && k <= 0x3F);
    const int c = k < 0x40 && !pad ? osk_am_key_char(k) : 0;
    return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;
}
static int stays(int k) { return k == 0x11 || (k >= 0x20 && k <= 0x22); } /* W A S D */

const char *osk_am_key_picture(int k) {
    static char one[2];
    k = one_of_two(k);
    for (u32 i = 0; i < OSK_ARRAY_COUNT(k_named); i++)
        if (k_named[i].key == k) return k_named[i].picture;
    const int c = sign_on(k);
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return one[0] = (char)c, one;
    for (u32 i = 0; c && i < OSK_ARRAY_COUNT(k_signs); i++)
        if (k_signs[i].c == c) return k_signs[i].picture;
    return NULL;
}
int osk_am_key(int action) {
    if (action < 0 || action >= OSK_ACT_ALL) return -1;
    const int k = *saved(action);
    return k == SAVED_TILDE ? K_TILDE : k ? k : k_plain[action];
}
int osk_am_key_plain(int k) {
    k = one_of_two(k);
    for (int i = 0; i < OSK_ACT_ALL; i++)
        if (k_plain[i] == k) return i;
    return -1;
}
int osk_am_key_set(int action, int k) {
    const int was = osk_am_key(action);
    k = one_of_two(k);
    if (was < 0 || k < 0 || stays(k) || !osk_am_key_picture(k)) return 0;
    for (int i = 0; i < OSK_ACT_ALL; i++)
        if (i != action && osk_am_key(i) == k) *saved(i) = was == K_TILDE ? SAVED_TILDE : (u8)was;
    *saved(action) = k == K_TILDE ? SAVED_TILDE : (u8)k;
    return 1;
}
const char *osk_am_key_word(int action) {
    static char one[2];
    const int k = osk_am_key(action);
    for (u32 i = 0; i < OSK_ARRAY_COUNT(k_named); i++)
        if (k_named[i].key == k) return ui_say(k_named[i].word ? k_named[i].word : k_named[i].picture);
    one[0] = (char)sign_on(k);
    return one;
}
