/* The shadows of houses, trees and rocks (Amiga, the switch "Object Shadows").
 *
 * A shadow map, but not one the graphics chip draws: a second picture of the whole scene costs the processor more than it has.
 * It draws the things' triangles by itself instead, a few thousand a frame, into a plan of the country as the sun sees it: each
 * texel is one ray of the sun, numbered by where it meets the level z0, with the height of the highest thing on it. The programs
 * of the land and of what stands on it look their places up there (gles_core.c, PF_SHADE), so there is not one draw more. The
 * sun moves slowly and what is drawn here stands still: a new plan every ten or twenty seconds will do. */
#include "gles.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "core/log.h"
#include "gfx/gfx.h"

#define STEP 16.f        /* a texel of the plan */
#define SPAN 8192.f      /* how much land there are shadows on */
#define GRID 128.f       /* the land's own corners */
#define HN ((int)(SPAN / GRID) + 1)
#define QN 1024          /* the plan, at most */
#define ABOVE 700.f      /* what stands on the land gets them up to that height */
#define EMPTY (-32768)
#define LIFT 12.f        /* a thing has to be that far above a place to darken it */
#define MIN_SUN .12f     /* the sun's height (sine) below which there are none .. */
#define FULL_SUN .22f    /* .. and from which on they are complete */
#define CASTERS 3072
#define FAR_OFF 2600.f   /* the player that far from the plan's middle: it is of no use */

typedef struct Caster { OskGpuMesh mesh; u32 sub; f32 w[12]; } Caster;
typedef struct Rays { s16 *z; f32 ox, oy, z0, sx, sy; int w, h, ok; OskGpuTexture tex; } Rays; /* the plan */

static struct {
    int hidden;              /* the map is open */
    int on, state, shown;    /* state: 0 idle, 1 wants the casters, 2 draws them, 3 uploads the plan */
    Rays r[2];               /* [cur]: the one that is shown */
    u32 cur, n, at;
    Caster *c;
    f32 ox, oy, cx, cy, last_ox, last_oy, sun[3], map_sun[3], strength, next;
    f32 fade;
    u64 t_last, t_done, t_begin;
    u32 tris, spent, slices, worst, hash;
    f32 (*v)[3];             /* the corners of one part */
    u32 vcap;
    f32 q[3][4], qp[4];      /* a place as seen from the eye -> its ray, in texels, and its height; a texel's share of the plan, how dark */
    u8 *px;
} S;

static u64 now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (u64)t.tv_sec * 1000000u + (u64)t.tv_nsec / 1000u;
}

void osk_gfx_set_thing_shadows(int on) {
    on = on != 0;
    if (on && !S.c) {
        S.c = (Caster *)malloc(CASTERS * sizeof *S.c);
        S.px = (u8 *)malloc(QN * QN * 2u);
        S.r[0].z = (s16 *)malloc(QN * QN * 2u), S.r[1].z = (s16 *)malloc(QN * QN * 2u);
        if (!S.c || !S.px || !S.r[0].z || !S.r[1].z) {
            OSK_LOGW("gles: no memory for the shadows of things");
            free(S.c), free(S.px), free(S.r[0].z), free(S.r[1].z);
            memset(&S, 0, sizeof S);
            return;
        }
    }
    if (on != S.on) S.shown = S.state = 0, S.r[0].ok = S.r[1].ok = 0;
    S.on = on;
}

int osk_gfx_shadow_wants_casters(void) { return S.on && S.state == 1 ? OSK_SH_WANT_STATIC : 0; }
void osk_gfx_shadow_area(OskFrameView *v) {
    v->shadow_center[0] = S.cx, v->shadow_center[1] = S.cy, v->shadow_center[2] = v->cam_pos[2];
    v->shadow_radius = SPAN * .6f, v->shadow_far = SPAN * .5f;
}

/* How much sun there is at a place, 0..1. */
f32 osk_gfx_sun_at(const f32 p[3]) {
    const Rays *r = &S.r[S.cur];
    if (!S.on || !S.shown || !r->ok) return 1.f;
    const f32 h = p[2] - r->z0;
    const int x = (int)((p[0] - r->sx * h - r->ox) * (1.f / STEP)), y = (int)((p[1] - r->sy * h - r->oy) * (1.f / STEP));
    if (x < 1 || y < 1 || x >= r->w - 1 || y >= r->h - 1) return 1.f;
    u32 hit = 0;
    for (int j = -1; j <= 1; j++)
        for (int i = -1; i <= 1; i++) hit += (f32)r->z[(y + j) * r->w + x + i] > h + LIFT;
    return 1.f - (f32)hit * (1.f / 9.f) * S.strength;
}

