/* The SDK's header; the picture may be smaller than the screen (black bars), so what counts pixels goes through screen_amiga.c. */
#ifndef OSK_AMIGA_GL2_H
#define OSK_AMIGA_GL2_H
#include_next <GLES2/gl2.h>
#ifndef OSK_AMIGA_NULLGL
#include <proto/ogles3.h>
#else
void glDrawRangeElements(GLenum mode, GLuint lo, GLuint hi, GLsizei count, GLenum type, const void *indices);
void glDiscardFramebufferEXT(GLenum target, GLsizei n, const GLenum *attachments);
#endif
void osk_am_viewport(int x, int y, int w, int h);
void osk_am_target(unsigned fbo);
void osk_am_read_pixels(int x, int y, int w, int h, unsigned format, unsigned type, void *p);
#ifndef OSK_AMIGA_SCREEN
#undef glViewport
#undef glReadPixels
#define glViewport osk_am_viewport
#define glReadPixels osk_am_read_pixels
#endif
#endif
