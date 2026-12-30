/* OpenGL ES 2 that draws nothing: the program runs in an emulator without the Pi's graphics chip. Every buffer a draw uses
 * is checked, so wrong sizes show here and not as a crash on the Amiga. */
#include "nullgl.h"
#include "core/log.h"
#include "watch.h"
#include <proto/dos.h>
#include <proto/exec.h>
#include <exec/memory.h>

#define NB 60000
static struct { u32 size; GLenum usage; u8 *d; } B[NB];
static u32 s_nb = 1, s_nt = 1, s_np = 1, s_ab, s_eb, s_on, s_frames, s_draws, s_tris, s_bad;
static struct { u32 buf, off, st, bytes; } A[8];
static u32 bytes_of(GLenum t) { return t == GL_FLOAT ? 4 : t == GL_SHORT || t == GL_UNSIGNED_SHORT || t == 0x8D61 ? 2 : 1; }
static void bad(const char *what, u32 a, u32 b) { if (s_bad++ < 40) OSK_LOGE("nullgl: %s (%u, %u) frame %u", what, (unsigned)a, (unsigned)b, (unsigned)s_frames); }

/* -DNULLGL_MEMORY: the Fast RAM is as full as with ogles3.library, which has the vertices once more for the GPU, and each level of a
 * texture as RGBA8 (or its blocks) and once for the GPU */
#ifdef NULLGL_MEMORY
#define NT 60000
static void *s_vb[NB], *s_tx[NT][13];
static u32 s_tex, s_full;
static void take(void **p, u32 bytes) {
    if (*p) FreeVec(*p);
    *p = bytes ? AllocVec(bytes + 64u, MEMF_PUBLIC | MEMF_FAST | MEMF_REVERSE | MEMF_CLEAR) : NULL;
    if (bytes && !*p && s_full++ < 5) bad("no memory left", bytes, s_full);
}
static void take_level(GLint l, u32 bytes) { if (s_tex < NT && l < 13) take(&s_tx[s_tex][l], bytes); }
#else
#define take(p, bytes) ((void)0)
#define take_level(l, bytes) ((void)0)
#endif

