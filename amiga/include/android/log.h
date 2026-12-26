/* the engine's log lines go to its own log file; nothing listens here on AmigaOS */
#ifndef ANDROID_LOG_H
#define ANDROID_LOG_H
enum { ANDROID_LOG_INFO = 4, ANDROID_LOG_WARN = 5, ANDROID_LOG_ERROR = 6 };
#define __android_log_print(...) ((void)0)
#define __android_log_write(...) ((void)0)
#endif
