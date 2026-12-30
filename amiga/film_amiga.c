/* The film with the logo of the makers, before the title: Data/intro.film. The converter makes it from the player's own
 * BGS_Logo.bik; amiga/pc/film.py says how it is laid out. Without the file, or with "intro = 0" in Settings.txt, there is none.
 * It runs when everything is loaded, so that nothing holds it up. Any key and any mouse button ends it. */
#include "amiga.h"
#include "core/log.h"
#include "core/os.h"
#include "gfx/gfx.h"
#include "platform/input.h"
#include "png_amiga.h"
#include "ui/ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEAD 64u
#define SCREEN_W 960.f /* osk_gfx_ui_quad's */
#define SCREEN_H 544.f

typedef struct Film {
    const u8 *at, *end;       /* the packed pictures */
    u32 fw, fh, x, y, w, h;   /* the film, and the part of it that is not always black */
    u32 done, colour[256];    /* pictures unpacked; the colour of each grey */
    u32 *grey, *step, *rgba;  /* the picture now, what it differs from the last one, and in colours */
    int image;
} Film;

static u32 le(const u8 *p, int n) {
    u32 v = 0;
    while (n--) v = v << 8 | p[n];
    return v;
}
static int unpack(Film *f) {
    const u32 n = f->w * f->h;
    const u32 left = (u32)(f->end - f->at), size = left >= 4 ? le(f->at, 4) : 0;
    if (!size || size > left - 4 || am_inflate(f->at + 4, (long)size, (u8 *)f->step, (long)n) != (long)n) return 0;
    for (u32 i = 0; i < n / 4; i++) { /* four greys at once, each by itself */
        const u32 a = f->grey[i], b = f->step[i];
        f->grey[i] = ((a & 0x7F7F7F7Fu) + (b & 0x7F7F7F7Fu)) ^ ((a ^ b) & 0x80808080u);
    }
    f->at += 4 + size;
    f->done++;
    return 1;
}
static void show(Film *f, int black) {
    int image = -1;
    if (!black) {
        const u8 *g = (const u8 *)f->grey;
        for (u32 i = 0; i < f->w * f->h; i++) f->rgba[i] = f->colour[g[i]];
        image = osk_gfx_ui_image(f->rgba, f->w, f->h, 0, 1);
    }
    const f32 kx = SCREEN_W / (f32)f->fw, ky = SCREEN_H / (f32)f->fh;
    osk_gfx_begin_frame();
    osk_gfx_black();
    if (image > 0) osk_gfx_ui_quad(image, (f32)f->x * kx, (f32)f->y * ky, (f32)f->w * kx, (f32)f->h * ky, 0.f, 0.f, 1.f, 1.f, ~0u);
    osk_gfx_end_frame();
    if (f->image > 0) osk_gfx_ui_image_free(f->image); /* the one before */
    f->image = image;
}
static int play(Film *f, u32 frames, u32 num, u32 den, const s16 *sound, u32 samples, f32 volume) {
    OskInput pad;
    u32 shown = 0, us_unpack = 0, worst = 0, us_show = 0;
    const int fps = osk_am_fps;
    osk_am_fps = 0;
    osk_input_poll(&pad);
    osk_am_key_hit(); /* what was pressed while the game loaded does not count */
    show(f, 1);
    if (samples) am_film_sound(sound, samples, volume);
    const u64 t0 = osk_os_time_us(), length = (u64)frames * den * 1000000u / num;
    u64 start = 0;
    while (samples && !(start = am_film_heard()) && osk_os_time_us() - t0 < 400000u) osk_os_sleep_us(2000);
    if (!start) start = osk_os_time_us();
    int ended = 0, good = 1;
    while (good && !ended) {
        const u64 now = osk_os_time_us(), t = now > start ? now - start : 0;
        u32 want = (u32)(t * num / den / 1000000u) + 1;
        if (t >= length) break;
        if (want > frames) want = frames;
        if (want > f->done) {
            while (f->done < want && good) {
                const u64 a = osk_os_time_us();
                good = unpack(f);
                const u32 us = (u32)(osk_os_time_us() - a);
                us_unpack += us;
                if (us > worst) worst = us;
            }
            const u64 a = osk_os_time_us();
            if (good) show(f, 0), shown++;
            us_show += (u32)(osk_os_time_us() - a);
        } else osk_os_sleep_us(2000);
        osk_input_poll(&pad);
        ended = osk_am_key_hit() >= 0;
    }
    show(f, 1);
    const int quiet = !samples || am_film_sound(NULL, 0, 0.f);
    osk_am_fps = fps;
    if (!good) OSK_LOGW("intro: picture %u cannot be read", (unsigned)f->done);
    OSK_LOGI("intro: %u of %u pictures shown%s, to unpack one %u us (at most %u), to show it %u us", (unsigned)shown, (unsigned)frames,
             ended ? ", ended by the player" : "", (unsigned)(us_unpack / (f->done ? f->done : 1)), (unsigned)worst, (unsigned)(us_show / (shown ? shown : 1)));
    return quiet;
}
void osk_am_film(f32 volume) {
    FILE *in = am_setting("intro", 1) ? fopen("ux0:data/opensk/intro.film", "rb") : NULL;
    if (!in) return;
    fseek(in, 0, SEEK_END);
    const long n = ftell(in);
    rewind(in);
    u8 *b = n > (long)HEAD && n < 64l << 20 ? (u8 *)malloc((size_t)n) : NULL;
    const int read = b && fread(b, 1, (size_t)n, in) == (size_t)n;
    fclose(in);
    int quiet = 1;
    Film f;
    memset(&f, 0, sizeof f);
    if (read && !memcmp(b, "OSKF", 4) && le(b + 4, 4) == 1) {
        f.fw = le(b + 8, 2), f.fh = le(b + 10, 2), f.x = le(b + 12, 2), f.y = le(b + 14, 2), f.w = le(b + 16, 2), f.h = le(b + 18, 2);
        const u32 frames = le(b + 20, 4), num = le(b + 24, 4), den = le(b + 28, 4), rate = le(b + 32, 4), samples = le(b + 36, 4);
        const u32 size = f.w * f.h, room = (u32)n - HEAD;
        if (f.fw && f.fh && size && !(f.w & 3) && f.x + f.w <= f.fw && f.y + f.h <= f.fh && f.w <= 1024 && f.h <= 1024 && frames && frames < 4096 &&
            num && den && den < 100000u && samples <= room / 4) {
            s16 *sound = (s16 *)(void *)(b + HEAD);
            for (u32 i = 0; i < samples * 2; i++) sound[i] = (s16)le(b + HEAD + i * 2, 2);
            for (u32 i = 0; i < 256; i++) {
                u8 *c = (u8 *)&f.colour[i];
                for (int k = 0; k < 3; k++) c[k] = (u8)(i * b[40 + k] / 128 > 255 ? 255 : i * b[40 + k] / 128);
                c[3] = 255;
            }
            f.at = b + HEAD + samples * 4, f.end = b + n;
            f.grey = (u32 *)calloc(1, size), f.step = (u32 *)malloc(size), f.rgba = (u32 *)malloc(size * 4);
            if (f.grey && f.step && f.rgba) quiet = play(&f, frames, num, den, sound, rate == OSK_AM_FILM_RATE ? samples : 0, volume);
            free(f.grey), free(f.step), free(f.rgba);
            if (f.image > 0) osk_gfx_ui_image_free(f.image);
        } else OSK_LOGW("intro: intro.film is damaged");
    } else OSK_LOGW("intro: intro.film cannot be read");
    if (quiet) free(b); /* else the mixer stands still in the middle of it */
}
