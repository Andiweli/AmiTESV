/* Start and end of the program on AmigaOS 3.x. The game itself runs in osk_android_main() (android/main_android.c). */
#include "amiga.h"
#include "core/log.h"
#include "core/os.h"
#include "platform/thread.h"
#include "save/save.h"

#include <exec/memory.h>
#include <stdio.h>
#include <intuition/intuition.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>

#define VERSION "1.5.1c" /* OpenSK-Vita's, with a letter for what comes in between */
__attribute__((used)) static const char s_version[] = "$VER: AmiTESV " VERSION " (2.1.2027)";
unsigned int __stack_size = 2u << 20;
char *__stdio_window_specification = "CON:20/20/660/200/AmiTESV/AUTO/CLOSE";
extern ULONG am_trap_no __asm("_am_trap_no");
int osk_android_main(void);
int osk_am_fps;

const char *osk_app_version(void) { return "AmiTESV " VERSION; } /* (app/app.h) */

void osk_android_exit(int code) {
    static int ending;
    if (FindTask(NULL)->tc_Node.ln_Type == NT_TASK || ending++) for (;;) Wait(0);
    if (!am_trap_no) {
        for (int i = 0; i < 500 && osk_save_io_busy(); i++) osk_os_sleep_us(10000);
        OSK_LOGI("exit %d", code);
        osk_log_flush();
    }
    am_screen_close();
    am_measure_stop();
    am_pi_state("end");
    if (am_trap_no) am_fail("The game has crashed.\nSee Crash.txt for details.");
    am_os_close();
    exit(code);
}

/* Without the game's data nothing starts: say so, before the screen opens */
static int data_there(void) {
    char p[300];
    snprintf(p, sizeof p, "%sData/world_tamriel.osk", am_home());
    const BPTR l = Lock((CONST_STRPTR)p, ACCESS_READ);
    if (l) { UnLock(l); return 1; }
    am_say("%s does not exist.\n", p);
    am_fail("The game data is missing.\n\nPlease copy the folder \"Data\" next to the\nprogram. It is not part of the ZIP file.\nThe AmiTESV converter makes it on a PC.");
    return 0;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (!am_os_open()) { am_os_close(); return 20; }
    am_say("AmiTESV " VERSION ", %s\n", __DATE__);
    am_say("Free memory: %lu MB, largest block %lu MB\n", (unsigned long)(AvailMem(MEMF_FAST) >> 20), (unsigned long)(AvailMem(MEMF_FAST | MEMF_LARGEST) >> 20));
    am_say("Stack: %lu KB, sound: %s\n", (unsigned long)(((ULONG)FindTask(NULL)->tc_SPUpper - (ULONG)FindTask(NULL)->tc_SPLower) >> 10), am_setting("sound", 1) ? "on" : "off");
    osk_am_fps = am_tooltype("FPS");
    am_say("FPS counter: %s\n", osk_am_fps ? "on" : "off");
    if (!data_there()) { am_os_close(); return 10; }
    ULONG mode = 0;
    if (!am_mode_choose(&mode)) { am_os_close(); return 0; }
    am_say("Clock: %s\n", am_pi_clock() ? "Pi" : "Amiga");
    am_pi_state("start");
    am_measure_start();
    am_watch_start(); /* before the screen: opening it can stand still, too */
    if (!am_screen_open(mode)) { am_screen_close(); am_measure_stop(); am_os_close(); return 20; }
    osk_android_exit(osk_android_main());
    return 0;
}
