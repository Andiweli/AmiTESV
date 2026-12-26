/* The context calls of ogles3 for a build without it (build.sh, NULLGL=1). */
#ifndef OSK_NULLGL_H
#define OSK_NULLGL_H
#include <GLES2/gl2.h>
#undef glViewport
#undef glReadPixels
#define OGLES3Open() 1
#define OGLES3Close() ((void)0)
#define aglCreateContextTags2(e, ...) ((void)(e), (void *)1)
#define aglDestroyContext(c) ((void)(c))
#define aglMakeCurrent(c) ((void)(c))
void aglSwapBuffers(void);
#endif
