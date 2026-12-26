/* The few EGL calls gles_core.c makes, answered by screen_amiga.c with an ogles3 context on a screen of its own. */
#ifndef OSK_AMIGA_EGL_H
#define OSK_AMIGA_EGL_H
struct ANativeWindow;
typedef void *EGLDisplay, *EGLConfig, *EGLContext, *EGLSurface;
typedef struct ANativeWindow *EGLNativeWindowType;
typedef void *EGLNativeDisplayType;
typedef int EGLint;
typedef unsigned int EGLBoolean;
#define EGL_DEFAULT_DISPLAY ((EGLNativeDisplayType)0)
#define EGL_NO_CONTEXT ((EGLContext)0)
#define EGL_NO_SURFACE ((EGLSurface)0)
#define EGL_SUCCESS 0x3000
#define EGL_CONTEXT_LOST 0x300E
#define EGL_ALPHA_SIZE 0x3021
#define EGL_BLUE_SIZE 0x3022
#define EGL_GREEN_SIZE 0x3023
#define EGL_RED_SIZE 0x3024
#define EGL_DEPTH_SIZE 0x3025
#define EGL_STENCIL_SIZE 0x3026
#define EGL_NATIVE_VISUAL_ID 0x302E
#define EGL_SAMPLES 0x3031
#define EGL_SURFACE_TYPE 0x3033
#define EGL_NONE 0x3038
#define EGL_RENDERABLE_TYPE 0x3040
#define EGL_EXTENSIONS 0x3055
#define EGL_HEIGHT 0x3056
#define EGL_WIDTH 0x3057
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define EGL_WINDOW_BIT 0x0004
#define EGL_OPENGL_ES2_BIT 0x0004
EGLDisplay eglGetDisplay(EGLNativeDisplayType d);
EGLBoolean eglInitialize(EGLDisplay d, EGLint *major, EGLint *minor);
EGLBoolean eglChooseConfig(EGLDisplay d, const EGLint *want, EGLConfig *c, EGLint n, EGLint *out);
EGLBoolean eglGetConfigAttrib(EGLDisplay d, EGLConfig c, EGLint a, EGLint *v);
const char *eglQueryString(EGLDisplay d, EGLint name);
EGLContext eglCreateContext(EGLDisplay d, EGLConfig c, EGLContext share, const EGLint *a);
EGLSurface eglCreateWindowSurface(EGLDisplay d, EGLConfig c, EGLNativeWindowType w, const EGLint *a);
EGLBoolean eglMakeCurrent(EGLDisplay d, EGLSurface draw, EGLSurface read, EGLContext c);
EGLBoolean eglQuerySurface(EGLDisplay d, EGLSurface s, EGLint a, EGLint *v);
EGLBoolean eglSwapInterval(EGLDisplay d, EGLint n);
EGLBoolean eglSwapBuffers(EGLDisplay d, EGLSurface s);
EGLBoolean eglDestroySurface(EGLDisplay d, EGLSurface s);
EGLint eglGetError(void);
#endif