/* One triangle, corners in texels of the plan. What is see-through in places (leaves) takes every second texel. */
static void tri(const Rays *r, const f32 *a, const f32 *b, const f32 *c, int leaf, u32 odd) {
    f32 x0 = a[0], x1 = a[0], y0 = a[1], y1 = a[1];
    if (b[0] < x0) x0 = b[0]; else x1 = b[0];
    if (c[0] < x0) x0 = c[0]; else if (c[0] > x1) x1 = c[0];
    if (b[1] < y0) y0 = b[1]; else y1 = b[1];
    if (c[1] < y0) y0 = c[1]; else if (c[1] > y1) y1 = c[1];
    if (x1 < 0.f || y1 < 0.f || x0 >= (f32)r->w || y0 >= (f32)r->h) return;
    if (x0 < 0.f) x0 = 0.f;
    if (y0 < 0.f) y0 = 0.f;
    if (x1 > (f32)r->w) x1 = (f32)r->w;
    if (y1 > (f32)r->h) y1 = (f32)r->h;
    const int i0 = (int)(x0 + .5f), i1 = (int)(x1 + .5f), j0 = (int)(y0 + .5f), j1 = (int)(y1 + .5f);
    const f32 ex = b[0] - a[0], ey = b[1] - a[1], fx = c[0] - a[0], fy = c[1] - a[1], area = ex * fy - ey * fx;
    if (i0 >= i1 || j0 >= j1 || (area < .02f && area > -.02f)) { /* between the middles of the texels: the one it is in */
        if (x1 - x0 > 2.f || y1 - y0 > 2.f) return;
        const int x = (int)(.5f * (x0 + x1)), y = (int)(.5f * (y0 + y1));
        if (x >= r->w || y >= r->h || (leaf && ((u32)(x ^ y) ^ odd) & 1u)) return;
        s16 *q = r->z + y * r->w + x;
        const s16 z = (s16)((a[2] + b[2] + c[2]) * (1.f / 3.f));
        if (z > *q) *q = z;
        return;
    }
    const f32 k = 1.f / area, px = (f32)i0 + .5f - a[0], py = (f32)j0 + .5f - a[1];
    /* the shares of b and c, and the height, at the first texel, then what a step right and a step up add */
    const f32 ux = fy * k, uy = -fx * k, vx = -ey * k, vy = ex * k, zb = b[2] - a[2], zc = c[2] - a[2];
    const f32 zx = ux * zb + vx * zc, zy = uy * zb + vy * zc;
    f32 u = px * ux + py * uy, v = px * vx + py * vy, z = a[2] + px * zx + py * zy;
    s16 *row = r->z + j0 * r->w;
    for (int j = j0; j < j1; j++, u += uy, v += vy, z += zy, row += r->w) {
        f32 u1 = u, v1 = v, z1 = z;
        for (int i = i0; i < i1; i++, u1 += ux, v1 += vx, z1 += zx) {
            if (u1 < 0.f || v1 < 0.f || u1 + v1 > 1.f || (leaf && ((u32)(i ^ j) ^ odd) & 1u)) continue;
            const s16 h = (s16)z1;
            if (h > row[i]) row[i] = h;
        }
    }
}

