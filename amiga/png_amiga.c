/* A small PNG reader for the start picture: grey, colour, palette, with or without see-through parts, 1 to 16 bits,
 * not interlaced. The picture comes back as red, green, blue bytes over black. */
#include "png_amiga.h"
#include <stdlib.h>
#include <string.h>

typedef struct { const unsigned char *p; long n, at; unsigned bits; int have, bad; unsigned char *out; long on, ocap; } Inf;
#define FAST 9 /* codes up to this long are looked up at once: length << 9 | symbol, 0 = a longer one */
typedef struct { short count[16], symbol[288]; unsigned short fast[1 << FAST]; } Huff;

static unsigned take(Inf *s, int n) {
    while (s->have < n) {
        if (s->at >= s->n) { s->bad = 1; return 0; }
        s->bits |= (unsigned)s->p[s->at++] << s->have, s->have += 8;
    }
    const unsigned v = s->bits & ((1u << n) - 1);
    s->bits >>= n, s->have -= n;
    return v;
}
static int symbol(Inf *s, const Huff *h) {
    int code = 0, first = 0, index = 0;
    const unsigned e = h->fast[s->bits & ((1u << FAST) - 1)];
    if (e && (int)(e >> 9) <= s->have) {
        s->bits >>= e >> 9, s->have -= (int)(e >> 9);
        return (int)(e & 511);
    }
    for (int len = 1; len < 16; len++) {
        code |= (int)take(s, 1);
        const int c = h->count[len];
        if (s->bad) return -1;
        if (code - c < first) return h->symbol[index + code - first];
        index += c, first = (first + c) << 1, code <<= 1;
    }
    s->bad = 1;
    return -1;
}
static void build(Huff *h, const unsigned char *len, int n) {
    short at[16];
    memset(h, 0, sizeof *h);
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    at[1] = 0;
    for (int i = 1; i < 15; i++) at[i + 1] = (short)(at[i] + h->count[i]);
    for (int i = 0; i < n; i++) if (len[i]) h->symbol[at[len[i]]++] = (short)i;
    for (int l = 1, code = 0, k = 0; l <= FAST; l++, code <<= 1)
        for (int c = h->count[l]; c > 0; c--, code++, k++) {
            int back = 0; /* the bits come lowest first */
            for (int b = 0; b < l; b++) back |= (code >> b & 1) << (l - 1 - b);
            for (; back < 1 << FAST; back += 1 << l) h->fast[back] = (unsigned short)(l << 9 | h->symbol[k]);
        }
}
static void put(Inf *s, int c) {
    if (s->on < s->ocap) s->out[s->on++] = (unsigned char)c;
    else s->bad = 1;
}
static void codes(Inf *s, const Huff *l, const Huff *d) {
    static const short base[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const unsigned char ext[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const short dbase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    while (!s->bad) {
        /* the many plain bytes, without going through s for each */
        const unsigned char *p = s->p + s->at, *const pe = s->p + s->n;
        unsigned char *o = s->out + s->on, *const oe = s->out + s->ocap;
        unsigned bits = s->bits, e = 0;
        int have = s->have;
        for (;;) {
            while (have <= 24 && p < pe) bits |= (unsigned)*p++ << have, have += 8;
            e = l->fast[bits & ((1u << FAST) - 1)];
            if (!e || (int)(e >> 9) > have || (e & 511) > 255 || o == oe) break;
            bits >>= e >> 9, have -= (int)(e >> 9);
            *o++ = (unsigned char)e;
        }
        s->at = (long)(p - s->p), s->on = (long)(o - s->out), s->bits = bits, s->have = have;
        int c = symbol(s, l);
        if (c < 0 || c == 256) return;
        if (c < 256) { put(s, c); continue; }
        if ((c -= 257) >= 29) { s->bad = 1; return; }
        const int len = base[c] + (int)take(s, ext[c]);
        const int k = symbol(s, d);
        if (k < 0 || k >= 30) { s->bad = 1; return; }
        const long back = dbase[k] + (long)take(s, k < 4 ? 0 : k / 2 - 1);
        if (s->bad || back > s->on || len > s->ocap - s->on) { s->bad = 1; return; }
        unsigned char *to = s->out + s->on;
        const unsigned char *from = to - back;
        for (int i = 0; i < len; i++) to[i] = from[i]; /* they may overlap */
        s->on += len;
    }
}
static int inflate_all(Inf *s) {
    static const unsigned char order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    static Huff l, d;
    unsigned char len[320];
    int last;
    do {
        last = (int)take(s, 1);
        const int type = (int)take(s, 2);
        if (type == 0) {
            s->at -= s->have >> 3, s->bits = 0, s->have = 0; /* whole bytes that were read ahead */
            if (s->at + 4 > s->n) return 0;
            long n = s->p[s->at] | s->p[s->at + 1] << 8;
            s->at += 4;
            while (n-- && !s->bad) put(s, (int)take(s, 8));
        } else if (type == 1) {
            for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            build(&l, len, 288);
            memset(len, 5, 30);
            build(&d, len, 30);
            codes(s, &l, &d);
        } else if (type == 2) {
            const int nl = (int)take(s, 5) + 257, nd = (int)take(s, 5) + 1, nc = (int)take(s, 4) + 4;
            if (nl > 286 || nd > 30) return 0;
            memset(len, 0, sizeof len);
            for (int i = 0; i < nc; i++) len[order[i]] = (unsigned char)take(s, 3);
            build(&l, len, 19);
            memset(len, 0, sizeof len);
            for (int i = 0; i < nl + nd && !s->bad;) {
                const int c = symbol(s, &l);
                if (c < 0) return 0;
                if (c < 16) { len[i++] = (unsigned char)c; continue; }
                if (c == 16 && !i) return 0;
                const int v = c == 16 ? len[i - 1] : 0;
                int n = c == 16 ? 3 + (int)take(s, 2) : c == 17 ? 3 + (int)take(s, 3) : 11 + (int)take(s, 7);
                if (i + n > nl + nd) return 0;
                while (n--) len[i++] = (unsigned char)v;
            }
            build(&l, len, nl);
            build(&d, len + nl, nd);
            codes(s, &l, &d);
        } else return 0;
    } while (!last && !s->bad);
    return !s->bad;
}

long am_inflate(const unsigned char *p, long n, unsigned char *out, long room) {
    Inf s;
    memset(&s, 0, sizeof s);
    s.p = p, s.n = n, s.out = out, s.ocap = room;
    return inflate_all(&s) ? s.on : -1;
}

static unsigned be32(const unsigned char *p) { return (unsigned)p[0] << 24 | (unsigned)p[1] << 16 | (unsigned)p[2] << 8 | p[3]; }
static int sample(const unsigned char *row, long i, int depth) { /* 16 bits: the upper half */
    if (depth == 8) return row[i];
    if (depth == 16) return row[i * 2];
    return row[i * depth / 8] >> (8 - depth - (int)(i * depth % 8)) & ((1 << depth) - 1);
}
unsigned char *am_png(const unsigned char *f, long n, int *w, int *h) {
    static const unsigned char sig[8] = {137, 'P', 'N', 'G', 13, 10, 26, 10}, ch[7] = {1, 0, 3, 1, 2, 0, 4};
    unsigned char pal[256][4], *z = NULL, *raw = NULL, *rgb = NULL;
    long zn = 0;
    int depth = 0, type = 0, key = -1, key3[3] = {-1, -1, -1};
    if (n < 45 || memcmp(f, sig, 8) || !(z = malloc((size_t)n))) return NULL;
    memset(pal, 0, sizeof pal);
    for (int i = 0; i < 256; i++) pal[i][3] = 255;
    *w = *h = 0;
    for (long at = 8; at + 12 <= n;) {
        const unsigned len = be32(f + at);
        const unsigned char *t = f + at + 4, *d = t + 4;
        if (len > (unsigned)(n - at - 12)) break;
        if (!memcmp(t, "IHDR", 4) && len == 13) {
            *w = (int)be32(d), *h = (int)be32(d + 4), depth = d[8], type = d[9];
            if (*w < 1 || *h < 1 || *w > 1920 || *h > 1200 || type > 6 || !ch[type] || d[12]) goto out;
            if (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16) goto out;
        } else if (!memcmp(t, "PLTE", 4)) for (unsigned i = 0; i < len / 3 && i < 256; i++) memcpy(pal[i], d + i * 3, 3);
        else if (!memcmp(t, "tRNS", 4)) {
            const int o = depth == 16 ? 0 : 1; /* the values are 16 bits wide */
            if (type == 3) for (unsigned i = 0; i < len && i < 256; i++) pal[i][3] = d[i];
            else if (type == 0 && len >= 2) key = d[o];
            else if (type == 2 && len >= 6) for (int i = 0; i < 3; i++) key3[i] = d[i * 2 + o];
        } else if (!memcmp(t, "IDAT", 4)) memcpy(z + zn, d, len), zn += (long)len;
        else if (!memcmp(t, "IEND", 4)) break;
        at += 12 + (long)len;
    }
    if (!*w || zn < 3) goto out;
    const int bits = ch[type] * depth, bpp = bits < 8 ? 1 : bits / 8;
    const long row = ((long)*w * bits + 7) / 8;
    Inf s = {.p = z, .n = zn, .at = 2, .ocap = (row + 1) * *h};
    if (!(raw = s.out = malloc((size_t)s.ocap)) || !inflate_all(&s) || s.on != s.ocap || !(rgb = malloc((size_t)(*w * 3L * *h)))) goto out;
    for (int y = 0; y < *h; y++) {
        unsigned char *r = raw + (row + 1) * y + 1, *o = rgb + (long)*w * 3 * y;
        const unsigned char *up = y ? r - row - 1 : NULL;
        for (long i = 0; i < row; i++) {
            const int a = i >= bpp ? r[i - bpp] : 0, b = up ? up[i] : 0, c = up && i >= bpp ? up[i - bpp] : 0;
            const int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c);
            const int add[5] = {0, a, b, (a + b) / 2, pa <= pb && pa <= pc ? a : pb <= pc ? b : c};
            r[i] = (unsigned char)(r[i] + (r[-1] < 5 ? add[r[-1]] : 0));
        }
        for (int x = 0; x < *w; x++, o += 3) {
            int v[4] = {0, 0, 0, 255};
            const int first = sample(r, (long)x * ch[type], depth);
            if (type == 3) for (int i = 0; i < 4; i++) v[i] = pal[first][i];
            else if (type == 0 || type == 4) {
                v[0] = v[1] = v[2] = depth < 8 ? first * 255 / ((1 << depth) - 1) : first;
                if (type == 4) v[3] = sample(r, x * 2L + 1, depth);
                else if (first == key) v[3] = 0;
            } else {
                for (int i = 0; i < ch[type]; i++) v[i] = sample(r, (long)x * ch[type] + i, depth);
                if (type == 2 && v[0] == key3[0] && v[1] == key3[1] && v[2] == key3[2]) v[3] = 0;
            }
            for (int i = 0; i < 3; i++) o[i] = (unsigned char)(v[i] * v[3] / 255);
        }
    }
out:
    free(z), free(raw);
    return rgb;
}
