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

__attribute__((used)) static const char s_version[] = "$VER: AmiTESV 0.9.0 (26.12.2026)";
unsigned int __stack_size = 2u << 20;
char *__stdio_window_specification = "CON:20/20/660/200/AmiTESV/AUTO/CLOSE";
extern ULONG am_trap_no __asm("_am_trap_no");
int osk_android_main(void);

void osk_android_exit(int code) {
    static int ending;
    if (FindTask(NULL)->tc_Node.ln_Type == NT_TASK || ending++) for (;;) Wait(0);
    if (!am_trap_no) {
        for (int i = 0; i < 500 && osk_save_io_busy(); i++) osk_os_sleep_us(10000);
        OSK_LOGI("exit %d", code);
        osk_log_flush();
    }
    am_screen_close();
    if (am_trap_no) am_say("Das Spiel ist abgestuerzt. Naeheres steht in Absturz.txt.\n");
    am_os_close();
    exit(code);
}

/* Without the game's data nothing starts: say so, before the screen opens */
static int data_there(void) {
    char p[300];
    snprintf(p, sizeof p, "%sDaten/world_tamriel.osk", am_home());
    const BPTR l = Lock((CONST_STRPTR)p, ACCESS_READ);
    if (l) { UnLock(l); return 1; }
    am_say("Die Spieldaten fehlen: %s gibt es nicht.\n", p);
    struct EasyStruct e = {sizeof e, 0, (CONST_STRPTR)"AmiTESV", (CONST_STRPTR)"Die Spieldaten fehlen.\n\nBitte den Ordner \"Daten\" neben das Programm\nkopieren. Er liegt nicht in der ZIP-Datei.\nMehr dazu steht in LiesMich.txt.", (CONST_STRPTR)"Beenden"};
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 39);
    if (IntuitionBase) {
        EasyRequestArgs(NULL, &e, NULL, NULL);
        CloseLibrary((struct Library *)IntuitionBase);
        IntuitionBase = NULL;
    }
    return 0;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (!am_os_open()) { am_os_close(); return 20; }
    am_say("AmiTESV 0.9.0, %s\n", __DATE__);
    am_say("Freier Speicher: %lu MB, groesster Block %lu MB\n", (unsigned long)(AvailMem(MEMF_FAST) >> 20), (unsigned long)(AvailMem(MEMF_FAST | MEMF_LARGEST) >> 20));
    am_say("Stapel: %lu KB, Ton: %s\n", (unsigned long)(((ULONG)FindTask(NULL)->tc_SPUpper - (ULONG)FindTask(NULL)->tc_SPLower) >> 10), am_setting("ton", 1) ? "an" : "aus");
    if (!data_there()) { am_os_close(); return 10; }
    am_watch_start(); /* before the screen: opening it can stand still, too */
    if (!am_screen_open()) { am_screen_close(); am_os_close(); return 20; }
    osk_android_exit(osk_android_main());
    return 0;
}