/* The triangles of one part of a thing; returns how many. */
static u32 part(const Rays *r, const Caster *c) {
    const GlMesh *g = gl_mesh_get(c->mesh);
    if (!g || !g->cpu || g->terrain || c->sub >= g->sub_count) return 0;
    const GlSub *d = &g->subs[c->sub];
    if (d->kind != K_LIT || d->blend || d->decal || !d->index_count) return 0;
    u32 first = d->index_first, count = d->index_count;
    const f32 *W = c->w, sc = sqrtf(W[0] * W[0] + W[4] * W[4] + W[8] * W[8]);
    for (u32 l = 0; l < g->levels && g->lod_err[l] * sc <= .7f * STEP && d->lod_count[l]; l++) first = d->lod_first[l], count = d->lod_count[l];
    /* the thing's own numbers -> texels of the plan */
    f32 M[3][4];
    for (int i = 0; i < 3; i++) {
        M[i][3] = W[i * 4 + 3];
        for (int j = 0; j < 3; j++) M[i][3] += W[i * 4 + j] * g->pos_bias[j], M[i][j] = W[i * 4 + j] * g->pos_scale[j];
    }
    M[2][3] -= r->z0;
    for (int j = 0; j < 4; j++) M[0][j] = (M[0][j] - r->sx * M[2][j]) * (1.f / STEP), M[1][j] = (M[1][j] - r->sy * M[2][j]) * (1.f / STEP);
    M[0][3] -= r->ox * (1.f / STEP), M[1][3] -= r->oy * (1.f / STEP);
    { /* beside the plan? */
        const f32 *o = d->sphere, reach = o[3] * sc * (1.f / STEP);
        f32 c[3];
        for (int i = 0; i < 3; i++) c[i] = W[i * 4] * o[0] + W[i * 4 + 1] * o[1] + W[i * 4 + 2] * o[2] + W[i * 4 + 3];
        const f32 h = c[2] - r->z0, x = (c[0] - r->sx * h - r->ox) * (1.f / STEP), y = (c[1] - r->sy * h - r->oy) * (1.f / STEP);
        const f32 rx = reach * (1.f + fabsf(r->sx)), ry = reach * (1.f + fabsf(r->sy));
        if (x + rx < 0.f || y + ry < 0.f || x - rx > (f32)r->w || y - ry > (f32)r->h) return 0;
    }
    const u16 *ix = (const u16 *)(const void *)(g->cpu + g->cpu_ib) + first;
    u32 lo = ~0u, hi = 0;
    for (u32 i = 0; i < count; i++) {
        if (ix[i] < lo) lo = ix[i];
        if (ix[i] > hi) hi = ix[i];
    }
    if (hi < lo) return 0;
    if (hi - lo + 1u > S.vcap) {
        const u32 cap = hi - lo + 1025u;
        void *t = realloc(S.v, cap * sizeof *S.v);
        if (!t) return 0;
        S.v = (f32(*)[3])t, S.vcap = cap;
    }
    const u32 st = osk_vertex_stride(g->layout);
    const u8 *s = g->cpu + d->vertex_off + lo * st;
    for (u32 i = 0; i <= hi - lo; i++, s += st) {
        const s16 *q = (const s16 *)(const void *)s;
        const f32 x = q[0], y = q[1], z = q[2];
        for (int k = 0; k < 3; k++) S.v[i][k] = M[k][0] * x + M[k][1] * y + M[k][2] * z + M[k][3];
    }
    const int leaf = (d->at || (d->pflags & PF_AT)) && !d->solid;
    for (u32 i = 0; i + 2 < count; i += 3) tri(r, S.v[ix[i] - lo], S.v[ix[i + 1] - lo], S.v[ix[i + 2] - lo], leaf, i / 3u >> 1);
    return count / 3u;
}

/* The plan that has every ray that meets the land around the player, or what stands on it. */
static int begin(const OskFrameView *v) {
    Rays *r = &S.r[S.cur ^ 1u];
    f32 lo = 1e9f, hi = -1e9f, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    r->sx = S.sun[0] / S.sun[2], r->sy = S.sun[1] / S.sun[2];
    const int c0 = (int)floorf(S.ox / 4096.f), c1 = (int)floorf((S.ox + SPAN - 1.f) / 4096.f), d0 = (int)floorf(S.oy / 4096.f), d1 = (int)floorf((S.oy + SPAN - 1.f) / 4096.f);
    for (int cy = d0; cy <= d1; cy++)
        for (int cx = c0; cx <= c1; cx++) {
            const f32 *z = gl_land(cx, cy);
            for (int y = 0; z && y < 33; y += 2)
                for (int x = 0; x < 33; x += 2) {
                    const f32 wx = (f32)cx * 4096.f + (f32)x * GRID, wy = (f32)cy * 4096.f + (f32)y * GRID, h = z[y * 33 + x];
                    if (wx < S.ox || wy < S.oy || wx > S.ox + SPAN || wy > S.oy + SPAN) continue;
                    lo = fminf(lo, h), hi = fmaxf(hi, h);
                    for (int k = 0; k < 2; k++) {
                        const f32 up = h + (f32)k * ABOVE, qx = wx - r->sx * up, qy = wy - r->sy * up;
                        x0 = fminf(x0, qx), x1 = fmaxf(x1, qx), y0 = fminf(y0, qy), y1 = fmaxf(y1, qy);
                    }
                }
        }
    if (hi < lo) return 0;
    r->z0 = .5f * (lo + hi);
    x0 += r->sx * r->z0, x1 += r->sx * r->z0, y0 += r->sy * r->z0, y1 += r->sy * r->z0;
    const f32 most = (QN - 4) * STEP, mx = v->cam_pos[0] - r->sx * (v->cam_pos[2] - r->z0), my = v->cam_pos[1] - r->sy * (v->cam_pos[2] - r->z0);
    if (x1 - x0 > most) x0 = fminf(fmaxf(mx - .5f * most, x0), x1 - most), x1 = x0 + most;
    if (y1 - y0 > most) y0 = fminf(fmaxf(my - .5f * most, y0), y1 - most), y1 = y0 + most;
    r->ox = floorf(x0 / STEP) * STEP - STEP, r->oy = floorf(y0 / STEP) * STEP - STEP;
    r->w = ((int)((x1 - r->ox) / STEP) + 2) & ~1, r->h = (int)((y1 - r->oy) / STEP) + 2;
    for (int i = 0, n = r->w * r->h; i < n; i++) r->z[i] = EMPTY;
    r->ok = 0;
    return 1;
}