void aglSwapBuffers(void) {
    if (++s_frames % 50 == 0) OSK_LOGI("nullgl: frame %u, %u draws, %u triangles", (unsigned)s_frames, (unsigned)s_draws, (unsigned)s_tris);
    s_draws = s_tris = 0;
    osk_watch(s_frames);
    { extern f32 g_osk_am_player[5]; if (s_frames % 25 == 0) OSK_LOGI("player %u: %.0f %.0f %.0f yaw %.2f pitch %.2f", (unsigned)s_frames, (double)g_osk_am_player[0], (double)g_osk_am_player[1], (double)g_osk_am_player[2], (double)g_osk_am_player[3], (double)g_osk_am_player[4]); }
}
GLenum glGetError(void) { return 0; }
const GLubyte *glGetString(GLenum n) { return (const GLubyte *)(n == GL_EXTENSIONS ? "GL_EXT_texture_compression_s3tc GL_OES_vertex_half_float" : "null"); }
void glGetIntegerv(GLenum n, GLint *v) { *v = n == GL_MAX_VERTEX_UNIFORM_VECTORS ? 256 : n == GL_MAX_TEXTURE_IMAGE_UNITS ? 16 : 4096; }
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void *p) { (void)x; (void)y; (void)f; (void)t; memset(p, 0, (size_t)w * (size_t)h * 4); }
void glPixelStorei(GLenum a, GLint b) { (void)a; (void)b; }
GLuint glCreateShader(GLenum t) { (void)t; return 1; }
void glShaderSource(GLuint s, GLsizei n, const GLchar *const *p, const GLint *l) { (void)s; (void)n; (void)p; (void)l; }
void glCompileShader(GLuint s) { (void)s; }
void glGetShaderiv(GLuint s, GLenum p, GLint *v) { (void)s; (void)p; *v = 1; }
void glGetShaderInfoLog(GLuint s, GLsizei n, GLsizei *l, GLchar *o) { (void)s; (void)n; (void)l; *o = 0; }
void glDeleteShader(GLuint s) { (void)s; }
GLuint glCreateProgram(void) { return s_np++; }
void glAttachShader(GLuint p, GLuint s) { (void)p; (void)s; }
void glBindAttribLocation(GLuint p, GLuint i, const GLchar *n) { (void)p; (void)i; (void)n; }
void glLinkProgram(GLuint p) { (void)p; }
void glGetProgramiv(GLuint s, GLenum p, GLint *v) { (void)s; (void)p; *v = 1; }
void glGetProgramInfoLog(GLuint s, GLsizei n, GLsizei *l, GLchar *o) { (void)s; (void)n; (void)l; *o = 0; }
GLint glGetAttribLocation(GLuint p, const GLchar *n) { (void)p; return !strcmp(n, "aPos") ? 0 : !strcmp(n, "aUv") ? 2 : !strcmp(n, "aCol") ? 3 : -1; }
GLint glGetUniformLocation(GLuint p, const GLchar *n) { (void)p; (void)n; return 1; }
void glUseProgram(GLuint p) { (void)p; }
void glUniform4fv(GLint l, GLsizei n, const GLfloat *v) { (void)l; (void)n; (void)v; }
void glUniform4f(GLint l, GLfloat a, GLfloat b, GLfloat c, GLfloat d) { (void)l; (void)a; (void)b; (void)c; (void)d; }
void glUniform1i(GLint l, GLint v) { (void)l; (void)v; }
void glGenTextures(GLsizei n, GLuint *o) { while (n--) *o++ = s_nt++; }
void glGenBuffers(GLsizei n, GLuint *o) { while (n--) *o++ = s_nb < NB ? s_nb++ : 0; }
void glDeleteTextures(GLsizei n, const GLuint *o) {
#ifdef NULLGL_MEMORY
    for (; n--; o++) for (int l = 0; *o < NT && l < 13; l++) take(&s_tx[*o][l], 0);
#endif
    (void)n; (void)o;
}
void glDeleteBuffers(GLsizei n, const GLuint *o) { for (; n--; o++) { take(&s_vb[*o], 0); free(B[*o].d); memset(&B[*o], 0, sizeof B[*o]); } }
void glActiveTexture(GLenum u) { (void)u; }
void glBindTexture(GLenum t, GLuint x) {
    (void)t; (void)x;
#ifdef NULLGL_MEMORY
    s_tex = x;
#endif
}
void glTexParameteri(GLenum t, GLenum p, GLint v) { (void)t; (void)p; (void)v; }
void glTexImage2D(GLenum t, GLint lv, GLint i, GLsizei a, GLsizei b, GLint bo, GLenum f, GLenum ty, const void *d) {
    (void)t; (void)lv; (void)i; (void)bo;
    const u32 n = (u32)a * (u32)b * (ty == GL_UNSIGNED_BYTE ? (f == GL_RGBA ? 4 : f == GL_RGB ? 3 : f == GL_LUMINANCE_ALPHA ? 2 : 1) : 2);
    u32 s = 0;
    for (u32 k = 0; d && k < n; k += 64) s += ((const u8 *)d)[k]; /* the data is there */
    B[0].size += s & 1;
    take_level(lv, (u32)a * (u32)b * (f == GL_LUMINANCE ? 5u : 8u));
}
void glCompressedTexImage2D(GLenum t, GLint lv, GLenum i, GLsizei a, GLsizei b, GLint bo, GLsizei n, const void *d) {
    (void)t; (void)lv; (void)i; (void)bo;
    const u32 want = ((u32)a + 3) / 4 * (((u32)b + 3) / 4) * (i == 0x83F0 || i == 0x83F1 ? 8 : 16);
    if (want != (u32)n || !d) bad("compressed texture size", want, (u32)n);
    take_level(lv, want * 2u);
}
void glBindBuffer(GLenum t, GLuint b) { *(t == GL_ARRAY_BUFFER ? &s_ab : &s_eb) = b; }
void glBufferData(GLenum t, GLsizeiptr n, const void *d, GLenum us) {
    const u32 i = t == GL_ARRAY_BUFFER ? s_ab : s_eb;
    if (!i) { bad("data for no buffer", (u32)n, 0); return; }
    free(B[i].d);
    B[i].d = (u8 *)malloc((size_t)n + 4), B[i].size = (u32)n, B[i].usage = us;
    if (d && B[i].d) memcpy(B[i].d, d, (size_t)n);
    if (us == GL_STATIC_DRAW && t == GL_ARRAY_BUFFER) take(&s_vb[i], (u32)n);
}
void glBufferSubData(GLenum t, GLintptr o, GLsizeiptr n, const void *d) {
    const u32 i = t == GL_ARRAY_BUFFER ? s_ab : s_eb;
    if ((u32)o + (u32)n > B[i].size) { bad("sub data", (u32)o + (u32)n, B[i].size); return; }
    memcpy(B[i].d + o, d, (size_t)n);
}
void glEnableVertexAttribArray(GLuint i) { s_on |= 1u << i; }
void glDisableVertexAttribArray(GLuint i) { s_on &= ~(1u << i); }
void glVertexAttribPointer(GLuint i, GLint n, GLenum t, GLboolean no, GLsizei st, const void *p) {
    (void)no;
    const u32 b = (u32)n * bytes_of(t);
    A[i].buf = s_ab, A[i].off = (u32)(uintptr_t)p, A[i].bytes = b, A[i].st = st ? (u32)st : b;
}
static void check(u32 top) {
    for (u32 i = 0; i < 6; i++)
        if (s_on >> i & 1 && (!A[i].buf || A[i].off + top * A[i].st + A[i].bytes > B[A[i].buf].size)) {
            bad("vertices past the end", A[i].off + top * A[i].st + A[i].bytes, B[A[i].buf].size);
            bad("... attribute, stride", i, A[i].st), bad("... buffer, bound", A[i].buf, s_ab), bad("... offset, highest", A[i].off, top), bad("... enabled, indices", s_on, B[s_eb].size);
        }
}
static u32 s_lo, s_hi = ~0u;
void glDrawElements(GLenum m, GLsizei n, GLenum t, const void *p) {
    (void)m; (void)t;
    const u32 o = (u32)(uintptr_t)p;
    if (s_eb && o + (u32)n * 2 > B[s_eb].size) { bad("indices past the end", o + (u32)n * 2, B[s_eb].size); return; }
    u32 top = 0, low = ~0u;
    for (const u16 *q = s_eb ? (const u16 *)(const void *)(B[s_eb].d + o) : (const u16 *)p, *e = q + n; q < e; q++) {
        if (*q > top) top = *q;
        if (*q < low) low = *q;
    }
    if (top > s_hi || low < s_lo) bad("indices outside the range that was said", top, s_hi), bad("... lowest", low, s_lo);
    if (s_hi != ~0u) check(s_hi); /* else ogles3 looks at all indices again */
    check(top);
    s_draws++, s_tris += (u32)n / 3;
}
void glDrawRangeElements(GLenum m, GLuint lo, GLuint hi, GLsizei n, GLenum t, const void *p) {
    s_lo = lo, s_hi = hi;
    glDrawElements(m, n, t, p);
    s_lo = 0, s_hi = ~0u;
}
void glDrawArrays(GLenum m, GLint f, GLsizei n) { (void)m; check((u32)(f + n - 1)); s_draws++, s_tris += (u32)n / 3; }
void glEnable(GLenum c) { (void)c; }
void glDisable(GLenum c) { (void)c; }
void glClearColor(GLfloat a, GLfloat b, GLfloat c, GLfloat d) { (void)a; (void)b; (void)c; (void)d; }
void glClear(GLbitfield m) { (void)m; }
void glBlendColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { (void)r; (void)g; (void)b; (void)a; }
void glBlendFunc(GLenum s, GLenum d) { (void)s; (void)d; }
void glDepthMask(GLboolean v) { (void)v; }
void glDepthFunc(GLenum v) { (void)v; }
void glColorMask(GLboolean a, GLboolean b, GLboolean c, GLboolean d) { (void)a; (void)b; (void)c; (void)d; }
void glCullFace(GLenum v) { (void)v; }
void glFrontFace(GLenum v) { (void)v; }
void glPolygonOffset(GLfloat a, GLfloat b) { (void)a; (void)b; }
void glDepthRangef(GLfloat a, GLfloat b) { (void)a; (void)b; }
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }
void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }
void glStencilFunc(GLenum f, GLint r, GLuint m) { (void)f; (void)r; (void)m; }
void glStencilOpSeparate(GLenum f, GLenum a, GLenum b, GLenum c) { (void)f; (void)a; (void)b; (void)c; }
void glStencilOp(GLenum a, GLenum b, GLenum c) { (void)a; (void)b; (void)c; }
void glStencilMask(GLuint m) { (void)m; }
void glFinish(void) {}
void glGenFramebuffers(GLsizei n, GLuint *o) { while (n--) *o++ = 1; }
void glGenRenderbuffers(GLsizei n, GLuint *o) { while (n--) *o++ = 1; }
void glBindFramebuffer(GLenum t, GLuint b) { (void)t; (void)b; }
void glBindRenderbuffer(GLenum t, GLuint b) { (void)t; (void)b; }
void glRenderbufferStorage(GLenum t, GLenum i, GLsizei w, GLsizei h) { (void)t; (void)i; (void)w; (void)h; }
void glFramebufferTexture2D(GLenum t, GLenum a, GLenum tt, GLuint x, GLint l) { (void)t; (void)a; (void)tt; (void)x; (void)l; }
void glFramebufferRenderbuffer(GLenum t, GLenum a, GLenum rt, GLuint r) { (void)t; (void)a; (void)rt; (void)r; }
GLenum glCheckFramebufferStatus(GLenum t) { (void)t; return GL_FRAMEBUFFER_COMPLETE; }
void glDiscardFramebufferEXT(GLenum t, GLsizei n, const GLenum *a) { (void)t; (void)n; (void)a; }
