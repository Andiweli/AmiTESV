#ifndef ANDROID_NATIVE_WINDOW_H
#define ANDROID_NATIVE_WINDOW_H
typedef struct ANativeWindow ANativeWindow;
void ANativeWindow_release(ANativeWindow *w);
int ANativeWindow_setBuffersGeometry(ANativeWindow *w, int width, int height, int format);
#endif