/* The heights as two bytes, for the graphics chip has no single numbers of 16 bits that one can rely on. */
static void upload(Rays *r) {
    for (int x = 0; x < r->w; x++) r->z[x] = r->z[(r->h - 1) * r->w + x] = EMPTY; /* what is beside the plan gets its edge */
    for (int y = 0; y < r->h; y++) r->z[y * r->w] = r->z[y * r->w + r->w - 1] = EMPTY;
    u8 *o = S.px;
    for (int i = 0, n = r->w * r->h; i < n; i++, o += 2) {
        const u32 h = (u32)(r->z[i] + 32768);
        o[0] = (u8)(h >> 8), o[1] = (u8)h;
    }
    if (r->tex) gl_tex_free(r->tex);
    r->tex = gl_tex_make(S.px, (u32)r->w, (u32)r->h, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, 0);
}

static void from_eye(const OskFrameView *v) {
    const Rays *r = &S.r[S.cur];
    const f32 k = 1.f / STEP, up = v->cam_pos[2] - r->z0;
    const f32 q[3][4] = {{k, 0.f, -r->sx * k, (v->cam_pos[0] - r->sx * up - r->ox) * k}, {0.f, k, -r->sy * k, (v->cam_pos[1] - r->sy * up - r->oy) * k}, {0.f, 0.f, 1.f, up + 32768.f + LIFT}};
    memcpy(S.q, q, sizeof q);
    S.qp[0] = 1.f / (f32)r->w, S.qp[1] = 1.f / (f32)r->h, S.qp[2] = S.strength * S.fade;
}

