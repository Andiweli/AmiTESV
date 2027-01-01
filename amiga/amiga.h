/* PRIVATE: between the files in amiga/ */
#ifndef OSK_AMIGA_H
#define OSK_AMIGA_H
#include <osk/types.h>
struct Window;

/* os_amiga.c */
int am_os_open(void);          /* clock, main task, home folder; 0 = failed (reason printed) */
void am_os_close(void);        /* ends every thread and gives everything back; does not return while one still runs */
void am_say(const char *fmt, ...); /* start-up messages: Start.txt, with "log = 1" the shell window too */
void am_fail(const char *text); /* a requester: what the player must know */
const char *am_home(void);     /* the program's folder, with a trailing / or : */
int am_setting(const char *name, int otherwise); /* a number from Settings.txt */
int am_setting_text(const char *name, char *out, size_t cap); /* the rest of its line; 0: it has none */
int am_setting_write(const char *name, const char *value); /* the other lines stay as they are */
int am_tooltype(const char *name); /* 1 = the program's icon has it, and not as =0, =OFF or =NO */
u32 am_mem_used(void);
int am_wait(u32 signals, u32 us); /* for one of the signals, at most this long; 0 = the time is over */
s64 am_event_clock(void);      /* add it to the time of an input event: the time as osk_os_time_us tells it */
int am_pi_clock(void);           /* 1 = the time comes from the Pi */
void am_picture(void);         /* a picture is on the screen: the watch task looks for these */
void am_watch_start(void);
void am_console(int on);       /* 0 while our screen is in front */

/* measure_amiga.c */
void am_measure_start(void);
void am_measure_stop(void);
void am_pi_state(const char *when);

/* mode_amiga.c */
int am_mode_choose(unsigned long *mode); /* the screen mode, 0 = like the Workbench; returns 0 when the player cancels */
void am_mode_forget(void);     /* it could not be opened: ask again the next time */

/* screen_amiga.c */
int am_screen_open(unsigned long mode);
void am_screen_close(void);
struct Window *am_window(void);
void am_splash_close(void);    /* the start picture on the Workbench */

/* audio_amiga.c: the sound of the film before the title, over what the mixer makes. frames 0 = stop: 1 when nothing of it is
 * used any more */
#define OSK_AM_FILM_RATE 24000u
int am_film_sound(const s16 *left_right, u32 frames, f32 volume);
u64 am_film_heard(void);       /* when its first sample is to be heard; 0 = there is none yet, or no more */

/* input_amiga.c */
int am_quit_wanted(void);

/* turn_amiga.c */
void am_turn_add(u64 at, f32 x, f32 y);
void am_turn_take(u64 now, f32 out[2], int at_once);
void am_turn_note(const f32 even[2], const f32 raw[2], f32 dt);
extern f32 g_osk_mouse_look[2]; /* this frame's turn by mouse, radians: right, up (engine/game/camera.c) */
#endif