/* Called with every picture of the game, before anything is drawn. */
void gl_shade_frame(const OskFrameView *v, const OskDrawList *list) {
    if (!S.on) return;
    const u64 t0 = now_us();
    const f32 dt = S.t_last ? fminf((f32)(t0 - S.t_last) * 1e-6f, .2f) : 0.f;
    S.t_last = t0;
    S.hidden = v->world_map || v->local_map;
    if (S.hidden) return;
    if (v->interior || v->sun_dir[2] < MIN_SUN) {
        S.shown = S.state = 0, S.r[0].ok = S.r[1].ok = 0;
        return;
    }
    const f32 mx = v->cam_pos[0], my = v->cam_pos[1];
    if (S.shown) from_eye(v);
    f32 far = S.shown ? fmaxf(fabsf(mx - (S.last_ox + .5f * SPAN)), fabsf(my - (S.last_oy + .5f * SPAN))) : 1e9f;
    if (far > FAR_OFF) S.shown = 0, far = 1e9f;
    if (S.state > 1 && (fabsf(mx - S.cx) > FAR_OFF || fabsf(my - S.cy) > FAR_OFF)) S.state = 0;
    if (S.shown && S.fade < 1.f) S.fade = fminf(S.fade + dt, 1.f);
    /* more time a frame for who runs away from the plan, or the next one is not there before this one ends */
    const u64 until = t0 + (S.shown ? 2500u + (u32)(5000.f * fminf(fmaxf((far - 900.f) * (1.f / 900.f), 0.f), 1.f)) : 6000u);
    if (S.state == 0) {
        if (!S.shown || (S.fade >= 1.f && (far > 700.f || t0 - S.t_done > 2500000u))) {
            /* the middle on a corner of the land, a little ahead of who walks */
            const f32 fx = -v->view[8], fy = -v->view[9], l = sqrtf(fx * fx + fy * fy), k = l > 1e-3f && far > 700.f ? 500.f / l : 0.f;
            S.ox = S.last_ox, S.oy = S.last_oy;
            if (far > 700.f) S.ox = floorf((mx + fx * k - .5f * SPAN) / GRID) * GRID, S.oy = floorf((my + fy * k - .5f * SPAN) / GRID) * GRID;
            S.cx = S.ox + .5f * SPAN, S.cy = S.oy + .5f * SPAN;
            S.state = 1, S.t_begin = t0, S.spent = S.slices = S.worst = 0;
        }
        return;
    }
    if (S.state == 1) {
        if (!list->shadow_has_static || !list->shadow_casters) return;
        const f32 *d = v->sun_dir, l = 1.f / sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        for (int i = 0; i < 3; i++) S.sun[i] = d[i] * l;
        S.next = fminf((S.sun[2] - MIN_SUN) * (1.f / (FULL_SUN - MIN_SUN)), 1.f);
        u32 hash = 0;
        S.n = 0;
        for (u32 i = 0; i < list->shadow_static_count && S.n < CASTERS; i++) {
            const OskDrawItem *it = &list->shadow_casters[i];
            if (it->pass == OSK_PASS_TERRAIN || !it->world) continue;
            Caster *c = &S.c[S.n++];
            c->mesh = it->mesh, c->sub = it->submesh;
            memcpy(c->w, it->world, sizeof c->w);
            hash = (hash ^ c->mesh ^ c->sub << 12) * 0x9E3779B1u + (u32)(s32)c->w[3] + ((u32)(s32)c->w[7] << 16);
        }
        /* nothing has come or gone, the player is where he was and so is the sun: it can stay as it is */
        if (S.shown && hash == S.hash && S.ox == S.last_ox && S.oy == S.last_oy && S.sun[0] * S.map_sun[0] + S.sun[1] * S.map_sun[1] + S.sun[2] * S.map_sun[2] > .9995f) {
            S.state = 0, S.t_done = t0;
            return;
        }
        S.hash = hash;
        memcpy(S.map_sun, S.sun, sizeof S.sun);
        S.at = S.tris = 0;
        S.state = begin(v) ? 2 : 0;
    } else if (S.state == 2) {
        u32 n = 0;
        while (S.at < S.n) {
            n += 60u + part(&S.r[S.cur ^ 1u], &S.c[S.at++]);
            if (n > 600u) {
                S.tris += n, n = 0;
                if (now_us() >= until) break;
            }
        }
        S.tris += n;
        if (S.at >= S.n) S.state = 3;
    } else {
        Rays *r = &S.r[S.cur ^ 1u];
        upload(r);
        S.last_ox = S.ox, S.last_oy = S.oy;
        if (!S.shown) S.fade = 0.f;
        S.cur ^= 1u, r->ok = 1;
        S.shown = r->tex != 0, S.state = 0;
        S.strength = S.next;
        S.t_done = t0;
        from_eye(v);
    }
    const u32 us = (u32)(now_us() - t0);
    S.spent += us, S.slices++, S.worst = us > S.worst ? us : S.worst;
    if (S.state == 0 && S.shown) {
        static u32 said;
        if (said++ < 6u || !(said & 31u))
            OSK_LOGI("gles: shadows of %u things, %u triangles, plan %dx%d: %u us in %u frames (at most %u), %u ms", (unsigned)S.n, (unsigned)S.tris, S.r[S.cur].w, S.r[S.cur].h,
                     (unsigned)S.spent, (unsigned)S.slices, (unsigned)S.worst, (unsigned)((t0 - S.t_begin) / 1000u));
    }
}

int gl_shade_on(void) { return S.on && S.shown && !S.hidden; }
void gl_shade_bind(GlProg *p, const f32 M[12]) { /* M: the thing's own numbers -> place - eye */
    if (p->uQ < 0) return;
    f32 q[3][4];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++) q[i][j] = S.q[i][0] * M[j] + S.q[i][1] * M[4 + j] + S.q[i][2] * M[8 + j] + (j == 3 ? S.q[i][3] : 0.f);
    glUniform4fv(p->uQ, 3, q[0]);
    gl_frag4(p, 2, p->uQp, S.qp);
    gl_bind_tex(5, S.r[S.cur].tex, g_gl.white_h, 3);
}
